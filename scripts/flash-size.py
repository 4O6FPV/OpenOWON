#!/usr/bin/env python3
"""The image's size: what is used, what is free, and where it went.

The meter's application region is 18 of OWON's 10,240-byte bootloader packs
(184,320 bytes, 0x08002800-0x0802F7FF; linker/app.ld). A 19th pack would
reach the data log at 0x08030000, so the region is the hard limit.

The number that matters is text+data: what the bootloader has to program.
The breakdown by area is a reading aid, not a budget: it is bucketed by
symbol name, so it is approximate.

    scripts/flash-size.py                    the xdm1241-ui image
    scripts/flash-size.py --cap 184320       fail if it grew past this
    scripts/flash-size.py --elf other.elf    a different image
    scripts/flash-size.py --json             machine-readable

Exit status is 1 when the image is over the cap, so CI can use it as a gate.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

# The app region: 18 packs of 10,240 bytes (linker/app.ld).
REGION_BYTES = 18 * 10240

# The cap: the size of the app region, which is the hard limit. The cap does
# not move as the work grows - the region does not grow either - so no change
# has to raise it, and none can raise it past what the linker allows
# (linker/app.ld: an image that outgrows the region fails to link, and the
# installers refuse a 19th pack).
#
# Growth is watched rather than blocked: `make size` prints what is free, and
# docs/flash-budget.md has the history and the per-area breakdown.
CAP_BYTES = REGION_BYTES

DEFAULT_ELF = ".pio/build/xdm1241-ui/firmware.elf"

# Which area a symbol belongs to, by name. The order matters: the first
# match wins. "other" is everything the meter does that is not UI.
BUCKETS = [
    ("fonts", re.compile(r"^(lf_|stock_font|font)")),
    ("panel", re.compile(r"^panel_")),
    ("ui-draw", re.compile(r"^(screen_|ui_|fb_|rail|title_case|trace_)")),
    ("menu", re.compile(r"^(menu_|setreg)")),
    ("app", re.compile(r"^(app_|readout_|cal_|saved_|record_|dual_|graph_|rec_|save_|power_|wifi_)")),
    ("measure", re.compile(r"^(meas_)")),
    ("scpi", re.compile(r"^(scpi_)")),
    ("hal", re.compile(r"^(h_|serial_|real_configure|run_one|configure)")),
    ("libc", re.compile(r"^(_|__|printf|dtoa|mprec|nano)")),
]
OTHER = "other"


def find_tool(name):
    """The ARM toolchain's bin/<name>: in the PlatformIO packages, or $ARM_BIN."""
    candidates = []
    env = os.environ.get("ARM_BIN")
    if env:
        candidates.append(os.path.join(env, name))
    home = os.path.expanduser("~")
    candidates.append(os.path.join(home, ".platformio", "packages",
                                    "toolchain-gccarmnoneeabi", "bin", name))
    for c in candidates:
        if os.path.isfile(c) and os.access(c, os.X_OK):
            return c
    found = shutil.which(name)
    return found


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def section_sizes(elf):
    """text, data and bss from arm-none-eabi-size."""
    size = find_tool("arm-none-eabi-size")
    if not size:
        raise SystemExit("arm-none-eabi-size not found (set ARM_BIN)")
    out = run([size, elf]).splitlines()
    parts = out[1].split()
    return int(parts[0]), int(parts[1]), int(parts[2])


def symbols(elf):
    """(size, name) for every symbol, biggest first."""
    nm = find_tool("arm-none-eabi-nm")
    if not nm:
        raise SystemExit("arm-none-eabi-nm not found (set ARM_BIN)")
    out = run([nm, "--size-sort", "-S", elf])
    rows = []
    for line in out.splitlines():
        p = line.split()
        if len(p) < 4:
            continue
        try:
            size = int(p[1], 16)
        except ValueError:
            continue
        rows.append((size, p[2], p[3]))
    return rows


def bucket_of(name):
    for label, pattern in BUCKETS:
        if pattern.match(name):
            return label
    return OTHER


def breakdown(elf):
    """The bytes per area, and the biggest symbols."""
    areas = {}
    biggest = []
    for size, kind, name in symbols(elf):
        if kind not in "TtWwRrDd":
            continue                      # .bss and .data's init are RAM
        areas[bucket_of(name)] = areas.get(bucket_of(name), 0) + size
        biggest.append((size, name))
    biggest.sort(reverse=True)
    return areas, biggest


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--elf", default=DEFAULT_ELF, help="the image to measure")
    ap.add_argument("--cap", type=int, default=CAP_BYTES,
                    help="fail if text+data is above this (0 disables)")
    ap.add_argument("--json", action="store_true", help="machine-readable output")
    args = ap.parse_args()

    if not os.path.isfile(args.elf):
        raise SystemExit(f"{args.elf} not found: run 'pio run -e xdm1241-ui' first")

    text, data, bss = section_sizes(args.elf)
    used = text + data
    free = REGION_BYTES - used
    areas, biggest = breakdown(args.elf)

    if args.json:
        print(json.dumps({"text": text, "data": data, "bss": bss, "used": used,
                          "region": REGION_BYTES, "free": free,
                          "cap": args.cap, "areas": areas,
                          "biggest": [{"size": s, "name": n} for s, n in biggest[:25]]},
                         indent=2, sort_keys=True))
    else:
        print(f"image        {args.elf}")
        print(f"text+data    {used:>7,} bytes")
        print(f"region       {REGION_BYTES:>7,} bytes  (18 packs, linker/app.ld)")
        print(f"free         {free:>7,} bytes  ({100.0 * free / REGION_BYTES:.1f}%)")
        print(f"cap          {args.cap:>7,} bytes"
              + ("" if args.cap else "  (not checked)"))
        print(f"ram (bss)    {bss:>7,} bytes")
        print()
        print("by area (approximate; bucketed by symbol name)")
        for label, size in sorted(areas.items(), key=lambda kv: -kv[1]):
            print(f"  {label:<10} {size:>7,}")
        print()
        print("the biggest symbols")
        for size, name in biggest[:12]:
            print(f"  {size:>7,}  {name}")

    if args.cap and used > args.cap:
        print(f"\nOVER CAP by {used - args.cap:,} bytes", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
