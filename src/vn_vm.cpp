#include "vn_engine.hpp"

#include "soft_ui.hpp"

#include <SDL2/SDL_mixer.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace lr {
namespace {

constexpr int kChSfx = 0;

enum Opcode : std::uint8_t {
    OP_TEXT = 1,
    OP_HITRET = 2,
    OP_CG = 3,
    OP_CHAR = 4,
    OP_CLEAR_CHAR = 5,
    OP_UPDATE = 6,
    OP_BGM = 7,
    OP_STOP_BGM = 8,
    OP_SE = 9,
    OP_STOP_SE = 10,
    OP_BLACKOUT = 11,
    OP_CHANGE = 12,
    OP_WAIT = 13,
    OP_EYECATCH = 14,
    OP_HIDE = 15,
    OP_ADD_SELECT = 16,
    OP_START_SELECT = 17,
    OP_ON_FLAG = 18,
    OP_ON_GLOBAL_FLAG = 19,
    OP_IF = 20,
    OP_JUMP = 21,
    OP_FLASH = 22,
    OP_ENV_SE = 23,
    OP_STOP_ENV_SE = 24,
    OP_MOVE = 25,
    OP_LEAVE = 26,
    OP_CAMERA = 27,
    OP_TONE = 28,
    OP_CUBE = 29,
    OP_META_SET = 30,
    OP_META_CLEAR = 31,
    OP_SHAKE = 32,
    OP_ZOOM = 33,
    OP_FX = 34,
    OP_TRANSITION = 35,
};

std::string lower_str(std::string s) {
    for (char &c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::uint16_t rd16(const std::uint8_t *p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8u));
}

std::uint32_t rd32(const std::uint8_t *p) {
    return rd16(p) | (std::uint32_t{rd16(p + 2)} << 16u);
}

bool read_file_bytes(const std::string &path, std::vector<std::uint8_t> &out) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in)
        return false;
    const std::streamsize size = in.tellg();
    if (size <= 0)
        return false;
    out.resize(static_cast<std::size_t>(size));
    in.seekg(0);
    return static_cast<bool>(in.read(reinterpret_cast<char *>(out.data()), size));
}

bool is_event_cg_name(const std::string &lower_name) {
    if (lower_name.size() >= 2 && lower_name[0] == 'e' &&
        std::isalpha(static_cast<unsigned char>(lower_name[1]))) {
        return true;
    }
    return lower_name.rfind("sp", 0) == 0 || lower_name.rfind("cg", 0) == 0;
}

} // namespace

const std::string &VnEngine::str(std::uint32_t id) const {
    static const std::string kEmpty;
    return id < strings_.size() ? strings_[id] : kEmpty;
}

std::string VnEngine::resolve_scenario_name(const std::string &name) const {
    const std::string key = lower_str(name);
    for (const std::string &s : scenarios_) {
        if (lower_str(s) == key)
            return s;
    }
    return name;
}

bool VnEngine::eval_condition(const std::string &raw_expr) const {
    std::string expr = raw_expr;
    bool negate = false;
    while (!expr.empty() && std::isspace(static_cast<unsigned char>(expr.front())))
        expr.erase(expr.begin());
    while (!expr.empty() && std::isspace(static_cast<unsigned char>(expr.back())))
        expr.pop_back();
    if (!expr.empty() && expr.front() == '!') {
        negate = true;
        expr.erase(expr.begin());
    }
    bool res = false;
    const std::string low = lower_str(expr);
    if (low.find("isrecollect") != std::string::npos) {
        res = false;
    } else if (low.find("chkglobalflagon") != std::string::npos) {
        const std::size_t lp = low.find('(');
        res = global_flags_.count((lp != std::string::npos) ? std::atoi(low.c_str() + lp + 1) : 0) > 0;
    } else if (low.find("chkflagon") != std::string::npos) {
        const std::size_t lp = low.find('(');
        res = flags_.count((lp != std::string::npos) ? std::atoi(low.c_str() + lp + 1) : 0) > 0;
    } else if (low.find("chkselect") != std::string::npos) {
        const std::size_t lp = low.find('(');
        res = (last_select_ == ((lp != std::string::npos) ? std::atoi(low.c_str() + lp + 1) : 0));
    }
    return negate ? !res : res;
}

bool VnEngine::load_scenario(const std::string &stem, std::size_t start_pc, bool auto_run) {
    const std::string resolved = resolve_scenario_name(stem);
    std::vector<std::uint8_t> bytes;
    const std::string path = data_dir_ + "/scripts/" + resolved + ".lrvn";
    if (!read_file_bytes(path, bytes) || bytes.size() < 16u)
        return false;
    if (std::memcmp(bytes.data(), "LRVN", 4) != 0 || rd32(bytes.data() + 4) != 1u)
        return false;

    const std::uint32_t op_count = rd32(bytes.data() + 8);
    std::size_t pos = 16u;
    std::vector<Instruction> new_ops;
    new_ops.reserve(op_count);
    for (std::uint32_t i = 0; i < op_count; ++i) {
        if (pos + 4u > bytes.size())
            return false;
        Instruction ins;
        ins.opcode = bytes[pos];
        const std::uint8_t argc = bytes[pos + 1];
        pos += 4u;
        if (pos + argc * 4u > bytes.size())
            return false;
        ins.args.reserve(argc);
        for (std::uint8_t a = 0; a < argc; ++a) {
            ins.args.push_back(rd32(bytes.data() + pos));
            pos += 4u;
        }
        new_ops.push_back(std::move(ins));
    }
    if (pos + 4u > bytes.size())
        return false;
    const std::uint32_t str_count = rd32(bytes.data() + pos);
    pos += 4u;
    std::vector<std::string> new_strings;
    new_strings.reserve(str_count);
    for (std::uint32_t i = 0; i < str_count; ++i) {
        if (pos + 2u > bytes.size())
            return false;
        const std::uint16_t len = rd16(bytes.data() + pos);
        pos += 2u;
        if (pos + len > bytes.size())
            return false;
        new_strings.emplace_back(reinterpret_cast<const char *>(bytes.data() + pos), len);
        pos += len;
    }

    current_scenario_ = resolved;
    if (visited_scenarios_.insert(lower_str(resolved)).second)
        dirty_global_ = true;
    ops_ = std::move(new_ops);
    strings_ = std::move(new_strings);
    pc_ = std::min(start_pc, ops_.size());
    speaker_.clear();
    voice_.clear();
    line_.clear();
    pending_choices_.clear();
    choosing_ = false;
    choice_sel_ = 0;
    backlog_open_ = false;
    waiting_ = false;
    ended_ = false;
    ui_hidden_ = false;
    blackout_ = false;
    tone_type_.clear();
    veil_from_a_ = veil_to_a_ = veil_cur_a_ = 0.f;
    veil_start_ = -1.f;
    veil_animating_ = false;
    if (start_pc == 0) {
        clear_char_textures();
        clear_prev_bg();
        flash_active_ = false;
        trans_active_ = false;
        cam_from_x_ = cam_from_y_ = cam_to_x_ = cam_to_y_ = 0;
        cam_start_ = -1.f;
        cam_zoom_from_ = cam_zoom_to_ = 1.f;
        cam_zoom_start_ = -1.f;
        shake_start_ = -1.f;
        shake_amp_ = 0;
    }
    lines_since_autosave_ = 0;
    if (auto_run)
        run_until_pause();
    return true;
}

bool VnEngine::start(bool resume) {
    if (scenarios_.empty())
        return false;
    if (resume && load_state_file(data_dir_ + "/save.dat"))
        return true;
    const std::string prologue = resolve_scenario_name("yst00183");
    if (std::find(scenarios_.begin(), scenarios_.end(), prologue) != scenarios_.end()) {
        return load_scenario(prologue, 0);
    }
    return load_scenario(scenarios_.front(), 0);
}

void VnEngine::run_until_pause() {
    while (pc_ < ops_.size() && !waiting_ && !choosing_ && !cube_open_) {
        const Instruction &ins = ops_[pc_++];
        switch (ins.opcode) {
        case OP_TEXT:
            if (ins.args.size() >= 3) {
                speaker_ = to_ascii_safe(str(ins.args[0]));
                voice_ = str(ins.args[1]);
                line_ = to_ascii_safe(str(ins.args[2]));
                mark_line_read(current_scenario_, pc_, line_);
                push_backlog(speaker_, voice_, line_, current_scenario_, pc_);
                capture_rollback();
                if (skip_mode_ && textbox_prefs_.skip_read_only && !cur_line_was_read_) {
                    skip_mode_ = false;
                    show_toast("Unread line — skip paused");
                }
                if (!voice_.empty())
                    play_voice(voice_);
                else
                    last_voice_dur_sec_ = 0.f; // Let previous voice finish on narration without skewing sync
                // Start typewriter clock on the first rendered frame AFTER audio starts playing.
                line_start_elapsed_ = -1.f;
                line_done_elapsed_ = -1.f;
                line_fully_shown_ = skip_mode_ || (text_speed_cps(textbox_prefs_.text_speed) <= 0.f);
                waiting_ = true;
            }
            break;
        case OP_CG:
            if (!ins.args.empty()) {
                const std::string cg = str(ins.args[0]);
                if (is_event_cg_name(lower_str(cg)))
                    clear_char_textures();
                set_bg(cg, true);
            }
            break;
        case OP_CHAR:
            if (ins.args.size() >= 4 && !bg_is_solid_ && !is_event_cg_name(bg_name_))
                set_char(str(ins.args[0]), std::atoi(str(ins.args[1]).c_str()),
                         std::atoi(str(ins.args[2]).c_str()), std::atoi(str(ins.args[3]).c_str()), true);
            break;
        case OP_CLEAR_CHAR:
            clear_chars(ins.args.empty() ? "" : str(ins.args[0]));
            break;
        case OP_MOVE:
            if (ins.args.size() >= 4)
                move_char(str(ins.args[0]), std::atoi(str(ins.args[1]).c_str()),
                          std::atoi(str(ins.args[2]).c_str()), std::atoi(str(ins.args[3]).c_str()), false);
            break;
        case OP_LEAVE:
            if (ins.args.size() >= 4)
                move_char(str(ins.args[0]), std::atoi(str(ins.args[1]).c_str()),
                          std::atoi(str(ins.args[2]).c_str()), std::atoi(str(ins.args[3]).c_str()), true);
            break;
        case OP_CAMERA:
            if (ins.args.size() >= 3)
                set_camera(std::atoi(str(ins.args[0]).c_str()), std::atoi(str(ins.args[1]).c_str()),
                           std::atoi(str(ins.args[2]).c_str()));
            break;
        case OP_TONE:
            if (!ins.args.empty())
                set_tone(str(ins.args[0]));
            break;
        case OP_BGM:
            if (!ins.args.empty())
                play_bgm(str(ins.args[0]), ins.args.size() >= 2 ? std::atoi(str(ins.args[1]).c_str()) : 0);
            break;
        case OP_STOP_BGM:
            stop_bgm(ins.args.empty() ? 0 : std::atoi(str(ins.args[0]).c_str()));
            break;
        case OP_SE:
            if (!ins.args.empty())
                play_se(str(ins.args[0]));
            break;
        case OP_STOP_SE:
            if (audio_ready_)
                Mix_HaltChannel(kChSfx);
            break;
        case OP_ENV_SE:
            if (!ins.args.empty())
                play_env_se(str(ins.args[0]));
            break;
        case OP_STOP_ENV_SE:
            stop_env_se();
            break;
        case OP_BLACKOUT:
            blackout_ = true;
            set_bg("black", true);
            clear_char_textures();
            break;
        case OP_FLASH:
            if (!ins.args.empty()) {
                const int ms = ins.args.size() >= 2 ? std::atoi(str(ins.args[1]).c_str()) : 300;
                trigger_flash(str(ins.args[0]), ms);
            }
            break;
        case OP_ADD_SELECT:
            if (!ins.args.empty()) {
                const std::string txt = to_ascii_safe(str(ins.args[0]));
                const std::string hint =
                    ins.args.size() >= 2 ? to_ascii_safe(str(ins.args[1])) : std::string();
                pending_choices_.push_back(ChoiceItem{txt, hint});
            }
            break;
        case OP_START_SELECT:
            if (!pending_choices_.empty()) {
                skip_mode_ = false;
                auto_mode_ = false;
                choosing_ = true;
                choice_sel_ = 0;
            }
            break;
        case OP_ON_FLAG:
            if (!ins.args.empty())
                flags_.insert(std::atoi(str(ins.args[0]).c_str()));
            break;
        case OP_ON_GLOBAL_FLAG:
            if (!ins.args.empty()) {
                global_flags_.insert(std::atoi(str(ins.args[0]).c_str()));
                dirty_global_ = true;
                save_global_data();
            }
            break;
        case OP_IF:
            if (ins.args.size() >= 2 && !eval_condition(str(ins.args[0]))) {
                const std::size_t target = static_cast<std::size_t>(std::atoi(str(ins.args[1]).c_str()));
                pc_ = std::min(target, ops_.size());
            }
            break;
        case OP_JUMP:
            if (!ins.args.empty()) {
                const std::size_t target = static_cast<std::size_t>(std::atoi(str(ins.args[0]).c_str()));
                pc_ = std::min(target, ops_.size());
            }
            break;
        case OP_CHANGE:
            if (!ins.args.empty()) {
                const std::string target = str(ins.args[0]);
                if (!target.empty() && load_scenario(target, 0)) {
                    save_progress();
                    return;
                }
            }
            break;
        case OP_HIDE:
            speaker_.clear();
            line_.clear();
            break;
        case OP_CUBE:
            open_cube();
            break;
        case OP_SHAKE:
            if (ins.args.size() >= 2)
                trigger_shake(std::atoi(str(ins.args[0]).c_str()), std::atoi(str(ins.args[1]).c_str()));
            break;
        case OP_ZOOM:
            if (ins.args.size() >= 3)
                set_zoom(std::atoi(str(ins.args[0]).c_str()), std::atoi(str(ins.args[1]).c_str()),
                         std::atoi(str(ins.args[2]).c_str()));
            break;
        case OP_FX:
            if (!ins.args.empty()) {
                const int ms = ins.args.size() >= 2 ? std::atoi(str(ins.args[1]).c_str()) : 400;
                trigger_fx(str(ins.args[0]), ms);
            }
            break;
        case OP_TRANSITION:
            if (!ins.args.empty()) {
                const int ms = ins.args.size() >= 2 ? std::atoi(str(ins.args[1]).c_str()) : 420;
                trigger_transition(str(ins.args[0]), ms);
            }
            break;
        default:
            break;
        }
    }
    if (pc_ >= ops_.size() && !waiting_ && !choosing_)
        ended_ = true;
}

void VnEngine::move_choice(int delta) {
    if (!choosing_ || pending_choices_.empty())
        return;
    const int n = static_cast<int>(pending_choices_.size());
    choice_sel_ = (choice_sel_ + delta + n) % n;
}

namespace {
// 6x6 Latin square solution for the Muramasa Magic Cube mini-game overlay.
constexpr int kCubeSolution[36] = {
    1, 2, 3, 4, 5, 6,
    4, 5, 6, 1, 2, 3,
    2, 3, 1, 6, 4, 5,
    5, 6, 4, 3, 1, 2,
    3, 1, 2, 5, 6, 4,
    6, 4, 5, 2, 3, 1,
};
constexpr bool kCubeClues[36] = {
    true,  false, true,  false, false, true,
    false, true,  false, true,  false, false,
    true,  false, false, false, true,  false,
    false, false, true,  false, false, true,
    false, true,  false, true,  false, false,
    true,  false, false, false, true,  true,
};
bool cube_is_solved(const int grid[36]) {
    // Accept ANY valid 6x6 Latin square (every row & column contains 1..6 exactly once).
    for (int r = 0; r < 6; ++r) {
        unsigned rmask = 0;
        unsigned cmask = 0;
        for (int c = 0; c < 6; ++c) {
            const int rv = grid[r * 6 + c];
            const int cv = grid[c * 6 + r];
            if (rv < 1 || rv > 6 || cv < 1 || cv > 6)
                return false;
            const unsigned rb = 1u << (rv - 1);
            const unsigned cb = 1u << (cv - 1);
            if ((rmask & rb) || (cmask & cb))
                return false;
            rmask |= rb;
            cmask |= cb;
        }
    }
    return true;
}
} // namespace

void VnEngine::open_cube() {
    for (int i = 0; i < 36; ++i) {
        cube_locked_[i] = kCubeClues[i];
        cube_grid_[i] = kCubeClues[i] ? kCubeSolution[i] : 0;
    }
    cube_sel_ = 1;
    cube_open_ = true;
    skip_mode_ = false;
    auto_mode_ = false;
}

void VnEngine::cube_move(int dx, int dy) {
    if (!cube_open_)
        return;
    if (cube_sel_ >= 36) {
        // Bottom action bar: 36=HINT, 37=SOLVE, 38=SKIP
        int idx = cube_sel_ - 36;
        if (dy < 0)
            cube_sel_ = 30 + idx * 2;
        else if (dx != 0)
            cube_sel_ = 36 + (idx + dx + 3) % 3;
        return;
    }
    int col = cube_sel_ % 6;
    int row = cube_sel_ / 6;
    if (dy > 0 && row == 5) {
        cube_sel_ = 36 + (col / 2);
        return;
    }
    col = (col + dx + 6) % 6;
    row = (row + dy + 6) % 6;
    cube_sel_ = row * 6 + col;
}

void VnEngine::cube_press() {
    if (!cube_open_)
        return;
    if (cube_sel_ == 36) { // HINT: fill one wrong/empty cell
        for (int i = 0; i < 36; ++i) {
            if (!cube_locked_[i] && cube_grid_[i] != kCubeSolution[i]) {
                cube_grid_[i] = kCubeSolution[i];
                show_toast("Hint filled", 1.0f);
                break;
            }
        }
    } else if (cube_sel_ == 37) { // SOLVE
        for (int i = 0; i < 36; ++i)
            cube_grid_[i] = kCubeSolution[i];
        cube_open_ = false;
        show_toast("Magic Cube solved!", 1.5f);
        run_until_pause();
        save_progress();
        return;
    } else if (cube_sel_ == 38) { // SKIP
        cube_open_ = false;
        run_until_pause();
        return;
    } else if (cube_sel_ < 36 && !cube_locked_[cube_sel_]) {
        cube_grid_[cube_sel_] = (cube_grid_[cube_sel_] % 6) + 1;
    }
    if (cube_is_solved(cube_grid_)) {
        cube_open_ = false;
        show_toast("Magic Cube solved!", 1.6f);
        run_until_pause();
        save_progress();
    }
}

void VnEngine::cube_back() {
    if (!cube_open_)
        return;
    if (cube_sel_ < 36 && !cube_locked_[cube_sel_] && cube_grid_[cube_sel_] > 0) {
        cube_grid_[cube_sel_] = 0;
    } else {
        cube_open_ = false;
        run_until_pause();
    }
}

void VnEngine::toggle_backlog() {
    backlog_open_ = !backlog_open_;
    if (backlog_open_)
        backlog_sel_ = backlog_.empty() ? 0 : static_cast<int>(backlog_.size()) - 1;
}

void VnEngine::scroll_backlog(int delta) {
    if (!backlog_open_ || backlog_.empty())
        return;
    const int n = static_cast<int>(backlog_.size());
    backlog_sel_ = std::max(0, std::min(n - 1, backlog_sel_ + delta));
}

void VnEngine::backlog_confirm() {
    if (!backlog_open_ || backlog_.empty())
        return;
    const BacklogEntry &e = backlog_[static_cast<std::size_t>(backlog_sel_)];
    // Try jumping straight to the matching rollback snapshot first; otherwise replay voice & close.
    for (int i = static_cast<int>(rollback_stack_.size()) - 1; i >= 0; --i) {
        if (rollback_stack_[static_cast<std::size_t>(i)].scenario == e.scenario &&
            rollback_stack_[static_cast<std::size_t>(i)].pc == e.pc) {
            const RollbackSnapshot snap = rollback_stack_[static_cast<std::size_t>(i)];
            backlog_open_ = false;
            restore_snapshot(snap);
            show_toast("Jumped to line");
            return;
        }
    }
    if (!e.voice.empty()) {
        play_voice(e.voice);
        show_toast("Replaying voice");
    } else {
        backlog_open_ = false;
    }
}

void VnEngine::advance() {
    if (backlog_open_) {
        backlog_confirm();
        return;
    }
    if (ui_hidden_) {
        ui_hidden_ = false;
        return;
    }
    if (choosing_) {
        last_select_ = choice_sel_ + 1;
        pending_choices_.clear();
        choosing_ = false;
        run_until_pause();
        save_progress();
        return;
    }
    if (ended_) {
        step_scenario(1);
        return;
    }
    if (trans_active_ || bg_fade_active_) {
        if (bg_fade_active_)
            clear_prev_bg();
        trans_active_ = false;
        return;
    }
    if (waiting_ && !line_fully_shown_) {
        line_fully_shown_ = true;
        line_done_elapsed_ = -1.f;
        return;
    }
    waiting_ = false;
    run_until_pause();
    if (++lines_since_autosave_ >= 25) {
        lines_since_autosave_ = 0;
        save_progress();
    }
}

void VnEngine::step_scenario(int delta) {
    if (scenarios_.empty())
        return;
    int idx = 0;
    for (std::size_t i = 0; i < scenarios_.size(); ++i) {
        if (scenarios_[i] == current_scenario_) {
            idx = static_cast<int>(i);
            break;
        }
    }
    idx = (idx + delta + static_cast<int>(scenarios_.size())) % static_cast<int>(scenarios_.size());
    stop_audio();
    clear_prev_bg();
    clear_char_textures();
    flash_active_ = false;
    trans_active_ = false;
    veil_from_a_ = veil_to_a_ = veil_cur_a_ = 0.f;
    veil_start_ = -1.f;
    veil_animating_ = false;
    cam_from_x_ = cam_from_y_ = cam_to_x_ = cam_to_y_ = 0;
    cam_start_ = -1.f;
    cam_zoom_from_ = cam_zoom_to_ = 1.f;
    cam_zoom_start_ = -1.f;
    shake_start_ = -1.f;
    shake_amp_ = 0;
    pending_choices_.clear();
    choosing_ = false;
    skip_mode_ = false;
    load_scenario(scenarios_[static_cast<std::size_t>(idx)], 0);
    save_progress();
}

} // namespace lr
