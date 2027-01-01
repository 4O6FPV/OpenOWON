<p align="center">
  <img src="docs/logos/logo-with-graph.svg" width="55%" alt="OpenOWON">
</p>

# OpenOWON

**Your OWON bench meter, set free.** OpenOWON is open-source firmware for
the OWON XDM1241 and XDM1041 that does everything the stock firmware does,
faster, and adds what it never had: live graphs, a big data log, power
measurement, a threshold alarm, Wi-Fi and more.

It installs over USB in a few clicks, without opening the case. Your
meter's factory calibration is used as it is and never touched, and OWON's
own firmware is always one click away.

<p align="center">
<img src="docs/screens/on-the-meter.gif" width="80%" alt="OpenOWON on an XDM1241: probing a 1.5 kΩ resistor, autoranging from overload to the reading">
</p>

## Why OpenOWON

- ⚡ **Fast.** Autoranging lands on the right range in under a second, and
  readings come up to 16 times a second. Stock manages 1 to 3.
- 📈 **It shows you more.** A live trend graph, a histogram and statistics
  right on the meter, under the reading or full screen.
- 💾 **It remembers more.** 10,668 logged readings instead of 1,000, taken
  every 15 ms to every 5 minutes, and they survive a power cut.
- 🔔 **It watches for you.** Set a threshold and the meter beeps when the
  reading crosses it, so your eyes can stay on the probes.
- 📶 **It talks.** SCPI over USB, a live view in your browser, and with
  the OpenOWON Link, the whole meter on your Wi-Fi.
- 🛡️ **It's safe to try.** Calibration is never written, and going back to
  stock takes one click.

## Features

### Measure faster
- **Autoranging that doesn't hunt:** straight to the right range, typically
  in under a second. Stock takes several.
- **0.5 to 16 readings a second,** your choice. Even the calmest setting is
  faster than stock's fastest, and VLO and ULO give you one steady,
  averaged reading every second or two.
- **A continuity beeper that keeps up:** it sounds within tens of
  milliseconds of the probes touching.
- **Readings you can trust:** no wrong first value when you connect a
  source, and capacitance up to 500 µF that reads like OWON's latest stock
  firmware (V4.9.1), on to 50 mF.

### See more
- **Live graphs:** a trend graph and a histogram, full screen or under the
  reading, with min, max, average and standard deviation.
- **A bar graph with a real scale:** 44 segments and a ruler, and it keeps
  following the input while HOLD keeps the digits.
- **Steady digits:** the decimal point and digits stay put as the reading
  changes, so your eye doesn't have to chase them.
- **Nine colour themes,** from OWON's own yellow and cyan to amber, paper,
  phosphor-green and sage, with labels set in Fira Mono.

### Record more
- **A data log of 10,668 readings:** every 15 ms to every 5 minutes, kept
  through power cuts, browsed on the meter, downloaded over USB.
- **169 saved readings,** each with its unit and time: press RECORD twice,
  then F1.
- **Power and energy:** watts, Wh and Ah from one current and voltage
  connection.

### Work smarter
- **A threshold alarm on every measuring screen,** each with its own
  threshold and unit; a green bell in the top bar shows it's armed.
- **HOLD that holds:** HOLD and auto-hold, shown in red while a value is
  held, with autoranging carrying on behind them.
- **More tools:** AC + DC on one input, PT1000 sensors, an extra DC volts
  digit (HI-RES), and a duty-cycle warning for the 10 A input.
- **Options on F5:** the meter's settings in the soft keys, with the
  reading still on screen and updating.
- **A nicer meter to live with:** an adjustable beeper and key click, a
  backlight that dims without whining, auto power-off, and every setting
  remembered.

### Connect it
- **SCPI remote control** over USB, with stock's reply formats, so
  existing scripts keep working.
- **Live view in your browser** from the installer app: a big reading,
  scientific plots, statistics and every control, over the USB cable.
- **OpenOWON Link (optional):** an ESP32-C3 board in place of the meter's
  USB board puts the same page on your Wi-Fi, for a phone or any computer.
  It keeps USB working, serves SCPI on port 5025 for sigrok and other
  instrument software, and installs updates itself
  ([build it](docs/link.md)).
- **One-click updates:** the installer app tells you when a new release is
  out, the Link checks when you ask, and either installs it for you.

<p align="center">
<img src="docs/screens/hero-mini-trend.png" width="32%" alt="The reading with its trend underneath, synthwave theme">
<img src="docs/screens/hero-histogram.png" width="32%" alt="Histogram of a noisy input, paper theme">
<img src="docs/screens/hero-mini-hist.png" width="32%" alt="The reading with its histogram underneath, amber theme">
</p>

Every feature, side by side with stock: [OpenOWON compared with
stock](docs/comparison.md). How to use them: the [user
guide](docs/features.md).

## Supported meters

| Meter | Supported |
| --- | :---: |
| OWON XDM1241 | ✓ |
| OWON XDM1041 | ✓ |
| XDM1241 / XDM1041 with the older STM32F103 board | not yet |
| OWON XDM2041 | not yet |
| [OpenOWON Link](docs/link.md) (XDM1241 and XDM1041) | ✓ |

OpenOWON runs on the digital board with the GD32F303 chip. Meters that
came with stock V3.x or V4.x have it so far; V2.x meters have the older
STM32F103, and V1.x is less clear. The [install
guide](docs/install.md#which-meters-it-runs-on) shows how to check yours
and lists every meter reported so far.

## Installing

You need the meter's USB cable and a Windows, macOS or Linux computer.

1. Download the **installer app** for your computer from
   [Releases](https://github.com/halucinatedhex/OpenOWON/releases).
2. Download OWON's stock firmware,
   [`XDM1041_OS_V4.9.1_20260111.bin`](https://github.com/halucinatedhex/OpenOWON/raw/main/firmware/XDM1041_OS_V4.9.1_20260111.bin).
   It's your way back to stock: OWON doesn't publish it, and the meter's
   own copy can't be backed up.
3. Open the app, choose the meter's port, then press **Back up** to save
   your calibration.
4. Choose the stock file under **Stock firmware (way back)**, press
   **Install**, and confirm. Switch the meter off and on again when the
   app asks.

Later updates are one click, with no power cycle: the app tells you when a
newer release is out and downloads it for you. **Restore stock** puts
OWON's firmware back.

<p align="center">
<img src="docs/screens/installer-app.png" width="60%" alt="The OpenOWON installer app">
</p>

The [install guide](docs/install.md) has the details, troubleshooting, and
the command-line installer.

### Testing a release candidate

Release candidates come out as
[pre-releases](https://github.com/halucinatedhex/OpenOWON/releases) for
anyone who'd like to try the next version early. The app and the Link
never offer them: download the RC's `.bin` and choose it in the installer
app, or on the Link page under ⚙ → Firmware. Going back is the same with
the current release's `.bin`. What to check is in the
[RC's bench card](docs/releases/next-rc-test.md); tell us how it went in
[Discussions](https://github.com/halucinatedhex/OpenOWON/discussions),
an issue or on the forum.

## Documentation

- [Install guide](docs/install.md)
- [User guide](docs/features.md): keys, screens, menus, recording
- [Remote control (SCPI)](docs/scpi.md)
- [Developer guide](docs/developer-guide.md)
- [OpenOWON Link](docs/link.md): the meter on your Wi-Fi, with an ESP32-C3 inside it
- [All documentation](docs/README.md), including how the stock firmware
  and hardware were reverse-engineered

## Safety

- **Your factory calibration is never written.** The firmware only reads
  it, and the installer can't send the bootloader command that rewrites it.
- **Avoid the stock firmware's hidden service menus and commands** (the
  UTILITY-MATH / UTILITY-DUAL key sequences and `INT:START`): they can
  erase calibration ([details](docs/community-research.md)).

## Building from source

```sh
make setup              # once: checks the reference firmware image, generates fonts
make check              # all tests, the simulator and the firmware builds; no meter needed
make sim                # run the whole meter on your computer (screenshots in build/)
pio run -e xdm1241-ui   # the firmware: .pio/build/xdm1241-ui/firmware.bin
```

Needs [PlatformIO](https://platformio.org) and Python 3. Start with the
[developer guide](docs/developer-guide.md); planned work is in the
[backlog](docs/backlog.md).

## Contributing

Pull requests, bug reports, install reports and RC testing are all
welcome: see [CONTRIBUTING.md](CONTRIBUTING.md). Questions and ideas go in
[Discussions](https://github.com/halucinatedhex/OpenOWON/discussions). Issues labelled
[`help wanted`](https://github.com/halucinatedhex/OpenOWON/labels/help%20wanted)
need test gear or a second meter; [`good first issue`](https://github.com/halucinatedhex/OpenOWON/labels/good%20first%20issue)
ones are small.

## Credits

OpenOWON stands on what other owners found and shared:

- **The EEVblog community**, in the thread
  [OWON XDM1041, the unknown multimeter](https://www.eevblog.com/forum/testgear/owon-xdm1041-the-unknown-multimeter/):
  five years of measurements, hardware revisions, stock's quirks and the
  service commands to avoid. Our [summary](docs/community-research.md)
  cites posts by number.
- **Petteri Aimonen**,
  [owon-xdm2041-info](https://github.com/PetteriAimonen/owon-xdm2041-info):
  OWON's bootloader protocol (the reason this installs over USB at all),
  the calibration record, and decoded HY3131 captures of the sibling
  XDM2041, which our recovered register table was checked against.
- **TheHWcave**, [OWON-XDM1041](https://github.com/TheHWcave/OWON-XDM1041):
  the SCPI command list, a logger, and OWON's updater with firmware 2.1.2,
  the image this project's reverse engineering started from.
- **Digilent**,
  [Arduino-DMMShield-Library](https://github.com/Digilent/Arduino-DMMShield-Library):
  an open HY3131 driver, our reference for the chip's register layout.
- **aziemer**, [Project Phoenix](https://github.com/aziemer/Project-Phoenix):
  open firmware for the XDM2041 family, proof that a replacement was
  possible.
- **Elektroarzt**'s ESP32 interface board (`owon-xdm-remote`, EEVblog #256),
  the model for our own Wi-Fi plans.

Tools: [Ghidra](https://ghidra-sre.org),
[Unicorn](https://www.unicorn-engine.org) (stock's front-end table was
recovered by running v2.1.2 in it), [PlatformIO](https://platformio.org),
[Unity](https://www.throwtheswitch.org/unity). Labels are set in
[Fira Mono](https://github.com/mozilla/Fira), with the alarm bell from
[Noto Sans Symbols 2](https://fonts.google.com/noto/specimen/Noto+Sans+Symbols+2)
(SIL Open Font License, `lib/ui/LICENSE-Fira` and `lib/ui/LICENSE-NotoSansSymbols2`).

## Licence

OpenOWON is free software under the [GNU General Public License v3.0](LICENSE):
use it, change it and share it; if you distribute it, changed or not,
share the source under the same licence. The label font keeps its own
licence (SIL OFL 1.1, `lib/ui/LICENSE-Fira` and `lib/ui/LICENSE-NotoSansSymbols2`).

## Not affiliated with OWON

An independent project. OWON's stock firmware images are redistributed in
`firmware/` (catalog, sources and checksums in its README), as a way back to
stock and for analysis; they remain OWON's code. OWON's manual and the
datasheets are not included: the READMEs in `docs/manual/` and
`docs/datasheets/` say where to get them.
