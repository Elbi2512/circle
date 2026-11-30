# Quatom

Quatom is an Acorn Atom emulator based on a decomposition of Tom Walker's
version and adapted to run on a 64-bit, multi-core Raspberry Pi Zero 2 W.

## Features

- Four Atom emulators run simultaneously, each in its own area of the HDMI
  display.
- Select a core with F1-F4, or display a core full-screen with F5-F8.
- Each core has its own MMC-based file system.
- The PS/2 keyboard is mapped to the Atom key matrix. For example, `@` is
  translated to the appropriate Atom key combination.
- The active core's speaker output (PPI port `$B002`, bit 2) is sent to HDMI
  as 48 kHz PCM. Audio is generated from timestamped speaker transitions, so
  pitch follows the Atom CPU timing, including Turbo Mode. HDMI audio must be
  enabled on the display or receiver.
- Core load and a virtual printer window are shown beside the Atom displays.

## Keyboard controls

| Key | Action |
| --- | --- |
| F1-F4 | Select the active Atom core. Keyboard input and audio follow the selected core. |
| F5-F8 | Show the corresponding core full-screen. |
| F9 | Toggle full-screen mode for the active core. |
| F11 | Toggle Turbo Mode for the active core (1 MHz / 5 MHz). |
| F12 | Reset the active core. |
| Tab | Atom COPY key. |
| Key above Tab | Send CTRL-L (useful for clearing the screen). |
| Print Screen / Shift-Print Screen | Toggle the virtual printer for a core. |

In normal mode, each Atom runs at the original 1 MHz speed and uses about 17%
of a core. Turbo Mode raises the speed to approximately 5 MHz. VSync remains
at 50 Hz, so a held key does not generate repeated keystrokes.

The printer function is enabled with CTRL-B / CTRL-C. Printer output appears
in the virtual printer window and scrolls like paper from a classic
paper-feed calculator.

## Shared memory

Core 0 handles the shared file system, display, and keyboard input. The cores
share 256-byte memory pages using the BBC naming convention (Jim, Fred,
Sheila), with pages dedicated to contributors to the Acorn Atom or this
emulator:

| Page | Name | Contributor |
| --- | --- | --- |
| 04 | Gera | Gerard Borghaerts |
| 05 | Rola | Roland Leurs |
| 06 | Kevo | Kees van Oss |
| 07 | Towa | Tom Walker |

Each core can read and write its own page and read the other cores' pages.

## System registers

- `?#BFE1` prints the ID of the core that processed the request.
- `#BFE2` provides time/date fields. Write an index to `$BFE2`, then read the
  selected value:

  | Index | Value |
  | --- | --- |
  | 0 | Status / number of available registers (8) |
  | 1 | Day of week (0 = Monday, 6 = Sunday) |
  | 2 | Day of month |
  | 3 | Month (1-12) |
  | 4 | Year modulo 100 |
  | 5 | Hour |
  | 6 | Minute |
  | 7 | Second |
  | 8 | Milliseconds scaled to 0-255 |

- `$BFE3` controls WiFi configuration: write `0` to remove
  `wpa_supplicant.conf`, or write `$2A` to copy `wpa_supplicant.con` to
  `wpa_supplicant.conf`.
- Reading `$BFE4` returns `0` when connected to the router and `1` when not
  connected.

A hard reset of the Raspberry Pi is required for WiFi configuration changes
to take effect.

## SD card and development

The `SD content` directory contains the baseline files for the Atom SD card.
The card also includes the development kernel, which displays a rainbow screen
after boot and allows the Atom kernel to be uploaded during development. To
run the Atom kernel directly, copy it to the SD card, insert the card into the
Pi, and boot.

For serial upload and debugging, connect GND to GND, TX to RX, and RX to TX.
Use 3.3 V signal levels.

The SD card includes `atomMP5.bin`, an animated MP5 Atom consisting of 168
combined 256 x 142, 32-bit BMP frames.

For Atom debugging, a `#define debug` option is available and disabled by
default.

## Acknowledgements

Thanks to the makers and designers of:

- Raspberry Pi Zero 2 W
- The Circle framework
- Roland, for his bright ideas
- Acorn Ltd., whose Atom helped launch my career in IT

## Change log

- **0.9** - First beta version for in-depth testing.
- **0.91** - Fixed monochrome colour mode; added a debugger option via
  `#define` to reduce code size.
- **0.92** - Fixed scaling for modes 3, 7, and 11; fixed screen cleanup after
  full-screen mode; added a check for connection to the actual network and
  reflected the status at `$BFE4`.
- **0.93** - Bug fixes based on testing.
- **0.94** - Additional bug fixes after another review.
- **0.95** - Fixed IRQ handling in the 6522 in code; moved MMC to page `$B5xx`;
  remapped the shared pages between cores to `$B1xx-$B4xx` (255 bytes per
  core).
- **0.96** - Added the framework for `#define USE_HW_GPIO 0` to support
  Roland's QuanTom drop-in board.
- **0.97** - Added HDMI speaker output for the active core.
