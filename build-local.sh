#!/usr/bin/env bash
set -euo pipefail

ROOT="${XSDK_ROOT:-$HOME/xsdk}"
TOOLCHAIN="${XSDK_TOOLCHAIN:-$HOME/xsdk-gcc}"
BUILD_DIR="${BUILD_DIR:-build}"
GENERATOR="${CMAKE_GENERATOR:-}"

if [[ ! -f "$ROOT/cmake/xsdk.cmake" ]]; then
  echo "xsdk nao encontrado em $ROOT. Defina XSDK_ROOT com a pasta do SDK." >&2
  exit 2
fi
if [[ ! -x "$TOOLCHAIN/bin/powerpc-xsdk-elf-gcc" ]]; then
  echo "Toolchain nao encontrado em $TOOLCHAIN. Defina XSDK_TOOLCHAIN com o PREFIX do GCC." >&2
  exit 2
fi
if [[ -z "$GENERATOR" ]]; then
  if command -v ninja >/dev/null 2>&1; then
    GENERATOR="Ninja"
  else
    GENERATOR="Unix Makefiles"
  fi
fi

cmake -S . -B "$BUILD_DIR" -G "$GENERATOR" \
  -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$TOOLCHAIN" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR"

XEX="$BUILD_DIR/tvhome360.xex"
if [[ ! -s "$XEX" ]]; then
  echo "Build terminou sem gerar $XEX" >&2
  exit 1
fi
mkdir -p dist
cp "$XEX" dist/TVHome360.xex
cp "$XEX" dist/default.xex
printf 'XEX gerados: %s e %s\n' "$PWD/dist/TVHome360.xex" "$PWD/dist/default.xex"
