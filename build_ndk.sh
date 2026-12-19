#!/bin/sh
# Build libkamiengine.so bang Android NDK.  Dung:  ANDROID_NDK_HOME=/duong/dan/ndk ./build_ndk.sh
set -e
: "${ANDROID_NDK_HOME:?hay dat ANDROID_NDK_HOME}"
for ABI in arm64-v8a armeabi-v7a; do
  cmake -S . -B build/$ABI -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=$ABI -DANDROID_PLATFORM=android-21 -DCMAKE_BUILD_TYPE=Release
  cmake --build build/$ABI -j
  mkdir -p libs/$ABI && cp build/$ABI/libkamiengine.so libs/$ABI/
done
echo "Xong: libs/arm64-v8a/libkamiengine.so  libs/armeabi-v7a/libkamiengine.so"
