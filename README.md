# CBLOCK

A Minecraft Classic style block-building game written from scratch in strict C89, with SDL2 and OpenGL 3.3. It is played with a game controller, laid out like a PlayStation 1 pad.

Current version: **CBLOCK ALPHA 0.1.0**

> **You need a game controller.** There are no keyboard or mouse controls.

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Getting started](#getting-started)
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

- **macOS.** This is the only platform the game has been built and run on.
- A C compiler and `make` (Xcode Command Line Tools)
- SDL2
- zlib (included with macOS)
- A controller that SDL2 recognises as a game controller

Linux and Windows are not supported yet. The Makefile has a Linux link line, but [`third_party/cb_gl.h`](third_party/cb_gl.h) does not load OpenGL 3.3 functions outside macOS.

## Getting started

Install the tools and SDL2 (using [Homebrew](https://brew.sh)):

```sh
xcode-select --install
brew install sdl2
```

Clone, build and run:

```sh
git clone https://github.com/troithecoi-a11y/CBLOCK.git
cd CBLOCK
make run
```

Run the game from the project folder. It loads `assets/` and writes save files using paths relative to where you start it.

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

Your hotbar holds five blocks. It starts with stone, cobblestone, planks, brick and glass.

The pause menu has **Resume**, **Save**, **Controls**, **Memory Card**, **Settings** and **Title Screen**.

## Saving and memory card slots

The **Memory Card** screen manages three save slots.

| Input | Empty slot | Used slot |
| --- | --- | --- |
| Cross | New world | Load |
| Triangle | | New world, replacing the saved one |
| Square | Save the current world | Save the current world |

Square is available once a world is open. If an action would erase a world or lose unsaved changes, the game asks you to press the button a second time. Circle cancels.

The world you are playing is also saved when you quit from the title screen or close the window.

| Slot | File |
| --- | --- |
| 1 | `world.cblk` |
| 2 | `world_slot2.cblk` |
| 3 | `world_slot3.cblk` |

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
| `make debug` | Build with `-g -O0 -DCB_DEBUG` |
| `make release` | Build with `-O2 -DNDEBUG` |
| `make clean` | Remove the `build` folder |

The Makefile does not track header files, and does not notice changed compiler flags. Run `make clean` after editing a header, or before switching between normal, debug and release builds.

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
├── third_party/      OpenGL header wrapper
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
- **Save format:** a `CBLK` header (version, seed, world size, position) followed by the blocks, run-length encoded.
- **Textures:** PNG files are read by the game's own loader, using zlib for decompression.

More detail is in [`documents/`](documents/), starting with the [roadmap](documents/ROADMAP.md).

## Known limitations

- The hotbar goes back to its starting blocks each time a world is loaded.
- The game does not pause if the controller disconnects.
- Water cannot be broken directly. Placing a solid block into it replaces it.
