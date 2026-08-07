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
  require_ndk
  $CXX -std=c++17 -Wall -Wextra -Werror \
    -idirafter "$JNI_INCLUDE" \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/property_hooks_test.cpp" \
    "$PROJECT_ROOT/module/jni/property_hooks.cpp" \
    "$PROJECT_ROOT/module/jni/core.cpp" \
    -o "$BUILD_DIR/property_hooks_test"
  "$BUILD_DIR/property_hooks_test"

  $CXX -std=c++17 -Wall -Wextra -Werror \
    -idirafter "$JNI_INCLUDE" \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/native_hooks_test.cpp" \
    "$PROJECT_ROOT/module/jni/native_hooks.cpp" \
    "$PROJECT_ROOT/module/jni/property_hooks.cpp" \
    "$PROJECT_ROOT/module/jni/core.cpp" \
    -o "$BUILD_DIR/native_hooks_test"
  "$BUILD_DIR/native_hooks_test"
}

require_ndk() {
  if [ -z "${ANDROID_NDK_ROOT:-}" ]; then
    echo "ANDROID_NDK_ROOT is required for JNI host tests" >&2
    exit 2
  fi
  JNI_INCLUDE="$ANDROID_NDK_ROOT/toolchains/llvm/prebuilt/darwin-x86_64/sysroot/usr/include"
  if [ ! -f "$JNI_INCLUDE/jni.h" ]; then
    echo "jni.h not found under ANDROID_NDK_ROOT" >&2
    exit 2
  fi
}

run_jni() {
  require_ndk
  $CXX -std=c++17 -Wall -Wextra -Werror \
    -idirafter "$JNI_INCLUDE" \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/build_fields_test.cpp" \
    "$PROJECT_ROOT/module/jni/build_fields.cpp" \
    -o "$BUILD_DIR/build_fields_test"
  "$BUILD_DIR/build_fields_test"

  $CXX -std=c++17 -Wall -Wextra -Werror \
    -idirafter "$JNI_INCLUDE" \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/java_property_hook_test.cpp" \
    "$PROJECT_ROOT/module/jni/property_hooks.cpp" \
    "$PROJECT_ROOT/module/jni/core.cpp" \
    -o "$BUILD_DIR/java_property_hook_test"
  "$BUILD_DIR/java_property_hook_test"
}

run_lifecycle() {
  $CXX -std=c++17 -Wall -Wextra -Werror \
    -I"$PROJECT_ROOT/module/jni/include" \
    -I"$PROJECT_ROOT/tests/native" \
    "$PROJECT_ROOT/tests/native/lifecycle_test.cpp" \
    "$PROJECT_ROOT/module/jni/lifecycle.cpp" \
    "$PROJECT_ROOT/module/jni/core.cpp" \
    -o "$BUILD_DIR/lifecycle_test"
  "$BUILD_DIR/lifecycle_test"
}

case "${1:-all}" in
  core) run_core ;;
  maps) run_maps ;;
  property-hooks) run_property_hooks ;;
  jni) run_jni ;;
  lifecycle) run_lifecycle ;;
  all)
    run_core
    run_maps
    run_property_hooks
    run_jni
    run_lifecycle
    ;;
  *)
    echo "unknown test suite: $1" >&2
    exit 2
    ;;
esac
