CBLOCK - DEVELOPER CHUNK ID INDEX
=================================

1             Core & Platform
1.1           Core Foundations
1.1.1         C89 Math Library (math.h/.c)
1.1.1.1       Vectors & Matrices
1.1.1.1.1     Define vec2, vec3, vec4, and mat4 structs in strict C89
1.1.1.1.2     Implement vector ops (add, sub, scale, dot, cross, normalize)
1.1.1.1.3     Implement mat4 identity, multiply, translate, rotate, perspective, and look_at
1.1.1.2       Noise & Randomness
1.1.1.2.1     Implement deterministic C89 PRNG (cb_rand_seed, cb_rand_u32, cb_rand_f32)
1.1.1.2.2     Implement 2D/3D Perlin or Value noise with octave/fBm helpers for terrain
1.1.2         Timing, Logging & Memory
1.1.2.1       Fixed-Timestep Loop
1.1.2.1.1     Add high-resolution timer wrapper returning elapsed seconds (f64)
1.1.2.1.2     Build 60 Hz fixed-tick accumulator for physics with interpolated rendering
1.1.2.2       Diagnostics
1.1.2.2.1     Implement cb_log_info, cb_log_warn, and cb_log_error macros/functions
1.1.2.2.2     Add debug assert macro (CB_ASSERT) compiled out when NDEBUG is set
1.2           Windowing & Input
1.2.1         Window & Context Lifecycle
1.2.1.1       Platform Abstraction
1.2.1.1.1     Define cb_window opaque handle and lifecycle API (init, poll, swap, shutdown)
1.2.1.1.2     Integrate chosen backend (SDL2 or GLFW) and OpenGL loader in third_party/
1.2.1.1.3     Handle window resize events and update viewport dimensions
1.2.2         Input Handling
1.2.2.1       Controller State
1.2.2.1.1     Maintain current and previous frame controller button arrays (down, pressed)
1.2.2.1.2     Read both analog sticks with a dead zone (left to move, right to look)
1.2.2.1.3     Map L1/R1 shoulder buttons to hotbar block selection

2             Rendering Engine
2.1           Graphics Pipeline & Assets
2.1.1         Shader & Buffer Management
2.1.1.1       Shader Program Loader
2.1.1.1.1     Write C89 file-to-string reader for loading GLSL files from assets/shaders/
2.1.1.1.2     Compile vertex/fragment shaders, link program, and log GL compile/link errors
2.1.1.1.3     Add uniform setter helpers (mat4, vec3, f32, s32)
2.1.1.2       Vertex Buffer Abstraction
2.1.1.2.1     Define compact voxel vertex struct (position, UV, face shade/light)
2.1.1.2.2     Wrap VAO/VBO creation, upload, draw, and destruction in gfx/mesh.c
2.1.2         Texture Atlas
2.1.2.1       Atlas Loading & Sampling
2.1.2.1.1     Load Classic-style 16x16-per-tile block atlas PNG from assets/textures/
2.1.2.1.2     Configure nearest-neighbor filtering (GL_NEAREST) for crisp pixel art
2.1.2.1.3     Write tile-index-to-UV helper (atlas_get_uv)
2.2           Chunk Meshing & Culling
2.2.1         Visible Face Mesher
2.2.1.1       Neighbor Face Culling
2.2.1.1.1     Iterate over all blocks in a chunk (x, y, z) and skip BLOCK_AIR
2.2.1.1.2     Check 6 cardinal neighbors (+/-X, +/-Y, +/-Z); emit quad only if neighbor is air/transparent
2.2.1.1.3     Query adjacent chunks when checking faces on chunk boundaries (0 or CHUNK_SIZE - 1)
2.2.1.2       Transparent & Water Pass
2.2.1.2.1     Separate opaque geometry from translucent geometry (water, glass, leaves)
2.2.1.2.2     Render opaque pass first with depth write on, then translucent pass with alpha blending
2.2.2         Camera & Visibility
2.2.2.1       First-Person Camera
2.2.2.1.1     Compute camera forward/right/up vectors from yaw and pitch (clamped +/-89 deg)
2.2.2.1.2     Build view and projection matrices each frame and upload to shader
2.2.2.2       Frustum Culling & Fog
2.2.2.2.1     Extract 6 frustum planes from the combined view-projection matrix
2.2.2.2.2     Test each chunk AABB against the frustum and skip off-screen chunks
2.2.2.2.3     Add Classic-style distance fog in the fragment shader blending into sky color
2.3           HUD & Selection Visuals
2.3.1         In-World Overlays
2.3.1.1       Block Selection Outline
2.3.1.1.1     Render a slightly expanded wireframe cube around the currently targeted block
2.3.2         2D Orthographic HUD
2.3.2.1       Crosshair & Hotbar
2.3.2.1.1     Set up an orthographic projection pass with depth testing disabled
2.3.2.1.2     Draw the centered crosshair
2.3.2.1.3     Draw the 5-slot hotbar at the bottom with the active slot highlighted

3             World & Chunk Management
3.1           Block Registry & Chunk Storage
3.1.1         Block Definitions (block.h/.c)
3.1.1.1       Classic Block Palette
3.1.1.1.1     Define block_id (u8) enum for Classic blocks
3.1.1.1.2     Create static block_info lookup table with per-face tile IDs and flags
3.1.2         Chunk Data Layout (chunk.h/.c)
3.1.2.1       Flat Voxel Array
3.1.2.1.1     Define chunk dimensions (16x64x16 or 16x128x16) and flat u8 blocks array
3.1.2.1.2     Write helper indexers chunk_get(c, x, y, z) and chunk_set(c, x, y, z, id)
3.1.2.1.3     Track a dirty flag per chunk so meshes rebuild only when blocks change
3.2           World Container & Streaming
3.2.1         Chunk Management (world.h/.c)
3.2.1.1       Bounded Classic World Grid
3.2.1.1.1     Allocate fixed Classic-sized world (256x64x256, i.e. 16x16 chunks)
3.2.1.1.2     Implement world_get_block and world_set_block mapping world coords to chunk + local coords
3.2.1.1.3     Automatically mark neighboring chunks dirty when a block on a chunk border changes
3.2.1.2       Mesh Rebuild Scheduler
3.2.1.2.1     Cap chunk mesh rebuilds per frame (2-4 chunks/frame) to prevent frame hitches
3.3           Terrain Generation & Lighting
3.3.1         Classic Terrain Generator (worldgen.h/.c)
3.3.1.1       Heightmap & Layers
3.3.1.1.1     Generate 2D fBm heightmap to determine surface elevation per (x, z)
3.3.1.1.2     Fill bedrock at y = 0, stone below surface, dirt layers, and grass on top
3.3.1.1.3     Flood depressions below sea level with BLOCK_WATER and place BLOCK_SAND along beaches
3.3.1.2       Surface Features
3.3.1.2.1     Scatter Classic oak trees (wood trunk + leaf canopy) on flat grass tiles
3.3.1.2.2     Carve basic 3D noise caves beneath the surface
3.3.2         Classic Sunlight Column Lighting
3.3.2.1       Top-Down Sky Shadowing
3.3.2.1.1     Maintain a heightmap of the highest opaque block per (x, z) column
3.3.2.1.2     Shade faces below sky height darker plus subtle directional face shading

4             Player & Gameplay
4.1           Movement & Physics
4.1.1         Player Controller (player.h/.c)
4.1.1.1       Classic Movement Feel
4.1.1.1.1     Implement D-pad and left stick movement relative to camera yaw
4.1.1.1.2     Apply gravity acceleration, terminal velocity, ground friction, and jump impulse (CROSS)
4.1.1.1.3     Add water buoyancy / swimming controls when player AABB overlaps BLOCK_WATER
4.1.2         Voxel AABB Collision
4.1.2.1       Axis-Separated Swept Resolution
4.1.2.1.1     Define player AABB (0.6 wide x 1.8 tall, eye height 1.62)
4.1.2.1.2     Resolve collisions independently on Y, then X, then Z against solid world blocks
4.1.2.1.3     Detect on_ground state cleanly so jumping is responsive
4.2           Block Interaction
4.2.1         Voxel Raycasting
4.2.1.1       3D DDA Raymarch
4.2.1.1.1     Implement Amanatides & Woo 3D DDA stepping from player eye up to reach distance (5.0 blocks)
4.2.1.1.2     Return hit block coordinates (hx, hy, hz) and hit face normal (nx, ny, nz)
4.2.2         Break, Place & Hotbar
4.2.2.1       Instant Classic Editing
4.2.2.1.1     R2 sets targeted block to BLOCK_AIR (except bedrock) and marks chunk dirty
4.2.2.1.2     L2 places selected block at (hx+nx, hy+ny, hz+nz), blocking placement inside player AABB
4.2.2.1.3     Map L1/R1 to switch the active hotbar block (5 slots)

5             Persistence, UI & Classic Polish
5.1           Save & Load Worlds
5.1.1         Binary Level Format
5.1.1.1       Serialization
5.1.1.1.1     Define compact binary file header (magic "CBLK", version, dimensions, spawn point)
5.1.1.1.2     Write/read raw block array with simple run-length encoding (RLE) in pure C89
5.1.1.1.3     Bind memory card save/load (SQUARE save, CROSS load) and auto-save on exit
5.2           Classic Atmosphere & Quality of Life
5.2.1         Block Picker & Debug Overlay
5.2.1.1       Block Palette Menu
5.2.1.1.1     Add toggleable (TRIANGLE) Classic block-selection grid to swap any block into the hotbar
5.2.1.2       Debug Info
5.2.1.2.1     Add bitmap font renderer (assets/fonts/) to display FPS, chunk count, and player coords (SELECT)
5.2.2         Polish & Hardening
5.2.2.1       C89 Strictness & Testing
5.2.2.1.1     Add C89 unit tests in tests/ for math, chunk indexing, DDA raycasting, and RLE save/load
5.2.2.1.2     Verify zero warnings under -std=c89 -pedantic -Wall -Wextra and zero leaks on shutdown
