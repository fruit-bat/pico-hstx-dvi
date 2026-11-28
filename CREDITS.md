# Credits

This project is under the MIT licence (see [LICENSE](LICENSE)), apart from the parts below, which come
from others and keep their own licences. Thanks to all of them.

## In this repository

| What | Where | From | Licence |
|------|-------|------|---------|
| The DVI output over HSTX that the library and each app's `main` started from, and the hello world's picture of mountains | `src/hstx_dvi_core.c`, `src/565stuff.c`, `apps/*/src/main.c*`, `apps/hstx_dvi_hello_world/images/mountains_640x480_rgb332.h`, `apps/pico_sdk_import.cmake` | Raspberry Pi's [pico-examples](https://github.com/raspberrypi/pico-examples) (`hstx/dvi_out_hstx_encoder`) | BSD 3-Clause, below |
| libtmt, the terminal for the tmt test | `src/libtmt/` | Rob King, [libtmt](https://github.com/deadpixi/libtmt) | BSD 3-Clause, in the files |
| The Lisp interpreter | `apps/hstx_dvi_lisp_test/src/lisp.c`, `lisp.hpp`, `lisp-repl.cpp`, `init_lisp.h` | Robert van Engelen, [lisp](https://github.com/Robert-van-Engelen/lisp) | BSD 3-Clause, in the files |
| The 8x8 font, used by the games, the text grid and the terminal | `src/font_inv.c`, made by `tools/hex2font8x8.py` | Viznut, [unscii-8-thin](http://viznut.fi/unscii/) | Public domain |
| The terminal's Terminus fonts | `src/hstx_dvi_fonts.c` | Dimitar Zhekov, [Terminus](https://terminus-font.sourceforge.net/), from the Linux console fonts | SIL Open Font License 1.1 |
| The terminal's VGA font | `src/hstx_dvi_fonts.c` | The IBM PC's VGA font, from the Linux console fonts | Bitmap fonts are generally held to be public domain |

The DVI connector's pinout is that of Luke Wren's [Pico DVI Sock](https://github.com/Wren6991/Pico-DVI-Sock).

### Elite

`hstx_dvi_wireframe_test` and `hstx_dvi_harmless` are a homage to **Elite**, by David Braben and Ian Bell
(Acornsoft, 1984), which they owe their ideas to: flying, trading and docking among galaxies made from a
handful of numbers. The ways the galaxies, the systems and the market prices are made follow the original
game's methods, as Ian Bell set them out in [Text Elite](http://www.elitehomepage.org/text/index.htm).
Everything else is our own: the ships (cats, and the dogs as the aliens), the stations, the seed and
syllables the galaxies are made from, the words that describe the systems, the goods' numbers, the ranks
and the stories. Thank you, David and Ian.

### The arcade games

The games in `hstx_dvi_sprite_test` (Invaders) and `hstx_dvi_defender` (Guardian) are in the style of
Taito's Space Invaders (1978) and Williams' Defender (1981). Their art, sounds and music are our own.

## Built in from elsewhere

The apps are built with these, checked out beside this project, so a UF2 contains parts of them:

| What | Used for | Licence |
|------|----------|---------|
| Raspberry Pi [Pico SDK](https://github.com/raspberrypi/pico-sdk) and [pico-extras](https://github.com/raspberrypi/pico-extras) | Everything | BSD 3-Clause |
| [TinyUSB](https://github.com/hathach/tinyusb), Ha Thach, in the SDK | USB serial, and the USB keyboard | MIT |
| [pico-vt](https://github.com/fruit-bat/pico-vt) | The terminal | MIT |
| [pico-nespad](https://github.com/fruit-bat/pico-nespad) | NES and SNES pads in the games | MIT |
| [pico-hid-host](https://github.com/fruit-bat/pico-hid-host), with code from TinyUSB and Ryan Wendland's [usb64](https://github.com/Ryzee119/usb64) | The USB keyboard (`GAME_USBKBD`, off by default) | MIT |
| [pico-ps2-keyboard](https://github.com/fruit-bat/pico-ps2-keyboard) | The PS/2 keyboard (`GAME_PS2KBD`, off by default) | MIT |
| [Pimoroni's pimoroni-pico](https://github.com/pimoroni/pimoroni-pico) | The SD card driver | MIT |
| [FatFs](http://elm-chan.org/fsw/ff/), ChaN, in pimoroni-pico | The FAT file system on the SD card | FatFs licence (BSD-style, 1 clause) |
| [CPM-Emulator](https://github.com/fruit-bat/CPM-Emulator), Marc Sibert, forked | CP/M, in `hstx_dvi_cpm` | Apache 2.0 |
| [Z80](https://github.com/redcode/Z80) and [Zeta](https://github.com/redcode/Zeta), Manuel Sainz de Baranda y Goñi, in CPM-Emulator | The Z80, in `hstx_dvi_cpm` | LGPL 3.0: as the whole source is here, it can be rebuilt with a changed Z80 |

CP/M 2.2 itself, which `hstx_dvi_cpm` loads from the SD card, isn't included. Digital Research's CP/M was
released for free use by its later owners (see [the Unofficial CP/M Web site](http://www.cpm.z80.de/)).

## Raspberry Pi's licence

For the parts from pico-examples and the Pico SDK:

```
Copyright 2020 (c) 2020 Raspberry Pi (Trading) Ltd.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
   disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
   disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products
   derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```
