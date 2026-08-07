#!/bin/sh
set -eu

PROJECT_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BUILD_DIR="$PROJECT_ROOT/.test-bin"
CXX=${CXX:-xcrun clang++}

mkdir -p "$BUILD_DIR"

run_core() {
  $CXX -std=c++17 -Wall -Wextra -Werror \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/core_test.cpp" \
    "$PROJECT_ROOT/module/jni/core.cpp" \
    -o "$BUILD_DIR/core_test"
  "$BUILD_DIR/core_test"
}

case "${1:-all}" in
  core|all) run_core ;;
  *)
    echo "unknown test suite: $1" >&2
    exit 2
    ;;
esac
