#!/bin/bash
# ──────────────────────────────────────────────────────────────────────────────
# Build script: compiles game.cpp → game.js + game.wasm using Emscripten
# ──────────────────────────────────────────────────────────────────────────────
# Prerequisites:
#   1. Install Emscripten SDK:
#        git clone https://github.com/emscripten-core/emsdk.git
#        cd emsdk && ./emsdk install latest && ./emsdk activate latest
#   2. Source the environment:
#        source <path-to-emsdk>/emsdk_env.sh
#   3. Run this script:
#        chmod +x build.sh && ./build.sh
# ──────────────────────────────────────────────────────────────────────────────

set -euo pipefail

echo "=== Building Space Invaders (C++ → WebAssembly) ==="

em++ game.cpp -o game.js \
    -s USE_SDL=2 \
    -s WASM=1 \
    -s ALLOW_MEMORY_GROWTH=1 \
    -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap"]' \
    -O2

echo "=== Build complete! ==="
echo ""
echo "To run locally:"
echo "  python3 -m http.server 8080"
echo "  Then open http://localhost:8080/index.html"
