# Remove the PS1 limits

Intent: CBLOCK looks and runs cleanly; the retro look is a style the player chooses.

## Approaches
1. Keep the effects as an optional "Retro Shaders" setting, remove everything else. Picked.
2. Remove all retro rendering. Simpler, but loses the texture warping the user wants to keep.

## Design
- Removed: CRT pass, 14 FPS cap, short fog, draw-order popping and polygon budget,
  one-rebuild-per-frame budget, 4:3 bars, bit-crushed sound, PS1 wording and memory stats.
- Retro Shaders: OFF (default), LIGHT, MEDIUM, HEAVY. SQUARE cycles. The three levels keep
  texture warping, vertex wobble, low resolution and dithering.
- Widescreen: the world fills the window. Menus and in-game HUD keep their shape, centered;
  menu backgrounds fill the window; version and debug text sit in the window corner.
- Kept: controller only, PlayStation button icons, menu layout, textures, map size, save format.
