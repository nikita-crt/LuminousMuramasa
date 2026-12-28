"""Unit tests for the Muramasa Squirrel -> LRVN compiler."""

from __future__ import annotations

import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import sq_compile


class TestSqCompile(unittest.TestCase):
    def test_ascii_stem_preserves_ascii_assets(self) -> None:
        self.assertEqual(sq_compile.ascii_stem("@mbgm29", is_char=False), "mbgm29")

    def test_ascii_stem_hashes_japanese_and_preserves_prefix(self) -> None:
        bg = sq_compile.ascii_stem("bg023_弥源太の家_03a.png", is_char=False)
        ev = sq_compile.ascii_stem("ev01_戦闘シーン.png", is_char=False)
        self.assertTrue(bg.isascii() and bg.startswith("bg023_"))
        self.assertTrue(ev.isascii() and ev.startswith("ev01_"))

    def test_ascii_stem_groups_character_poses_by_4char_slot(self) -> None:
        normal = sq_compile.ascii_stem("st景明_通常_制服.png", is_char=True)
        combat = sq_compile.ascii_stem("st景明_戦闘_私服.png", is_char=True)
        other = sq_compile.ascii_stem("st村正_通常_私服.png", is_char=True)
        self.assertTrue(normal.isascii() and combat.isascii())
        self.assertNotEqual(normal[0], "c")
        self.assertEqual(normal[:4], combat[:4])
        self.assertNotEqual(normal[:4], other[:4])

    def test_encode_lrvn_roundtrip(self) -> None:
        st = sq_compile.StrTab()
        ops = [
            (sq_compile.OP_TEXT, [st.intern("Kageaki"), st.intern("ma00_0000010a00"), st.intern("Test line.")]),
        ]
        blob = sq_compile.encode_lrvn(ops, st)
        magic, ver, op_count, _ = struct.unpack_from("<4sIII", blob, 0)
        self.assertEqual(magic, b"LRVN")
        self.assertEqual(ver, 1)
        self.assertEqual(op_count, 1)


if __name__ == "__main__":
    unittest.main()
