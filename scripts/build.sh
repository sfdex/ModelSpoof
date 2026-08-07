#!/bin/sh
set -eu

PROJECT_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
DEFAULT_NDK=/Users/dijkstra/Library/Android/sdk/ndk/28.2.13676358
ZY_NDK_ROOT=${ANDROID_NDK_ROOT:-${ANDROID_NDK_HOME:-$DEFAULT_NDK}}
STAGE_DIR="$PROJECT_ROOT/.build/module-stage"
OUTPUT_DIR="$PROJECT_ROOT/out"
OUTPUT_ZIP="$OUTPUT_DIR/s26spoof-v1.0.0.zip"

if [ ! -x "$ZY_NDK_ROOT/ndk-build" ]; then
  echo "ndk-build not found: $ZY_NDK_ROOT/ndk-build" >&2
  exit 2
fi

NDK_REVISION=$(sed -n 's/^Pkg.Revision[[:space:]]*=[[:space:]]*//p' \
  "$ZY_NDK_ROOT/source.properties" | sed -n '1p')
NDK_MAJOR=${NDK_REVISION%%.*}
if [ -z "$NDK_MAJOR" ] || [ "$NDK_MAJOR" -lt 27 ]; then
  echo "Android NDK r27 or newer is required; found ${NDK_REVISION:-unknown}" >&2
  exit 2
fi

export ANDROID_NDK_ROOT=$ZY_NDK_ROOT

"$PROJECT_ROOT/scripts/test-host.sh" all
"$ZY_NDK_ROOT/ndk-build" -C "$PROJECT_ROOT/module" -j1

ARM64_LIBRARY="$PROJECT_ROOT/module/libs/arm64-v8a/libs26spoof.so"
ARM32_LIBRARY="$PROJECT_ROOT/module/libs/armeabi-v7a/libs26spoof.so"
if [ ! -f "$ARM64_LIBRARY" ] || [ ! -f "$ARM32_LIBRARY" ]; then
  echo "one or more Zygisk ABI libraries were not produced" >&2
  exit 1
fi

rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR/zygisk" "$OUTPUT_DIR"
cp "$PROJECT_ROOT/module/module.prop" "$STAGE_DIR/module.prop"
cp "$PROJECT_ROOT/module/skip_mount" "$STAGE_DIR/skip_mount"
cp "$ARM64_LIBRARY" "$STAGE_DIR/zygisk/arm64-v8a.so"
cp "$ARM32_LIBRARY" "$STAGE_DIR/zygisk/armeabi-v7a.so"

rm -f "$OUTPUT_ZIP"
(
  cd "$STAGE_DIR"
  find module.prop skip_mount zygisk -type f | LC_ALL=C sort | \
    zip -X -q "$OUTPUT_ZIP" -@
)

"$PROJECT_ROOT/scripts/verify-package.sh" "$OUTPUT_ZIP"
echo "module ZIP: $OUTPUT_ZIP"
