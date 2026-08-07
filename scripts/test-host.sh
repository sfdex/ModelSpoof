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

run_maps() {
  $CXX -std=c++17 -Wall -Wextra -Werror \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/maps_test.cpp" \
    "$PROJECT_ROOT/module/jni/maps.cpp" \
    -o "$BUILD_DIR/maps_test"
  "$BUILD_DIR/maps_test"
}

run_property_hooks() {
  $CXX -std=c++17 -Wall -Wextra -Werror \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/property_hooks_test.cpp" \
    "$PROJECT_ROOT/module/jni/property_hooks.cpp" \
    "$PROJECT_ROOT/module/jni/core.cpp" \
    -o "$BUILD_DIR/property_hooks_test"
  "$BUILD_DIR/property_hooks_test"
}

case "${1:-all}" in
  core) run_core ;;
  maps) run_maps ;;
  property-hooks) run_property_hooks ;;
  all)
    run_core
    run_maps
    run_property_hooks
    ;;
  *)
    echo "unknown test suite: $1" >&2
    exit 2
    ;;
esac
