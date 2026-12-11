#!/bin/bash
# libass estatica para o Android (NDK), uma pasta por ABI:
#   ~/.cache/nuvio-android/ass/<abi>/{include,lib}
#
#   tools/build-ass-android.sh armeabi-v7a [arm64-v8a]
#
# FreeType e HarfBuzz vem do SDL2_ttf-2.22.0/external (as mesmas fontes que o
# CMake do app ja baixa). A FreeType daqui serve so para o configure do
# libass: no link final entra o alvo `freetype` do SDL2_ttf (mesma versao), para
# nao haver dois FT_* dentro da libmain.so. HarfBuzz sai sem FreeType (o libass
# usa as proprias funcoes de fonte). Sem fontconfig: o app entrega as fontes.
set -euo pipefail
NDK="${ANDROID_NDK_HOME:-${ANDROID_HOME:-$HOME/Android/Sdk}/ndk/27.2.12479018}"
CACHE="${NUVIO_ANDROID_CACHE:-$HOME/.cache/nuvio-android}"
TTF="$CACHE/src/SDL2_ttf-2.22.0"
API=24
FRIBIDI_VERSION=1.0.16
LIBASS_VERSION=0.17.5
TC="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
CMAKE="${CMAKE:-$(command -v cmake || echo "${ANDROID_HOME:-$HOME/Android/Sdk}/cmake/3.22.1/bin/cmake")}"
[ -d "$TTF/external/freetype" ] || { echo "build-ass-android: rode tools/android.sh antes (falta $TTF)" >&2; exit 1; }
DL="$CACHE/ass-src"; mkdir -p "$DL"
baixa() { [ -f "$DL/$2" ] || curl -fsSL "$1" -o "$DL/$2"; }
baixa "https://github.com/fribidi/fribidi/releases/download/v${FRIBIDI_VERSION}/fribidi-${FRIBIDI_VERSION}.tar.xz" fribidi.tar.xz
baixa "https://github.com/libass/libass/releases/download/${LIBASS_VERSION}/libass-${LIBASS_VERSION}.tar.xz" libass.tar.xz

for ABI in "${@:-armeabi-v7a}"; do
  case "$ABI" in
    armeabi-v7a) HOST=armv7a-linux-androideabi;;
    arm64-v8a)   HOST=aarch64-linux-android;;
    x86_64)      HOST=x86_64-linux-android;;
    *) echo "ABI desconhecida: $ABI" >&2; exit 2;;
  esac
  P="$CACHE/ass/$ABI"
  if [ -f "$P/lib/libass.a" ] && [ "${NUVIO_ASS_REFAZ:-0}" != 1 ]; then echo "libass $ABI ja pronta em $P"; continue; fi
  B="$CACHE/ass-build/$ABI"; rm -rf "$B" "$P"; mkdir -p "$B" "$P"
  export CC="$TC/${HOST}${API}-clang" CXX="$TC/${HOST}${API}-clang++"
  export AR="$TC/llvm-ar" RANLIB="$TC/llvm-ranlib" STRIP="$TC/llvm-strip" NM="$TC/llvm-nm"
  export CFLAGS="-O2 -fPIC -ffunction-sections -fdata-sections" CXXFLAGS="-O2 -fPIC -ffunction-sections -fdata-sections"
  CM=("$CMAKE" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake"
      -DANDROID_ABI="$ABI" -DANDROID_PLATFORM=android-$API -DCMAKE_BUILD_TYPE=Release
      -DCMAKE_INSTALL_PREFIX="$P" -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF)

  echo "== freetype ($ABI)"
  "${CM[@]}" -S "$TTF/external/freetype" -B "$B/ft" -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON \
    -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON >/dev/null
  "$CMAKE" --build "$B/ft" >/dev/null; "$CMAKE" --install "$B/ft" >/dev/null

  echo "== harfbuzz ($ABI)"
  "${CM[@]}" -S "$TTF/external/harfbuzz" -B "$B/hb" -DHB_HAVE_FREETYPE=OFF -DHB_BUILD_SUBSET=OFF \
    -DHB_HAVE_GLIB=OFF -DHB_HAVE_ICU=OFF -DHB_BUILD_UTILS=OFF -DCMAKE_CXX_FLAGS="-fno-exceptions -fno-rtti" >/dev/null
  "$CMAKE" --build "$B/hb" >/dev/null; "$CMAKE" --install "$B/hb" >/dev/null

  echo "== fribidi ($ABI)"
  tar -xf "$DL/fribidi.tar.xz" -C "$B"
  ( cd "$B/fribidi-${FRIBIDI_VERSION}"
    ./configure --host="$HOST" --prefix="$P" --enable-static --disable-shared >/dev/null
    make -j"${NUVIO_BUILD_JOBS:-4}" -C gen.tab >/dev/null 2>&1 || true
    make -j"${NUVIO_BUILD_JOBS:-4}" -C lib >/dev/null; make -C lib install >/dev/null
    mkdir -p "$P/lib/pkgconfig"; cp fribidi.pc "$P/lib/pkgconfig/" )

  echo "== libass ($ABI)"
  tar -xf "$DL/libass.tar.xz" -C "$B"
  ( cd "$B/libass-${LIBASS_VERSION}"
    export PKG_CONFIG_LIBDIR="$P/lib/pkgconfig" PKG_CONFIG_PATH=""
    export FREETYPE_CFLAGS="-I$P/include/freetype2" FREETYPE_LIBS="-L$P/lib -lfreetype"
    export FRIBIDI_CFLAGS="-I$P/include/fribidi -DFRIBIDI_LIB_STATIC" FRIBIDI_LIBS="-L$P/lib -lfribidi"
    export HARFBUZZ_CFLAGS="-I$P/include/harfbuzz" HARFBUZZ_LIBS="-L$P/lib -lharfbuzz -static-libstdc++ -lc++"
    ./configure --host="$HOST" --prefix="$P" --enable-static --disable-shared --disable-fontconfig \
      --disable-require-system-font-provider --disable-libunibreak --disable-asm \
      --disable-coretext --disable-directwrite >/dev/null
    make -j"${NUVIO_BUILD_JOBS:-4}" >/dev/null; make install >/dev/null )

  test -f "$P/include/ass/ass.h"; test -f "$P/lib/libass.a"
  test -f "$P/lib/libharfbuzz.a"; test -f "$P/lib/libfribidi.a"
  echo "ok: libass $ABI em $P ($(du -ch "$P"/lib/lib{ass,harfbuzz,fribidi}.a | tail -1 | cut -f1))"
done
