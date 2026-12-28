# Own Platform Layer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace SDL2 and zlib with the project's own code, and run on macOS and Linux.

**Architecture:** The headers in `include/platform/` stay the only door to the operating system. Logic with no system calls (decompression, sound synthesis, controller mapping) is split out and unit tested. Each system gets its own window, sound and controller files, chosen by the Makefile.

**Tech Stack:** C89, OpenGL 3.3, Cocoa through the Objective-C runtime, Audio Queue, IOKit HID, Xlib, GLX, ALSA, evdev.

**Spec:** `documents/specs/2026-12-28-own-platform-layer-design.md`

## Global Constraints

- C only, `-std=c89 -pedantic -Wall -Wextra`, zero warnings. No Objective-C or C++.
- Allowed outside code: the C library (including math and POSIX threads), Cocoa, OpenGL, AudioToolbox, IOKit and CoreFoundation on macOS; Xlib, libGL, ALSA and the kernel's input interface on Linux.
- Controller input only. No new keyboard or mouse controls.
- Window "CBLOCK", 800 x 600, centred, resizable, full high-DPI resolution. VSync off by default.
- Stick dead zone 0.18 per axis. Trigger pressed above 0.35.
- Sound 44100 Hz, mono, 16-bit, 8 voices.
- No behaviour changes beyond these.
- Work on branch `own-platform`. Commit locally after each task. Push only when the owner says so.
- After a header edit run `make clean`; the Makefile does not track headers.
- When finished, check the game's screens for text the player does not need (`CLAUDE.md`).

## Review Focus

1. Controller unplugged while a button or stick is held: nothing stays held. (Task 6, Task 9)
2. No sound device, or it disappears: the game runs silently and does not hang on quit. (Task 5, Task 8)
3. Closing the window, or Cmd+Q on macOS: the open world is saved. (Task 6, Task 7)
4. Linux has several input devices, some not gamepads, or denies access: the gamepad is picked, or the reason is logged. (Task 3, Task 9)
5. Resizing, minimising and restoring on a high-DPI screen: the picture fills the window at full resolution. (Task 6, Task 7)

---

### Task 1: Own decompression, zlib removed

**Files:**
- Create: `include/core/inflate.h`, `src/core/inflate.c`
- Modify: `src/gfx/texture.c`, `Makefile` (drop `-lz`, add `src/core/inflate.c` to `TEST_SRCS`)
- Test: `tests/test_main.c`

**Interfaces:**
- Produces: `cb_bool cb_inflate_zlib(const u8 *in, size_t in_len, u8 *out, size_t out_cap, size_t *out_len);` False on any malformed, truncated or oversized input. Never writes past `out_cap`. Verifies the Adler-32.

- [ ] **Step 1: Write failing tests** `test_inflate`: byte arrays made with Python's `zlib.compressobj` for a stored block (level 0), a fixed Huffman block (strategy `Z_FIXED`), a dynamic block with back-references, and empty input. Each asserts true, exact length and `memcmp == 0`. Assert false for: every proper prefix of the dynamic stream, one flipped checksum byte, `out_cap` one byte short (with a guard byte after the buffer unchanged), block type 3, a distance before the start of output.
- [ ] **Step 2:** `make test`. Expected: link failure, `cb_inflate_zlib` undefined.
- [ ] **Step 3: Implement** canonical Huffman decoding by code-length counts (RFC 1950 and 1951).
- [ ] **Step 4:** `make test`. Expected: 0 failed.
- [ ] **Step 5: Add failing PNG test** `test_shipped_pngs`: for `atlas.png`, `ps1_buttons.png` and `font8x8.png`, join the IDAT chunks and assert `cb_inflate_zlib` succeeds with lengths 65664, 8208 and 24624. Then swap `uncompress` for it in `texture.c` and remove zlib from the include and Makefile.
- [ ] **Step 6:** `make clean && make && make test && otool -L build/cblock`. Expected: 0 failed, no `libz`. `make run` shows textures, font and button icons.
- [ ] **Step 7:** Commit `Replace zlib with our own inflate`.

### Task 2: Sound synthesis split from output

**Files:**
- Create: `include/platform/synth.h`, `src/platform/synth.c`
- Modify: `src/platform/audio.c` (keeps only device handling and locking), `Makefile`
- Test: `tests/test_main.c`

**Interfaces:**
- Produces: `CB_AUDIO_RATE 44100`; `typedef struct cb_synth { cb_voice voices[8]; u32 seed; } cb_synth;`; `void cb_synth_reset(cb_synth *s);`; `void cb_synth_play(cb_synth *s, cb_sfx_id id);`; `void cb_synth_render(cb_synth *s, s16 *out, u32 frames);`

- [ ] **Step 1: Failing tests** `test_synth`: after reset, 512 rendered frames are all 0; after `cb_synth_play(CB_SFX_BREAK)` some frame is non-zero; after 44100 more frames a render is all 0; with all 9 effects played (more than 8 voices) every sample is within ±26600; an id of `CB_SFX_NONE` or `CB_SFX_COUNT` leaves silence.
- [ ] **Step 2:** `make test`. Expected: undefined `cb_synth_reset`.
- [ ] **Step 3: Implement** by moving the voice code from `audio.c` unchanged.
- [ ] **Step 4:** `make test` then `make run`. Expected: 0 failed; menu sounds as before.
- [ ] **Step 5:** Commit `Split sound synthesis from audio output`.

### Task 3: Controller mapping

**Files:**
- Create: `include/platform/padmap.h`, `src/platform/padmap.c`
- Modify: `Makefile`
- Test: `tests/test_main.c`

**Interfaces:**
- Produces:
  - `typedef struct cb_pad_state { cb_bool button[CB_PAD_COUNT]; f32 lx, ly, rx, ry; } cb_pad_state;`
  - `f32 cb_padmap_stick(s32 value, s32 min, s32 max);` to -1..1 with the dead zone
  - `cb_bool cb_padmap_trigger(s32 value, s32 min, s32 max);`
  - `void cb_padmap_xpad(cb_pad_state *s, u32 type, u32 code, s32 value, s32 min, s32 max);`
  - `cb_bool cb_padmap_is_gamepad(const u8 *key_bits, size_t len);` true when bit `0x130` is set
  - `void cb_padmap_apply(const cb_pad_state *s);` calls `cb_input_set_pad_button` and `cb_input_set_pad_sticks`

- [ ] **Step 1: Failing tests** `test_padmap`:
  - `stick(0,-32768,32767) == 0`, `stick(32767,...) == 1`, `stick(-32768,...) == -1`, `stick(128,0,255) == 0`, a value at 0.17 gives 0 and at 0.19 does not.
  - `trigger(350,0,1000)` false, `trigger(360,0,1000)` true.
  - xpad buttons (type 1): `0x130` CROSS, `0x131` CIRCLE, `0x133` SQUARE, `0x134` TRIANGLE, `0x136` L1, `0x137` R1, `0x13a` SELECT, `0x13b` START.
  - xpad axes (type 3): `0x02` L2, `0x05` R2, `0x00`/`0x01` left stick, `0x03`/`0x04` right stick, `0x10` value -1 LEFT and 1 RIGHT, `0x11` value -1 UP and 1 DOWN; value 0 releases both.
  - `is_gamepad` true with bit `0x130`, false with only bit `0x120` (a joystick) and with a short buffer.
- [ ] **Step 2:** `make test`. Expected: undefined symbols.
- [ ] **Step 3: Implement** in `padmap.c`, with the codes defined there so it builds on macOS.
- [ ] **Step 4:** `make test`. Expected: 0 failed.
- [ ] **Step 5:** Commit `Add controller mapping`.

### Task 4: Record the Mac controller (needs the owner)

**Files:**
- Create: `tools/padprobe_mac.c`, `documents/notes/ps3_knockoff_controller.txt`
- Modify: `include/platform/padmap.h`, `src/platform/padmap.c`, `Makefile` (target `padprobe`)
- Test: `tests/test_main.c`

**Interfaces:**
- Produces:
  - `typedef struct cb_mac_pad_model cb_mac_pad_model;` (vendor, product, name, HID usage per button and axis)
  - `const cb_mac_pad_model *cb_padmap_mac_model(u32 vendor, u32 product);` NULL if unknown
  - `void cb_padmap_mac(cb_pad_state *s, const cb_mac_pad_model *m, u32 page, u32 usage, s32 value, s32 min, s32 max);`

- [ ] **Step 1: Write the probe.** IOKit HID manager matching joysticks and gamepads. Prints vendor, product and name, then asks for each of the 14 buttons and 4 stick directions in turn and prints the usage page, usage, value and range that changed.
- [ ] **Step 2:** Owner plugs the controller in; run `make padprobe && ./build/padprobe`. Expected: a line per control. If nothing arrives at all, the pad needs a wake-up feature report; try reading report `0xF2`, then sending `0xF4` with `42 0c 00 00`, and record which worked. If macOS asks for permission, record that.
- [ ] **Step 3:** Save the output in the note.
- [ ] **Step 4: Failing test** `test_padmap_mac`: for each recorded control, feeding its usage sets exactly that button or axis; `cb_padmap_mac_model(0, 0) == NULL`.
- [ ] **Step 5:** `make test` fails, add the table, `make test` passes.
- [ ] **Step 6:** Commit `Add the PS3 knockoff controller mapping`.

### Task 5: macOS sound

**Files:**
- Create: `src/platform/mac/audio.c`
- Delete: `src/platform/audio.c`
- Modify: `Makefile` (add `PLATFORM` from `uname`, compile `src/platform/$(PLATFORM)/*.c`, link `-framework AudioToolbox`)

**Interfaces:**
- Consumes: `cb_synth_*`. Keeps `include/platform/audio.h` unchanged.

- [ ] **Step 1: Implement** an Audio Queue with 3 buffers of 512 frames; a mutex guards the synth between the callback and `cb_audio_play`. Failure to start logs a warning and returns false. `shutdown` stops immediately.
- [ ] **Step 2:** `make clean && make && make test`. Expected: no warnings, 0 failed.
- [ ] **Step 3:** `make run`. Expected: log says audio initialised at 44100 Hz; owner confirms sounds.
- [ ] **Step 4:** Commit `Play sound through Audio Queue`.

### Task 6: macOS window and controller, SDL2 removed

Window and controller change together because SDL's event loop drives both.

**Files:**
- Create: `src/platform/mac/window.c`, `src/platform/mac/pad.c`, `src/platform/mac/pad.h`
- Delete: `src/platform/window.c`
- Modify: `Makefile` (remove `sdl2-config`; link `-framework Cocoa -framework IOKit -framework CoreFoundation -lobjc`)

**Interfaces:**
- Consumes: `cb_padmap_mac*`, `cb_padmap_apply`. Keeps `include/platform/window.h` unchanged.
- Produces: `cb_bool cb_pad_open(void); void cb_pad_poll(void); void cb_pad_close(void);` in `pad.h`, the same names Task 9 uses.

- [ ] **Step 1: Window.** `NSApplication`, `NSWindow`, `NSOpenGLContext` 3.2 core profile. Every `objc_msgSend` is cast to its exact signature; rectangles use `objc_msgSend_stret` on x86_64 only. A runtime-made delegate turns close and terminate into `should_close`, never an immediate exit. Key events are not forwarded unless Command is held, so keys do not beep. Size comes from `convertRectToBacking:`; resize calls `[context update]`. VSync uses context parameter 222.
- [ ] **Step 2: Controller.** `IOHIDManager` with hotplug; the latest values live in a `cb_pad_state` applied each poll. Removal calls `cb_input_set_pad_connected(CB_FALSE)` and zeroes the state. An unknown model is logged with vendor and product.
- [ ] **Step 3:** `make clean && make && make test && otool -L build/cblock`. Expected: no warnings, 0 failed, only system libraries.
- [ ] **Step 4: Check on screen:** title screen, retina sharpness, resize, minimise and restore, VSync on and off (about 60 FPS and far above), close button and Cmd+Q both save (file time changes).
- [ ] **Step 5: Owner plays:** every button and stick; unplug while walking (player stops); plug back in.
- [ ] **Step 6:** Commit `Replace SDL2 with Cocoa and IOKit on macOS`.

### Task 7: Linux window and OpenGL loading

**Files:**
- Create: `src/platform/linux/window.c`, `src/platform/linux/glload.c`
- Modify: `third_party/cb_gl.h`, `Makefile` (`-lX11 -lGL -lpthread -lasound`, `-D_DEFAULT_SOURCE`, `glload.c` in the test build)

**Interfaces:**
- Produces: `cb_bool cb_gl_load(void);` false if any function is missing. Keeps `window.h` unchanged.

- [ ] **Step 1: Loader.** One list of the OpenGL functions the game calls, expanded into pointers and loads with `glXGetProcAddressARB`. `cb_gl.h` maps each `glName` to its pointer off macOS.
- [ ] **Step 2: Window.** Xlib plus `glXCreateContextAttribsARB` 3.3 core; `WM_DELETE_WINDOW` sets `should_close`; minimised from map state; VSync by `glXSwapIntervalEXT`, else `glXSwapIntervalMESA`, else the setting stays off.
- [ ] **Step 3:** On the Mac, `make clean && make && make test`. Expected: unchanged.
- [ ] **Step 4:** Commit `Add the Linux window and OpenGL loader`. Linux checks happen after Task 9.

### Task 8: Linux sound

**Files:**
- Create: `src/platform/linux/audio.c`

- [ ] **Step 1: Implement** ALSA device `default`, about 35 ms latency, a thread writing 512 frames at a time, `snd_pcm_recover` on errors. If it cannot recover, the thread ends and the game stays silent. `shutdown` sets a stop flag and joins.
- [ ] **Step 2:** Commit `Add Linux sound through ALSA`.

### Task 9: Linux controller and first Linux run (needs the owner)

**Files:**
- Create: `src/platform/linux/pad.c`, `src/platform/linux/pad.h`

**Interfaces:**
- Consumes: `cb_padmap_xpad`, `cb_padmap_is_gamepad`, `cb_padmap_apply`. Produces the same three `cb_pad_*` functions as Task 6.

- [ ] **Step 1: Implement:** scan `/dev/input/event*`, take the first gamepad, read without blocking, read axis ranges with `EVIOCGABS`, rescan once a second while none is open, close and zero the state on `ENODEV`. Log once if access is denied.
- [ ] **Step 2:** Commit `Add the Linux controller`, then ask the owner before pushing the branch.
- [ ] **Step 3: Owner, on Zorin:**

```bash
sudo apt install git build-essential libx11-dev libgl-dev libasound2-dev
git clone -b own-platform https://github.com/troithecoi-a11y/CBLOCK.git
cd CBLOCK && make test && make run
```

Expected: no warnings, 0 failed, the game opens. A warning or error is fixed here and pushed again.
- [ ] **Step 4: Owner plays:** every button (Square is the left face button), sticks, triggers, sound, resize, minimise, close and save, unplug and replug.

### Task 10: README

**Files:**
- Modify: `README.md`

- [ ] **Step 1:** Replace the requirements and setup with both systems (the `apt` line above; Command Line Tools only on macOS). Name the two tested controllers and say others may not work yet. Update the project layout and remove the SDL2 and zlib mentions.
- [ ] **Step 2:** `grep -rniE 'sdl|zlib|homebrew' README.md src include Makefile`. Expected: no matches.
- [ ] **Step 3:** Commit `Update the README for macOS and Linux`.
