# CBLOCK UI overhaul design

## Why
Make the game clear to use with a PS1 controller without explanation, keeping the current look.

## Goals
- The same relative size in any window.
- Every menu shows which buttons work, using PlayStation icons.
- Cross selects and Circle goes back on every menu.
- Nothing on screen that the player does not need in order to know what to do.

## Not doing
- No new visual style: grey beveled panels, yellow cursor, pixel font and PS1 icons stay.
- No keyboard or mouse input.
- No new game features, settings, save format or slot count.
- No change to the debug overlay, the 14 FPS cap or the screen filters.

## Constraints
- C89, SDL2, OpenGL 3.3, building with no warnings.
- Behavior changes are written test first. New logic files are added to TEST_SRCS in the Makefile.

## Approaches
- A: fix each screen in place. Least work, but hints and cursors can drift apart again and much of it is hard to test.
- B (chosen): menus share one pattern, and menu behavior moves out of main.c so it can be tested. More work up front.

## Design

### Canvas
All UI is laid out on an 800x600 canvas stretched over the 4:3 picture. This covers menus, loading screen and in-game display. Text may scale unevenly at some window sizes, which is accepted.

### Look
- Panels become solid (no see-through dither).
- The block background on menus is darkened so it sits behind the panels.

### Shared menu
Title, list of items with one cursor, and a bottom row of button hints.
- D-pad or left stick moves the cursor, wrapping at the ends.
- Cross selects. Circle goes back.
- Hints list only the buttons that do something right now.

Item lists, cursor movement and what each press does live in new files under src/ui, with no drawing code. Drawing stays in the HUD.

### Screens

Title: Play World (Resume Game once a world is loaded), Memory Card, Settings, Quit. Circle resumes if a world is loaded.

Pause: opened by Start in game. Resume, Save, Controls, Memory Card, Settings, Title Screen.
- Circle or Start resumes.
- Save writes to the slot being played and shows "SAVED" or "SAVE FAILED". No confirmation.
- Title Screen keeps the world loaded.
- The simulation is stopped while paused.
- The left stick must return to centre before it moves a menu cursor.
- A button held when a menu closes does nothing in game until released, so resuming with Cross does not jump.

Controls: opened from Pause. Each button with its action: left stick and D-pad move, right stick look, Cross jump and swim, R2 break, L2 place, L1/R1 hotbar, Triangle blocks, Start pause, Square screen filter, Select debug info. Circle goes back.

Memory Card:
- Title "MEMORY CARD". Each slot reads "SLOT 1" with "EMPTY" or "SAVED WORLD". No file size.
- Empty slot: Cross creates a new world.
- Saved slot: Cross loads, Triangle erases it and creates a new world.
- Square saves, shown only when a world is loaded. A failed save does not change which slot is being played.
- The press-again confirmations stay as they are now.
- A damaged save shows a short "SLOT 1 DAMAGED" message and is left untouched.
- Circle cancels a pending confirmation, otherwise returns to where the screen was opened from.

A world that cannot be saved, on creation or on Quit, shows that the save failed. Quit then needs a second press.

Settings: Screen Filter (cycles the current modes), Debug Info (On/Off), Back. The fog row is removed. Circle returns to where the screen was opened from.

Messages: saved, save failed and damaged appear as a short line over the current screen for about two seconds, without blocking input. The loading bar stays for loading and creating worlds.

### Block picker
- Larger cells that fill most of the canvas, still 6 by 4, with the block name.
- The hotbar is shown inside the picker.
- L1/R1 change which hotbar slot is being filled, as they do in game.
- L2/R2 change page.
- Cross puts the block in the slot and closes. Circle or Triangle closes.
- Start closes the picker without opening Pause, as now.

### In-game display
- Crosshair and hotbar, with the selected block's name.
- Slot numbers 1 to 5 are removed.
- L1/R1 icons beside the hotbar stay.
- The button hint bar shows for 8 seconds after a world is loaded or created, then hides. The [PAD] tag is removed.

### Version label
"CBLOCK ALPHA 0.1.0" in the top left of the title screen, pause menu and game, as in Minecraft's alpha and beta builds. The text is set in include/core/version.h.

## Build order
Each stage ends in a working game to check before the next.
1. Canvas scaling, solid panels, darker background.
2. Shared menu, title, pause, controls, memory card, settings, messages.
3. Block picker and in-game display.

## Left to the builder
Exact spacing, colors within the current palette, file and function names.
