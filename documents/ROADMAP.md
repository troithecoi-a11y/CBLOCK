# CBLOCK — 5-Layer Chunk Roadmap

A hierarchical roadmap for building **CBLOCK** (a Minecraft Classic clone in strict C89).
Each milestone is broken down across **5 layers of chunks**, addressed by dot-separated IDs:

| Layer | Name | ID Format | Scope |
| :--- | :--- | :--- | :--- |
| **Layer 1** | **Mega-Chunk** | `1` | Core game pillar (maps to top-level subsystems) |
| **Layer 2** | **Macro-Chunk** | `1.1` | Major subsystem within a pillar |
| **Layer 3** | **Meso-Chunk** | `1.1.1` | Concrete module or pipeline stage |
| **Layer 4** | **Micro-Chunk** | `1.1.1.1` | Specific feature or technical milestone |
| **Layer 5** | **Nano-Chunk** | `1.1.1.1.1` | Atomic C89 implementation step (`- [ ]`) |

---

## 1. Core & Platform (`core/`, `platform/`)

### 1.1 Core Foundations (`core/`)
- **1.1.1 C89 Math Library (`math.h/.c`)**
  - **1.1.1.1 Vectors & Matrices**
    - [x] **1.1.1.1.1** Define `vec2`, `vec3`, `vec4`, and `mat4` structs in strict C89.
    - [x] **1.1.1.1.2** Implement vector ops (`add`, `sub`, `scale`, `dot`, `cross`, `normalize`).
    - [x] **1.1.1.1.3** Implement `mat4` identity, multiply, translate, rotate, perspective, and `look_at`.
  - **1.1.1.2 Noise & Randomness**
    - [x] **1.1.1.2.1** Implement a deterministic C89 PRNG (`cb_rand_seed`, `cb_rand_u32`, `cb_rand_f32`).
    - [x] **1.1.1.2.2** Implement 2D/3D Perlin or Value noise with octave/fBm helpers for terrain.
- **1.1.2 Timing, Logging & Memory**
  - **1.1.2.1 Fixed-Timestep Loop**
    - [x] **1.1.2.1.1** Add high-resolution timer wrapper returning elapsed seconds (`f64`).
    - [x] **1.1.2.1.2** Build a 60 Hz fixed-tick accumulator for physics with interpolated rendering.
  - **1.1.2.2 Diagnostics**
    - [x] **1.1.2.2.1** Implement `cb_log_info`, `cb_log_warn`, and `cb_log_error` macros/functions.
    - [x] **1.1.2.2.2** Add debug assert macro (`CB_ASSERT`) compiled out when `NDEBUG` is set.

### 1.2 Windowing & Input (`platform/`)
- **1.2.1 Window & Context Lifecycle**
  - **1.2.1.1 Platform Abstraction**
    - [x] **1.2.1.1.1** Define `cb_window` opaque handle and lifecycle API (`init`, `poll`, `swap`, `shutdown`).
    - [x] **1.2.1.1.2** Integrate chosen backend (SDL2 or GLFW) and OpenGL loader in `third_party/`.
    - [x] **1.2.1.1.3** Handle window resize events and update viewport dimensions.
- **1.2.2 Input Handling**
  - **1.2.2.1 Controller State**
    - [x] **1.2.2.1.1** Maintain current and previous frame controller button arrays (`pad_down`, `pad_pressed`).
    - [x] **1.2.2.1.2** Read both analog sticks with a dead zone (left to move, right to look).
    - [x] **1.2.2.1.3** Map `L1`/`R1` shoulder buttons to hotbar block selection.

---

## 2. Rendering Engine (`gfx/`)

### 2.1 Graphics Pipeline & Assets
- **2.1.1 Shader & Buffer Management**
  - **2.1.1.1 Shader Program Loader**
    - [x] **2.1.1.1.1** Write C89 file-to-string reader for loading GLSL files from `assets/shaders/`.
    - [x] **2.1.1.1.2** Compile vertex/fragment shaders, link program, and log GL compile/link errors.
    - [x] **2.1.1.1.3** Add uniform setter helpers (`mat4`, `vec3`, `f32`, `s32`).
  - **2.1.1.2 Vertex Buffer Abstraction**
    - [x] **2.1.1.2.1** Define compact voxel vertex struct (position, UV, face shade/light).
    - [x] **2.1.1.2.2** Wrap VAO/VBO creation, upload, draw, and destruction in `gfx/mesh.c`.
- **2.1.2 Texture Atlas**
  - **2.1.2.1 Atlas Loading & Sampling**
    - [x] **2.1.2.1.1** Load a Classic-style 16×16-per-tile block atlas PNG from `assets/textures/`.
    - [x] **2.1.2.1.2** Configure nearest-neighbor filtering (`GL_NEAREST`) for crisp pixel art.
    - [x] **2.1.2.1.3** Write tile-index-to-UV helper (`atlas_get_uv(tile_id, &u0, &v0, &u1, &v1)`).

### 2.2 Chunk Meshing & Culling
- **2.2.1 Visible Face Mesher**
  - **2.2.1.1 Neighbor Face Culling**
    - [x] **2.2.1.1.1** Iterate over all blocks in a chunk (`x, y, z`) and skip `BLOCK_AIR`.
    - [x] **2.2.1.1.2** Check 6 cardinal neighbors (`±X, ±Y, ±Z`); emit a quad only if neighbor is air/transparent.
    - [x] **2.2.1.1.3** Query adjacent chunks when checking faces on chunk boundaries (`0` or `CHUNK_SIZE - 1`).
  - **2.2.1.2 Transparent & Water Pass**
    - [x] **2.2.1.2.1** Separate opaque geometry from translucent geometry (water, glass, leaves).
    - [x] **2.2.1.2.2** Render opaque pass first with depth write on, then translucent pass with alpha blending.
- **2.2.2 Camera & Visibility**
  - **2.2.2.1 First-Person Camera**
    - [x] **2.2.2.1.1** Compute camera forward/right/up vectors from `yaw` and `pitch` (clamped `±89°`).
    - [x] **2.2.2.1.2** Build view and projection matrices each frame and upload to shader.
  - **2.2.2.2 Frustum Culling & Fog**
    - [x] **2.2.2.2.1** Extract 6 frustum planes from the combined view-projection matrix.
    - [x] **2.2.2.2.2** Test each chunk's AABB against the frustum and skip off-screen chunks.
    - [x] **2.2.2.2.3** Add Classic-style distance fog in the fragment shader blending into sky color.

### 2.3 HUD & Selection Visuals
- **2.3.1 In-World Overlays**
  - **2.3.1.1 Block Selection Outline**
    - [x] **2.3.1.1.1** Render a slightly expanded wireframe cube around the currently targeted block.
- **2.3.2 2D Orthographic HUD**
  - **2.3.2.1 Crosshair & Hotbar**
    - [x] **2.3.2.1.1** Set up an orthographic projection pass with depth testing disabled.
    - [x] **2.3.2.1.2** Draw the centered crosshair.
    - [x] **2.3.2.1.3** Draw the 5-slot hotbar at the bottom center with the active slot highlighted.

---

## 3. World & Chunk Management (`world/`)

### 3.1 Block Registry & Chunk Storage
- **3.1.1 Block Definitions (`block.h/.c`)**
  - **3.1.1.1 Classic Block Palette**
    - [x] **3.1.1.1.1** Define `block_id` (`u8`) enum for Classic blocks (Air, Stone, Grass, Dirt, Cobblestone, Planks, Bedrock, Sand, Gravel, Wood, Leaves, Water, Glass, Brick, etc.).
    - [x] **3.1.1.1.2** Create a static `block_info` lookup table with per-face texture tile IDs (top, side, bottom) and flags (`SOLID`, `TRANSPARENT`, `LIQUID`).
- **3.1.2 Chunk Data Layout (`chunk.h/.c`)**
  - **3.1.2.1 Flat Voxel Array**
    - [x] **3.1.2.1.1** Define chunk dimensions (`16 × 64 × 16` or `16 × 128 × 16`) and flat `u8 blocks[...]` array.
    - [x] **3.1.2.1.2** Write helper indexers `chunk_get(c, x, y, z)` and `chunk_set(c, x, y, z, id)`.
    - [x] **3.1.2.1.3** Track a `dirty` flag per chunk so meshes rebuild only when blocks change.

### 3.2 World Container & Streaming
- **3.2.1 Chunk Management (`world.h/.c`)**
  - **3.2.1.1 Bounded Classic World Grid**
    - [x] **3.2.1.1.1** Allocate a fixed Classic-sized world (e.g., `256 × 64 × 256`, i.e., `16 × 16` chunks).
    - [x] **3.2.1.1.2** Implement world-space coordinate helpers (`world_get_block`, `world_set_block`) mapping `(wx, wy, wz)` to chunk + local coords.
    - [x] **3.2.1.1.3** Automatically mark neighboring chunks `dirty` when a block on a chunk border changes.
  - **3.2.1.2 Mesh Rebuild Scheduler**
    - [x] **3.2.1.2.1** Cap chunk mesh rebuilds per frame (e.g., 2–4 chunks/frame) to prevent frame hitches.

### 3.3 Terrain Generation & Lighting
- **3.3.1 Classic Terrain Generator (`worldgen.h/.c`)**
  - **3.3.1.1 Heightmap & Layers**
    - [x] **3.3.1.1.1** Generate a 2D fBm heightmap to determine surface elevation per `(x, z)`.
    - [x] **3.3.1.1.2** Fill bedrock at `y = 0`, stone below surface, dirt layers, and grass on top.
    - [x] **3.3.1.1.3** Flood depressions below sea level with `BLOCK_WATER` and place `BLOCK_SAND` along beaches.
  - **3.3.1.2 Surface Features**
    - [x] **3.3.1.2.1** Scatter simple Classic oak trees (wood trunk + leaf canopy) on flat grass tiles.
    - [x] **3.3.1.2.2** Carve basic 3D noise caves beneath the surface.
- **3.3.2 Classic Sunlight Column Lighting**
  - **3.3.2.1 Top-Down Sky Shadowing**
    - [x] **3.3.2.1.1** Maintain a heightmap of the highest opaque block per `(x, z)` column.
    - [x] **3.3.2.1.2** Shade faces below the sky height darker (Classic's sunlit vs. shaded look) plus subtle directional face shading (`top > X > Z > bottom`).

---

## 4. Player & Gameplay (`player/`)

### 4.1 Movement & Physics
- **4.1.1 Player Controller (`player.h/.c`)**
  - **4.1.1.1 Classic Movement Feel**
    - [x] **4.1.1.1.1** Implement D-pad and left stick movement relative to camera yaw.
    - [x] **4.1.1.1.2** Apply gravity acceleration, terminal velocity, ground friction, and jump impulse (`CROSS`).
    - [x] **4.1.1.1.3** Add water buoyancy / swimming controls when the player's AABB overlaps `BLOCK_WATER`.
- **4.1.2 Voxel AABB Collision**
  - **4.1.2.1 Axis-Separated Swept Resolution**
    - [x] **4.1.2.1.1** Define player AABB (`0.6` wide × `1.8` tall, eye height `1.62`).
    - [x] **4.1.2.1.2** Resolve collisions independently on `Y`, then `X`, then `Z` against solid world blocks.
    - [x] **4.1.2.1.3** Detect `on_ground` state cleanly so jumping is responsive.

### 4.2 Block Interaction
- **4.2.1 Voxel Raycasting**
  - **4.2.1.1 3D DDA Raymarch**
    - [x] **4.2.1.1.1** Implement Amanatides & Woo 3D DDA stepping from player eye along camera forward vector up to reach distance (`5.0` blocks).
    - [x] **4.2.1.1.2** Return hit block coordinates `(hx, hy, hz)` and hit face normal `(nx, ny, nz)`.
- **4.2.2 Break, Place & Hotbar**
  - **4.2.2.1 Instant Classic Editing**
    - [x] **4.2.2.1.1** `R2` sets targeted block to `BLOCK_AIR` (except bedrock) and marks chunk dirty.
    - [x] **4.2.2.1.2** `L2` places selected block at `(hx + nx, hy + ny, hz + nz)`, preventing placement inside the player's own AABB.
    - [x] **4.2.2.1.3** Map `L1`/`R1` to switch the active hotbar block (5 slots).

---

## 5. Persistence, UI & Classic Polish

### 5.1 Save & Load Worlds
- **5.1.1 Binary Level Format**
  - **5.1.1.1 Serialization**
    - [x] **5.1.1.1.1** Define a compact binary file header (magic bytes `"CBLK"`, version, dimensions, spawn point).
    - [x] **5.1.1.1.2** Write/read raw block array with simple run-length encoding (RLE) in pure C89.
    - [x] **5.1.1.1.3** Bind memory card save/load (`SQUARE` save, `CROSS` load) and auto-save on exit.

### 5.2 Classic Atmosphere & Quality of Life
- **5.2.1 Block Picker & Debug Overlay**
  - **5.2.1.1 Block Palette Menu**
    - [x] **5.2.1.1.1** Add a toggleable (`TRIANGLE`) Classic block-selection grid to swap any block into the hotbar.
  - **5.2.1.2 Debug Info**
    - [x] **5.2.1.2.1** Add a bitmap font renderer (`assets/fonts/`) to display FPS, chunk count, and player `(x, y, z)` coordinates (`SELECT`).
- **5.2.2 Polish & Hardening**
  - **5.2.2.1 C89 Strictness & Testing**
    - [x] **5.2.2.1.1** Add C89 unit tests in `tests/` for math, chunk indexing, DDA raycasting, and RLE save/load.
    - [x] **5.2.2.1.2** Verify zero warnings under `-std=c89 -pedantic -Wall -Wextra` and zero leaks on shutdown.
