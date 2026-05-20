# Space Invaders Web Game

University project: a browser-playable Space Invaders style game built with C++, SDL2, and Emscripten.

## Project Members

- Krishna Nandan Jha
- Kritika Grover
- Lakshaya Awasthi

## Overview

This project combines a C++ game core with a small HTML/CSS/JavaScript wrapper so the game can run in the browser through WebAssembly.

## Main Files

- game.cpp - core game logic, rendering, collisions, and input handling
- index.html - browser entry point and game container
- style.css - visual styling for the web UI
- game.js - Emscripten-generated glue code
- build.sh - build script
- run.sh - run script

## Build and Run

1. Build the game using ./build.sh.
2. Serve the folder with a local web server.
3. Open index.html in a browser.

## Notes

- The project report is available in game_report.md.
- The Emscripten SDK is included in emsdk/ for local builds.
- Git: From https://github.com/emscripten-core/emsdk
