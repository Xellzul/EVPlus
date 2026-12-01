#!/bin/sh
# Builds the minimal LGPL FFmpeg the game's media layer uses (sources/media/), as shared libraries: 64-bit
# Windows DLLs with llvm-mingw, or with "native" this system's own (clang; on macOS one build per processor in
# $FFMPEG_ARCH, joined with lipo), and installs its licence as share/licenses/FFmpeg-COPYING.LGPLv2.1.txt.
# CMake runs this on the first configure (into <build>/ffmpeg) unless -DFFMPEG_ROOT points at an existing install.
#
#   cmake/build-ffmpeg.sh <ffmpeg-x.y.z.tar.xz> <install dir> [llvm-mingw root | native]
#
# Needs: sh, make, tar with xz. No nasm: the hand-written x86 assembly is off (--disable-x86asm).
# LGPL: no --enable-gpl / --enable-nonfree.
set -e

tarball=$1
prefix=$2
llvm=${3:-/opt/llvm-mingw}
if [ -z "$tarball" ] || [ -z "$prefix" ]; then
    echo "usage: $0 <ffmpeg tarball> <install dir> [llvm-mingw root | native]" >&2
    exit 2
fi

case $prefix in /*) ;; *) prefix=$PWD/$prefix ;; esac   # build() changes directory
work=$prefix.work
rm -rf "$work"
mkdir -p "$work"
tar -xJf "$tarball" -C "$work"
src=$(find "$work" -mindepth 1 -maxdepth 1 -type d -name 'ffmpeg-*' | head -n 1)

# build <stage dir> <configure options>: installs under <stage dir>$prefix
build() {
    stage=$1
    shift
    dir=$work/build-$(basename "$stage")
    mkdir -p "$dir"
    cd "$dir"
    "$src/configure" "$@" \
        --prefix="$prefix" \
        --enable-shared --disable-static \
        --disable-programs --disable-doc --disable-network --disable-autodetect --disable-x86asm \
        --disable-debug \
        --disable-everything \
        --disable-avdevice --disable-avfilter \
        --enable-avformat --enable-avcodec --enable-swscale --enable-swresample \
        --enable-protocol=file \
        --enable-demuxer=mov,mp3,aiff,wav \
        --enable-parser=mpeg4video,mpegaudio,h263,mjpeg \
        --enable-decoder=mpeg4,h263,cinepak,svq1,svq3,qtrle,mjpeg,rpza,smc,rawvideo,8bps \
        --enable-decoder=mp3float,mp3,mp2float,mp2,aac,alac,qdm2,qdmc,mace3,mace6,adpcm_ima_qt \
        --enable-decoder=pcm_s16be,pcm_s16le,pcm_s24be,pcm_s8,pcm_u8,pcm_mulaw,pcm_alaw,pcm_f32be,gsm
    make
    make install DESTDIR="$stage"
}

if [ "$llvm" = native ] && [ "$(uname)" = Darwin ]; then
    # @rpath: found beside the program. Built for the game's oldest macOS and processors ($FFMPEG_ARCH,
    # space-separated, default arm64) whatever the shell runs as, hence the cross-compile
    export MACOSX_DEPLOYMENT_TARGET=${MACOSX_DEPLOYMENT_TARGET:-11.0}
    archs=${FFMPEG_ARCH:-arm64}
    for arch in $archs; do
        build "$work/stage-$arch" --cc=clang --cxx=clang++ --ld=clang --enable-pthreads --install-name-dir=@rpath \
            --enable-cross-compile --target-os=darwin --arch="$arch" \
            --extra-cflags="-arch $arch" --extra-ldflags="-arch $arch"
    done
    # headers and symlinks from the first build; each real dylib joined from all builds
    set -- $archs
    mkdir -p "$prefix"
    cp -R "$work/stage-$1$prefix/." "$prefix/"
    if [ $# -gt 1 ]; then
        for f in "$prefix"/lib/*.dylib; do
            [ -L "$f" ] && continue
            name=$(basename "$f")
            parts=""
            for arch in $archs; do
                parts="$parts $work/stage-$arch$prefix/lib/$name"
            done
            lipo -create $parts -output "$f"
        done
    fi
elif [ "$llvm" = native ]; then
    build "$work/stage" --cc=clang --cxx=clang++ --ld=clang --enable-pthreads
    mkdir -p "$prefix"
    cp -R "$work/stage$prefix/." "$prefix/"
else
    t=$llvm/bin/x86_64-w64-mingw32
    build "$work/stage" \
        --target-os=mingw32 --arch=x86_64 --enable-cross-compile --cross-prefix="$t-" \
        --cc="$t-clang" --cxx="$t-clang++" --ld="$t-clang" \
        --ar="$llvm/bin/llvm-ar" --ranlib="$llvm/bin/llvm-ranlib" --nm="$llvm/bin/llvm-nm" \
        --strip="$llvm/bin/llvm-strip" --windres="$t-windres" \
        --enable-w32threads --disable-pthreads
    mkdir -p "$prefix"
    cp -R "$work/stage$prefix/." "$prefix/"
fi
mkdir -p "$prefix/share/licenses"
cp "$src/COPYING.LGPLv2.1" "$prefix/share/licenses/FFmpeg-COPYING.LGPLv2.1.txt"
cd /
rm -rf "$work"
