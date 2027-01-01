#!/usr/bin/env python3
"""Every app image resets the chip with r6 at 0 (hal_reset()).

OWON's bootloader compares the length of an install's last pack with r6
before it ever sets it, and the CPU keeps r6 through a reset. At 1 the pack
ends after its first byte, still acknowledged, and an installer that sends no
tail pack (a Link up to 0.2.6-rc2) leaves the image cut short. The compiler
put a 1 there in 0.2.6-rc1 unnoticed, so this looks at the built images:
`movs r6, #0` directly before the write to AIRCR, and no other reset.

Skipped, and says so, without an app build (pio run). `make check` builds
them first."""
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENVS = ("xdm1241", "xdm1241-serial", "xdm1241-panel", "xdm1241-ui", "xdm1241-bench")
# movs r6, #0; str rX, [rY]; dsb; b .
SAFE = re.compile(rb"\x00\x26[\x00-\x3f]\x60\xbf\xf3\x4f\x8f\xfe\xe7", re.S)
REQUEST = struct.pack("<I", 0x05FA0004)          # AIRCR's key and SYSRESETREQ, one for each reset
MOVT = re.compile(rb"\xc0\xf2\xfa[\x50-\x5e]", re.S)      # the key built by movt rX, #0x05FA instead


def resets(img):
    return len(SAFE.findall(img)), img.count(REQUEST) + sum(m.start() % 2 == 0 for m in MOVT.finditer(img))


BUILT = [e for e in ENVS if (ROOT / ".pio/build" / e / "firmware.bin").is_file()]


class ResetLeavesR6AtZero(unittest.TestCase):
    @unittest.skipUnless(BUILT, "NOT CHECKED: no app build, run pio run first")
    def test_built_images(self):
        for env in BUILT:
            safe, requests = resets((ROOT / ".pio/build" / env / "firmware.bin").read_bytes())
            self.assertEqual(safe, requests, "%s: %d resets, %d with r6 at 0" % (env, requests, safe))
            if env == "xdm1241-ui":
                self.assertEqual(safe, 1, "xdm1241-ui: DIAG:RESET's reset not found")


    def test_other_ways_to_the_constant(self):
        safe = bytes.fromhex("0026 0b60 bff34f8f fee7") + REQUEST
        self.assertEqual(resets(safe), (1, 1))
        self.assertEqual(resets(safe + REQUEST), (1, 2))
        # movw r3, #4; movt r3, #0x05FA
        self.assertEqual(resets(safe + bytes.fromhex("40f20403 c0f2fa53")), (1, 2))


if __name__ == "__main__":
    print("test_reset_r6: " + (", ".join(BUILT) or "NO IMAGE BUILT, nothing checked"))
    unittest.main(verbosity=0)
