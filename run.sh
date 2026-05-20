#!/usr/bin/env bash
set -euo pipefail

# Run from this script's directory so relative paths always work.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

PORT="${1:-8080}"

# If em++ is not in PATH, try loading local emsdk from this repo.
if ! command -v em++ >/dev/null 2>&1; then
  if [[ -f "$SCRIPT_DIR/emsdk/emsdk_env.sh" ]]; then
    # shellcheck source=/dev/null
    source "$SCRIPT_DIR/emsdk/emsdk_env.sh"
  fi
fi

if ! command -v em++ >/dev/null 2>&1; then
  echo "Error: em++ not found."
  echo "Install/activate Emscripten, or use the local ./emsdk setup."
  exit 1
fi

echo "[1/3] Building WebAssembly game..."
em++ game.cpp -o game.js \
  -s USE_SDL=2 \
  -s WASM=1 \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap"]' \
  -O2

echo "[2/3] Starting local server on port $PORT..."
URL="http://localhost:${PORT}/index.html"

echo "[3/3] Opening $URL"
if command -v open >/dev/null 2>&1; then
  open "$URL"
fi

python3 -m http.server "$PORT"
