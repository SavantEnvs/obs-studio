#!/usr/bin/env bash
#
# mayhem/build.sh — obs-studio fuzz build.
#
# Full OBS cannot be built here (libobs needs FFmpeg >= 8.0, OpenGL, X11/Wayland, and the plugins far
# more), so this compiles the self-contained parser sources of libobs, deps/libcaption,
# shared/opts-parser and plugins/obs-outputs straight into one static library (instrumented with
# $SANITIZER_FLAGS) and links each harness in mayhem/harnesses against it. mayhem/harnesses/stubs.c
# supplies the one libobs core symbol (obs_get_video_info) the subset references but never reaches.
#
# It also builds upstream's own cmocka unit tests (test/cmocka) with normal flags for mayhem/test.sh.
# Everything lands in mayhem/out/ (gitignored by upstream's top-level "/*" rule).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT="$SRC/mayhem/out"
mkdir -p "$OUT"

INCS=(-I"$SRC/mayhem/include" -I"$SRC/libobs" -I"$SRC/deps/libcaption" -I"$SRC/deps/libcaption/caption" -I"$SRC/plugins/obs-outputs"
      -I"$SRC/shared/opts-parser")
DEFS=(-D_GNU_SOURCE -DNO_CRYPTO -D__STDC_CONSTANT_MACROS -DSIMDE_ENABLE_NATIVE_ALIASES)

SOURCES=(
  libobs/util/bmem.c libobs/util/base.c libobs/util/dstr.c libobs/util/utf8.c libobs/util/lexer.c
  libobs/util/cf-lexer.c libobs/util/cf-parser.c libobs/util/config-file.c libobs/util/text-lookup.c
  libobs/util/platform.c libobs/util/platform-nix.c libobs/util/threading-posix.c
  libobs/util/array-serializer.c libobs/util/bitstream.c
  libobs/obs-data.c libobs/obs-nal.c libobs/obs-avc.c libobs/obs-hevc.c libobs/obs-av1.c
  libobs/graphics/shader-parser.c libobs/graphics/effect-parser.c libobs/graphics/image-file.c
  libobs/graphics/libnsgif/gif.c libobs/graphics/libnsgif/lzw.c libobs/media-io/video-frame.c
  shared/opts-parser/opts-parser.c
  plugins/obs-outputs/rtmp-hevc.c
  plugins/obs-outputs/librtmp/amf.c plugins/obs-outputs/librtmp/log.c plugins/obs-outputs/librtmp/parseurl.c
  deps/libcaption/src/caption.c deps/libcaption/src/cea708.c deps/libcaption/src/eia608.c
  deps/libcaption/src/eia608_charmap.c deps/libcaption/src/eia608_from_utf8.c deps/libcaption/src/mpeg.c
  deps/libcaption/src/scc.c deps/libcaption/src/utf8.c deps/libcaption/src/xds.c
  mayhem/harnesses/stubs.c mayhem/harnesses/stubs_graphics.c
)

# compile_lib <objdir> <archive> <flags...>: compile SOURCES in parallel into a static archive.
compile_lib() {
  local objdir="$1" lib="$2"; shift 2
  mkdir -p "$objdir"
  printf '%s\n' "${SOURCES[@]}" | xargs -P "$MAYHEM_JOBS" -I{} sh -c \
    'src="$1"; shift; obj="$OBJDIR/$(echo "$src" | tr / _).o"; extra=""
     case "$src" in plugins/obs-outputs/rtmp-hevc.c) extra="$HEVC_EXTRA" ;; esac
     exec "$CC" -std=gnu17 -w "$@" $extra -c "$SRC/$src" -o "$obj"' \
    sh {} "${DEFS[@]}" "${INCS[@]}" "$@"
  rm -f "$lib"
  ar rcs "$lib" "$objdir"/*.o
}
LIBS=(-ljansson -luuid -lpthread -ldl -lm)
# rtmp-hevc.c's bit reader (rb32: `ptr[0] << 24` on an int) shifts a byte >= 0x80 into the sign bit on
# nearly every real HEVC stream; that one UBSan check (shift-base) is relaxed for that one file so the
# hvcC builder can be fuzzed past its first read. ASan and the rest of UBSan stay on and halting.
HEVC_EXTRA="-fno-sanitize=shift-base"; export HEVC_EXTRA

# 1) the instrumented library
OBJDIR="$OUT/obj-fuzz" ; export OBJDIR
# shellcheck disable=SC2086
compile_lib "$OBJDIR" "$OUT/libobsfuzz.a" $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link

# 2) harnesses: libFuzzer binary + standalone reproducer each
# shellcheck disable=SC2086
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/lsan_off.o"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
HARNESSES=()
for h in "$SRC"/mayhem/harnesses/fuzz_*.c; do
  name="$(basename "$h" .c)"
  HARNESSES+=("$name")
  # shellcheck disable=SC2086
  $CC -std=gnu17 $SANITIZER_FLAGS $DEBUG_FLAGS "${DEFS[@]}" "${INCS[@]}" -c "$h" -o "$OUT/$name.o"
  # shellcheck disable=SC2086
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/$name.o" "$OUT/lsan_off.o" \
    "$OUT/libobsfuzz.a" "${LIBS[@]}" -o "/mayhem/$name"
  # shellcheck disable=SC2086
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/standalone_main.o" "$OUT/$name.o" "$OUT/lsan_off.o" \
    "$OUT/libobsfuzz.a" "${LIBS[@]}" -o "/mayhem/$name-standalone"
done

# 3) upstream's cmocka unit tests, NORMAL flags, against an uninstrumented copy of the same subset
OBJDIR="$OUT/obj-test" ; export OBJDIR
# shellcheck disable=SC2086
compile_lib "$OBJDIR" "$OUT/libobstest.a" -O1 $COVERAGE_FLAGS
mkdir -p "$OUT/tests"
for t in test_serializer test_darray test_bitstream test_os_path; do
  # shellcheck disable=SC2086
  $CC -std=gnu17 -w -O1 $COVERAGE_FLAGS "${DEFS[@]}" "${INCS[@]}" "$SRC/test/cmocka/$t.c" \
    "$OUT/libobstest.a" -lcmocka "${LIBS[@]}" -o "$OUT/tests/$t"
done
# upstream's fifth ctest test (plugins/obs-x264/cmake/x264-test.cmake): plain main(), exit(1) on a failed CHECK
# shellcheck disable=SC2086
$CC -std=gnu17 -w -O1 $COVERAGE_FLAGS "${DEFS[@]}" "${INCS[@]}" "$SRC/plugins/obs-x264/obs-x264-test.c" \
  "$OUT/libobstest.a" "${LIBS[@]}" -o "$OUT/tests/obs-x264-test"
# shellcheck disable=SC2086
$CC -std=gnu17 -w -O1 $COVERAGE_FLAGS "${DEFS[@]}" "${INCS[@]}" "$SRC/mayhem/selftest/obs_selftest.c" \
  "$OUT/libobstest.a" "${LIBS[@]}" -o "$OUT/tests/obs_selftest"
echo "built: ${HARNESSES[*]}"
