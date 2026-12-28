# Own platform layer: macOS and Linux, no third-party libraries

## Why

CBLOCK should be the project's own code in pure C, with nothing to download to play it. The effort after this goes into the game engine, so this work replaces what is borrowed and changes nothing about how the game plays.

## Goals

- Remove SDL2 and zlib.
- Build and run on macOS and Linux from the same source tree with `make`.
- Stay strict C89. No Objective-C or C++.
- Keep the game behaving as it does now.

## Not in this work

- Our own renderer (planned later). OpenGL stays.
- The C23 rewrite (planned later).
- Windows.
- Keyboard or mouse input.
- Engine features.

## What "our own code" means

The game may use only what the operating system provides:

| | macOS | Linux |
| --- | --- | --- |
| Window | Cocoa | Xlib |
| OpenGL | OpenGL framework | libGL (GLX) |
| VSync timing | CoreVideo display link | GLX swap control |
| Sound | AudioToolbox (Audio Queue) | ALSA |
| Controller | IOKit HID | evdev (`/dev/input`) |

The C library, including math and POSIX threads, is also allowed. On Linux, building needs a compiler, `make` and the X11, OpenGL and ALSA development packages. These are build requirements, not something this project can remove.

## Approaches

| Approach | Trade-off |
| --- | --- |
| **A. System libraries, our own code for the rest** (chosen) | Keeps the renderer, so the work stays small and engine work can resume soon |
| B. A, plus our own software renderer | Far more our own code, much bigger, and speed becomes a concern. Planned for later |

For macOS without Objective-C, Cocoa is called through the Objective-C runtime's C functions. It is wordier than Objective-C but keeps the project pure C. Apple's C headers used here were checked and compile under `-std=c89 -pedantic -Wall -Wextra` without warnings.

## Design

### Files

The headers in `include/platform/` stay the boundary. The game includes only those.

```text
src/platform/
  input.c            unchanged
  synth.c            sound effects and mixing, no operating system calls
  padmap.c           raw controller events to CBLOCK buttons, no OS calls
  mac/window.c       Cocoa window and OpenGL context
  mac/audio.c        Audio Queue output
  mac/pad.c          IOKit HID
  linux/window.c     Xlib window and GLX context
  linux/audio.c      ALSA output on its own thread
  linux/pad.c        evdev
  linux/glload.c     loads the OpenGL 3.3 functions
src/core/inflate.c   zlib stream decompression
```

The Makefile picks `mac/` or `linux/` from `uname`.

### Behaviour to keep

- Window titled CBLOCK, 800 × 600, centred, resizable, full resolution on high-DPI screens.
- Closing the window quits and saves.
- VSync setting, off by default. If the system refuses a change, the label shows the real state.
- The game rests while minimised.
- A controller can be plugged in or unplugged while the game runs.
- Stick dead zone 0.18 and trigger threshold 0.35.
- Sound: 44100 Hz mono, up to 8 voices, same effects. No sound device means a silent game, not a failure.

### Decompression

`inflate.c` reads a zlib stream (stored, fixed and dynamic Huffman blocks, Adler-32 check) into a buffer of known size. Damaged or oversized input returns failure and never writes past the buffer. The PNG reader in `texture.c` calls it in place of `uncompress`.

### Controllers

SDL currently turns any known controller into one standard layout. That becomes our job:

- **Linux:** the first target is the Hyperkin Duchess, handled by the kernel's `xpad` driver. `xpad` reports the left face button as `BTN_X` and the top one as `BTN_Y`; other drivers, PlayStation ones among them, number these two the other way round. So the mapping is per driver family, starting with Xbox.
- **macOS:** each controller model reports its own numbering. `padmap.c` holds a table per model, chosen by vendor and product number. We start with the owner's controller and add others as needed. An unknown controller is logged with its numbers.

This is the one real loss compared with today: fewer controllers will work until they are added.

### Later renderer

Nothing is built for it now. Keeping every operating system call inside `platform/` is enough for a software renderer to replace the drawing code later.

## Order of work

Each step leaves the game building and playable on macOS.

1. `inflate.c`; remove zlib.
2. Split `synth.c` and `padmap.c` out, with tests.
3. macOS window, sound and controller; remove SDL2.
4. Linux window, OpenGL loader, sound and controller.
5. Update the README.

## Testing

- Unit tests for `inflate.c` (fixed examples, the three shipped PNGs, truncated and corrupt input), the synth and the controller mapping. These run on both systems.
- macOS: build, tests and on-screen checks on this Mac.
- Linux: the owner tests on a second computer. A QEMU virtual machine can check that it builds and starts first.
- Controller feel and sound can only be judged by playing.

## Risks

- macOS may ask for permission before a program can read a controller. Check this first in step 3.
- OpenGL is deprecated on macOS. It works today; the later renderer is the way out.
- Linux needs X11. Wayland desktops run it through XWayland.
- Linux may deny access to `/dev/input` on some setups. The game then logs why.

## Left to the builder

Internal names, buffer sizes, how Linux notices a new controller, and test layout.

## Target hardware

| Computer | System | Controller |
| --- | --- | --- |
| Mac | macOS, Apple silicon | PlayStation 3 knockoff |
| Second computer | Zorin OS 18 (based on Ubuntu 24.04) | Hyperkin Duchess, wired Xbox |

The knockoff's vendor and product numbers, button numbering, and whether it needs a wake-up command are unknown. They are recorded from the real controller before the Mac controller code is written.
