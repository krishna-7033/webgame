# Space Invaders — Detailed Game Report

## Overview

This project is a compact Space Invaders–style arcade shooter written in C++ using SDL2, compiled to WebAssembly for browser play via Emscripten. It reproduces the classic fixed-screen space shooter loop: the player defends against descending alien formations by moving horizontally and firing upward. The build includes a small JavaScript/HTML wrapper, a polished retro UI, and synthesized Web Audio effects for the browser.

## Key Features

- Classic formation-based alien waves with per-row types and progressive speed increase.
- Player movement and shooting with a limited number of lives and respawn logic.
- Simple but effective collision detection for bullets, aliens, and the player.
- On-screen score, level progression, victory and game-over states.
- Visual explosion effects and a starfield background for depth.
- Synthesized sound effects via the Web Audio API (no external audio files required).
- Browser-focused UX: loading overlay, mute toggle, keyboard controls, and canvas-based rendering.

## Gameplay Mechanics

- Player: A single ship at the bottom of the screen that can move left/right and fire bullets. The player has up to three lives (configurable via a constant) and a short respawn delay after being hit.
- Bullets: Player bullets travel upward; alien bullets travel downward. Both are simple rectangles with discrete speed values.
- Aliens: A fixed grid (rows × columns) of alien entities, each with position, alive flag, and a row-based type that can be used to vary appearance and scoring. Aliens move horizontally in formation and drop down by a set amount when reaching screen edges. Movement speed ramps up as fewer aliens remain.
- Collisions: Rectangular overlap tests determine hits. When an alien is destroyed, a short explosion effect spawns and the score is incremented. When the player is hit, a distinct sound and explosion effect play and lives decrement.
- Progression: Clearing the alien formation advances the level. Levels can increase alien speed or change spawn parameters to raise difficulty.

## Controls

- Move left/right: Left Arrow / Right Arrow or `A` / `D`
- Shoot: Spacebar
- Sound toggle: On-screen mute button (also responds to user input to resume the AudioContext when required by browser autoplay policy)

## Scoring and Lives

- Score increments when aliens are destroyed; the implementation supports per-row scoring via a `type` value on each alien.
- Player starts with a fixed number of lives; losing all lives produces a game-over sequence. Winning the final level triggers a victory sequence with distinct audio cues.

## Visuals & Audio

- Rendering: Uses SDL2 rendering APIs to draw primitives (rectangles, pixel digits) directly to a `canvas` when compiled to WebAssembly, achieving a pixelated, retro visual style.
- UI: The HTML/CSS wrapper presents an arcade cabinet frame, CRT scanlines overlay, loading spinner, and control hints to enhance presentation.
- Audio: Sound effects are synthesized at runtime via small Web Audio snippets (shooting, explosions, player hit, level up, victory, game over). No external sound assets are required.

## Technical Implementation Notes

- Core game logic lives in `game.cpp` (entity definitions, game loop, input handling, collision detection, rendering, and audio glue via Emscripten EM_JS helpers).
- The browser wrapper is provided by `index.html` and `style.css` for UI and the `game.js` glue produced by Emscripten at build time.
- The project includes an Emscripten SDK tree (`emsdk/`) and helper scripts (`build.sh`, `run.sh`) to compile and run the game for web or native targets.
- Digit rendering is implemented with a small 3×5 bitmap font to avoid a font dependency, and explosions are simulated using frame timers and simple particle-like rectangles.

## Files of Interest

- `game.cpp` — main game source with logic, rendering, and EM_JS audio functions.
- `index.html` — web wrapper and canvas bootstrap with loading overlay and mute button.
- `style.css` — arcade cabinet styling, scanline overlay, and responsive layout.
- `game.js` — Emscripten-generated glue (not hand-edited; created by the build process).
- `build.sh` / `run.sh` — convenience scripts for compiling and launching the game.

## How to Build & Run (high level)

1. Install Emscripten or use the included `emsdk` to set up the environment.
2. Run the build script (example): `./build.sh` — this should invoke `emcc` to compile the C++ to WebAssembly and produce `game.js` and a `.wasm` file.
3. Serve the folder over HTTP (e.g., `python -m http.server`) and open `index.html` in a compatible browser.

Note: Browsers restrict AudioContext start without user interaction. The UI includes small handlers to resume audio on first click/keydown.

## Tuning, Balance & Extension Ideas

- Difficulty: adjust `ALIEN_ROWS`, `ALIEN_COLS`, `alienSpeed`, or bullet speeds to tune pacing.
- Power-ups: add collectible drops that give extra fire rate, shields, or multi-shot.
- Enemy variety: implement per-row behavior differences or introduce special enemies with different movement/shooting patterns.
- Persistence: add local high-score storage via `localStorage` for the WASM build.
- Accessibility: add remappable keys and touch controls for mobile.

## Known Constraints & Assumptions

- The implementation uses straightforward rectangle collision tests; it favors simplicity and clarity over physics accuracy.
- Audio is synthesized in JS; porting to a native build requires replacing EM_JS blocks or providing native audio playback stubs.

## Credits

This project is implemented with SDL2, C++, and Emscripten. The UI uses CSS for a retro arcade look. Sound synthesis is implemented using the Web Audio API.

---

If you want, I can convert this into a printable PDF, expand any section further (e.g., full code walkthrough of `game.cpp`), or prepare a one-page summary suitable for submission.
