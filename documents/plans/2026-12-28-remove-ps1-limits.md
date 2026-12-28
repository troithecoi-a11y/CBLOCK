# Remove the PS1 limits: plan

Spec: documents/specs/2026-12-28-remove-ps1-limits-design.md

1. src/gfx/view.c (pure, tested): retro levels and their settings, UI margins, far-to-near order.
2. Renderer: drop CRT and ordering table; blit the low-res buffer with nearest filtering.
3. Main loop: vsync pacing, fog 48-200, rebuild all dirty chunks.
4. HUD: canvas centered in the window, full-window backgrounds.
5. Audio: 44.1 kHz, sine tones, no crush. PS1 wording removed. Docs updated.
