# CBLOCK

A Minecraft Classic style block-building game written from scratch in strict C89, with OpenGL 3.3 and nothing beyond what the operating system provides. It is played with a game controller, laid out like a PlayStation 1 pad.

Current version: **CBLOCK ALPHA 0.1.0**

> **You need a game controller.** There are no keyboard or mouse controls.

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Installing](#installing)
- [Building from source](#building-from-source)
- [Controls](#controls)
- [Playing the game](#playing-the-game)
- [Saving and memory card slots](#saving-and-memory-card-slots)
- [Retro shaders](#retro-shaders)
- [VSync and frame rate](#vsync-and-frame-rate)
- [Development](#development)
- [Project layout](#project-layout)
- [How it works](#how-it-works)
- [Known limitations](#known-limitations)

## Features

- A 128 × 64 × 128 block world, randomly generated each time you make a new one
- Hills, seas, sandy beaches, caves and oak trees
- 48 placeable blocks, including brick, sand and glass in 12 colours
- Walking, jumping and swimming
- Instant block breaking and placing
- Three save slots
- Optional retro shaders: low resolution, vertex wobble, texture warping and dithering
- Sound effects generated in code, with no audio files

## Requirements

No third-party libraries. The game uses only the C library and what the system ships with.

| | macOS | Linux |
| --- | --- | --- |
| Status | Built and run on an Apple silicon Mac, tested after the `own-platform` branch was merged into `main` | Built and run on Zorin OS 18 with an AMD GPU |
| Window and drawing | Cocoa, OpenGL | X11, OpenGL (GLX) |
| Sound | Audio Queue | ALSA |
| Controller | IOKit HID | evdev |

On Linux, Wayland desktops run the game through XWayland. Windows is not supported.

### Controllers

| System | Controller |
| --- | --- |
| macOS | PlayStation 3 pads that report as Sony's (vendor `054c`, product `0268`), including knockoffs |
| Linux | Xbox-style pads using the `xpad` driver, such as the Hyperkin Duchess (tested) |

Other controllers are not recognised yet, or may have buttons swapped. On macOS, `make padprobe && ./build/padprobe` records how a controller reports its buttons, ready to add to [`src/platform/padmap.c`](src/platform/padmap.c).

## Installing

Download the package for your computer from [Releases](https://github.com/troithecoi-a11y/CBLOCK/releases).

> **At this time, this release has only been tested on a Mac.** The Linux package has not been played yet.

**Mac with Apple silicon:** open the `.dmg` and drag CBLOCK onto Applications. The first time you open it, macOS says it cannot check the app, because it is not signed with a paid Apple developer account. Choose **Done**, then go to **System Settings → Privacy & Security** and choose **Open Anyway**.

**Debian 12 or later, Ubuntu 22.04 or later, Zorin OS and similar (64-bit Intel or AMD):** install the `.deb`, then open CBLOCK from your applications menu:

```sh
sudo apt install ./cblock_0.1.0_amd64.deb
```

## Building from source

On macOS, install the Command Line Tools:

```sh
xcode-select --install
```

On Ubuntu, Zorin OS and similar, install the build tools and system development packages:

```sh
sudo apt install git build-essential libx11-dev libgl-dev libasound2-dev
```

Then clone, build and run:

```sh
git clone https://github.com/troithecoi-a11y/CBLOCK.git
cd CBLOCK
make run
```

Run a copy built from source from the project folder. It loads `assets/` and writes save files using paths relative to where you start it.

The repository includes a saved world, `world.cblk`, so slot 1 already has a world in it. To start a fresh one there, open **Memory Card** and press Triangle on slot 1.

## Controls

Buttons are named as on a PlayStation pad. On other controllers, use the button in the same position.

### In the game

| Input | Action |
| --- | --- |
| Left stick or D-pad | Move |
| Right stick | Look |
| Cross | Jump, or swim up |
| R2 | Break the block you are aiming at |
| L2 | Place the selected block |
| L1 / R1 | Change hotbar slot |
| Triangle | Open the block picker |
| Square | Change retro shader level |
| Start | Pause |
| Select | Show or hide debug info |

The same list is in the game under **Pause → Controls**.

### In menus

| Input | Action |
| --- | --- |
| Left stick or D-pad | Move the cursor |
| Cross | Choose |
| Circle | Go back |

### In the block picker

| Input | Action |
| --- | --- |
| Left stick or D-pad | Move the cursor |
| L2 / R2 | Change page |
| L1 / R1 | Choose which hotbar slot to fill |
| Cross | Put the block in that slot |
| Circle, Triangle or Start | Close |

## Playing the game

Choose **Play World** on the title screen. This opens slot 1, creating a world there if the slot is empty.

Aim the crosshair at a block within 5 blocks of you. An outline shows which one you will affect. R2 breaks it and L2 places your selected block against the face you are looking at. You cannot place a solid block where you are standing, and bedrock cannot be broken.

Your hotbar holds five blocks. A new world starts with stone, cobblestone, planks, brick and glass, and each world remembers its own.

The pause menu has **Resume**, **Save**, **Controls**, **Memory Card**, **Settings** and **Title Screen**. The game also pauses by itself if the controller disconnects.

## Saving and memory card slots

The **Memory Card** screen manages three save slots.

| Input | Empty slot | Used slot |
| --- | --- | --- |
| Cross | New world | Load |
| Triangle | | New world, replacing the saved one |
| Square | Save the current world | Save the current world |

Square is available once a world is open. If an action would erase a world or lose unsaved changes, the game asks you to press the button a second time. Circle cancels.

The world you are playing is also saved when you quit from the title screen, close the window, or close the terminal it was started from.

| Slot | File |
| --- | --- |
| 1 | `world.cblk` |
| 2 | `world_slot2.cblk` |
| 3 | `world_slot3.cblk` |

| How you run it | Where the files are |
| --- | --- |
| Built from source | The project folder |
| Mac app | `~/Library/Application Support/CBLOCK` |
| Linux package | `~/.local/share/cblock` |

To bring a world from one to another, copy its file across while the game is closed. Removing the app or package leaves your worlds in place.

A save is written to a temporary file first and then renamed, so a failed save leaves the old one in place. A file that cannot be read is reported as damaged and is not overwritten by loading it.

## Retro shaders

Off by default. Press Square while playing, or use **Settings**, to cycle through the levels. The choice is not remembered between launches.

| Level | What changes |
| --- | --- |
| Off | Full resolution |
| Light | 270-line picture, slight vertex wobble, texture warping and dithering |
| Medium | 240-line picture with stronger effects |
| Heavy | 192-line picture with the strongest effects |

## VSync and frame rate

The frame rate is uncapped by default. Turn **VSync** on under **Settings** to match your screen's refresh rate, which stops tearing and uses less power. The choice is not remembered between launches. The game runs at the same speed either way.

## Development

| Command | What it does |
| --- | --- |
| `make` | Build `build/cblock` |
| `make run` | Build and run |
| `make test` | Build and run the unit tests |
| `make check` | Run all the checks below, plus the unit tests |
| `make sanitize` | Run the tests while watching for bad memory access and undefined behaviour |
| `make memcheck` | Run the tests and fail on leaked memory |
| `make exitcheck` | Check that starting in the wrong folder gives exit code 20 |
| `make debug` | Build with `-g -O0 -DCB_DEBUG` |
| `make release` | Build with `-O2 -DNDEBUG` |
| `make deb` | Build the Linux package in `dist/` (needs `dpkg-dev` and `imagemagick`) |
| `make dmg` | Build the Mac disk image in `dist/`, on an Apple silicon Mac |
| `make clean` | Remove the `build` and `dist` folders |

The Makefile does not track header files, and does not notice changed compiler flags. Run `make clean` after editing a header, or before switching between normal, debug and release builds.

### Releasing

Set the version in [`include/core/version.h`](include/core/version.h) and update [`packaging/RELEASE_NOTES.md`](packaging/RELEASE_NOTES.md). Once that is on `main`, push a tag with the same number, such as `v0.1.0`, or publish a release with that new tag on GitHub's website. GitHub builds both packages, tries them, and adds them to the release. Every pull request builds them too, under **Checks → Packages**.

### Exit codes

When the game stops because of a problem, the last line in the terminal gives the code and what to try. `make run` also shows it, as `Error 20` and so on.

| Code | Meaning |
| --- | --- |
| 0 | Finished normally |
| 10 | No window could be opened |
| 11 | OpenGL 3.3 is not available |
| 20 | Game files are missing, usually because a copy built from source was started outside the CBLOCK folder |
| 21 | A shader or picture would not load |
| 30 | Out of memory |
| 40 | The world could not be saved on the way out |

A crash shows as 128 plus the signal number, such as 139 for a memory fault. Run `make sanitize` to look for the cause. A missing sound device is not an error: the game runs silently.

### Code rules

- Strict C89: everything is compiled with `-std=c89 -pedantic -Wall -Wextra`
- Controller input only
- Logic that can be tested without a window (menus, saving, world generation, view settings) lives apart from drawing code and is covered in [`tests/test_main.c`](tests/test_main.c)
- A new source file that the tests use must be added to `TEST_SRCS` in the Makefile

## Project layout

```text
CBLOCK/
├── src/
│   ├── main.c        Game loop and screens
│   ├── core/         Math, fixed point, timing, logging
│   ├── platform/     Window, controller input, audio
│   ├── gfx/          Renderer, shaders, textures, chunk meshing, HUD
│   ├── world/        Blocks, chunks, terrain, raycasting, save slots
│   ├── player/       Movement, collision, breaking and placing
│   └── ui/           Menu, picker and memory card logic (no drawing)
├── include/          Headers, mirroring src/
├── assets/
│   ├── fonts/        Bitmap font
│   ├── shaders/      GLSL shaders
│   └── textures/     Block atlas, button icons, individual tiles
├── tests/            Unit tests
├── third_party/      OpenGL header wrapper (the project's own)
├── tools/            Controller probe
├── packaging/        Mac app and Linux package
├── documents/        Roadmap, developer index, notes, designs and plans
└── Makefile
```

The game draws blocks from `assets/textures/atlas.png`. Editing a file in `assets/textures/tiles/` has no effect until the atlas is updated to match.

## How it works

- **World:** 8 × 8 chunks of 16 × 64 × 16 blocks, all held in memory.
- **Terrain:** a layered noise heightmap with sea level at 28, 3D noise caves under dry land, and scattered oak trees. You spawn on the dry ground nearest the middle of the map.
- **Meshing:** only visible faces are built, and a chunk is rebuilt when its blocks change. Water and glass are drawn after solid blocks, far to near.
- **Lighting:** faces below the sky in each column are shaded, with a different brightness per face direction. Distant terrain fades into fog.
- **Physics:** Q16.16 fixed-point movement and box collision on a 60 Hz fixed step, with rendering interpolated between steps.
- **Save format:** a `CBLK` header (version, seed, world size, position) followed by the blocks, run-length encoded, then the hotbar.
- **Textures:** PNG files are read and decompressed by the game's own code.

More detail is in [`documents/`](documents/), starting with the [roadmap](documents/ROADMAP.md).

## Known limitations

- Water cannot be broken directly. Placing a solid block into it replaces it.
- On Linux under Wayland, the screen may dim or lock during play, because controller input does not count as activity.
