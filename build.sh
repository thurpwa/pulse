#!/usr/bin/env bash
set -euo pipefail

# se o g++ não estiver no PATH, dá pra passar outro pelo CXX
CXX="${CXX:-g++}"
BUILD_DIR="${BUILD_DIR:-build}"
OUTPUT="${OUTPUT:-$BUILD_DIR/pulse.exe}"

if ! command -v "$CXX" >/dev/null 2>&1; then
    echo "[ops] não achei o compilador '$CXX'."
    echo "confere se o MinGW-w64 ou w64devkit tá no PATH."
    exit 1
fi

mkdir -p "$BUILD_DIR/config"
cp config/settings.json "$BUILD_DIR/config/settings.json"

echo "[pulse] compilando..."

"$CXX" \
    -std=c++17 -O2 -DNDEBUG \
    -static -static-libgcc -static-libstdc++ \
    -Wall -Wextra \
    -mwindows \
    -Isrc \
    src/main.cpp \
    src/overlay/Overlay.cpp \
    src/monitor/Monitor.cpp \
    src/config/Config.cpp \
    -o "$OUTPUT" \
    -luser32 -lgdi32 -lkernel32

echo
echo "[ok] saiu: $OUTPUT"
