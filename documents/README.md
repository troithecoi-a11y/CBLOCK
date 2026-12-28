# CBLOCK

A Minecraft Classic clone written in strict ANSI C (C89).

## Project Structure

```text
CBLOCK/
├── src/                # C89 source files (.c)
│   ├── main.c          # Entry point
│   ├── core/           # Math, timing, logging, memory, containers
│   ├── platform/       # Windowing, input, OS/graphics context abstraction
│   ├── gfx/            # Renderer, shaders, texture atlas, chunk meshing, HUD
│   ├── world/          # Blocks, chunks, terrain generation, raycasting, lighting
│   ├── ui/             # Menu, screen flow and block picker logic (no drawing)
│   └── player/         # Player state, movement, physics/collision, block interaction
├── include/            # Public headers (.h), mirroring src/
│   ├── core/
│   ├── platform/
│   ├── gfx/
│   ├── world/
│   ├── ui/
│   └── player/
├── assets/             # Game assets
│   ├── textures/       # Block atlas, UI sprites
│   ├── shaders/        # GLSL shaders
│   └── fonts/          # Bitmap fonts
├── third_party/        # Vendored C libraries (e.g., loader, image decoding)
├── tests/              # C89 unit tests
├── documents/          # README, roadmap, and design notes
│   ├── notes/          # Working notes
│   ├── specs/          # Design documents
│   └── plans/          # Build plans
└── Makefile            # Strict C89 build (-std=c89 -pedantic -Wall -Wextra)
```

## Build & Run

```sh
make        # Build build/cblock
make run    # Build and run
make debug  # Debug build (-g -O0 -DCB_DEBUG)
make clean  # Remove build artifacts
```
