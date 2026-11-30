#!/usr/bin/env bash
#
# mayhem/build.sh — build Cbc's fuzz harnesses and the oracle `cbc` used by mayhem/test.sh.
#
#  1) CoinUtils/Osi/Clp/Cgl (sources pinned in the image under /opt/toolchains/deps/*/src) and Cbc
#     itself, all with $SANITIZER_FLAGS + coverage, out of tree under mayhem/build/fuzz, installed
#     into mayhem/build/fuzz-prefix.
#  2) Every harness in mayhem/harnesses/ twice: libFuzzer binary + -standalone reproducer, in /mayhem.
#  3) Cbc with NORMAL flags against the uninstrumented deps in /opt/toolchains/deps (the oracle).
# Re-runnable (configure only runs once per build dir) and offline (nothing is fetched).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:?STANDALONE_FUZZ_MAIN must be set (provided by the base image)}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
B="$SRC/mayhem/build"
DEPS=/opt/toolchains/deps
DEP_NAMES=(CoinUtils Osi Clp Cgl)
dep_dir() { ls -d "$DEPS/$1"-* | head -n1; }

COMMON_CONF=(--disable-shared --enable-static --without-lapack --without-blas --disable-readline)

# configure_and_install <srcdir> <builddir> <prefix> <pkgconfig path> <cflags> <ldflags>
configure_and_install() {
  local src="$1" bld="$2" pfx="$3" pc="$4" fl="$5" ldf="$6"
  mkdir -p "$bld"
  if [ ! -f "$bld/config.status" ]; then
    (cd "$bld" && PKG_CONFIG_PATH="$pc" "$src/configure" --prefix="$pfx" "${COMMON_CONF[@]}" \
        CC="$CC" CXX="$CXX" CFLAGS="$fl" CXXFLAGS="$fl" LDFLAGS="$ldf")
  fi
  make -C "$bld" -j"$MAYHEM_JOBS"
  make -C "$bld" install
}

# 1) Sanitized, coverage-instrumented stack.
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
FPFX="$B/fuzz-prefix"
# UBSan relaxation, CoinUtils only: CoinMpsCardReader::cleanCard() forms `card_ - 1` (CoinMpsIO.cpp:282),
# which UBSan's array-bounds check reports on EVERY MPS line read, so no MPS input could be fuzzed.
# Only `array-bounds` is dropped for CoinUtils; ASan still catches real out-of-bounds accesses there.
dep_extra() { case "$1" in CoinUtils) [ -n "$SANITIZER_FLAGS" ] && echo "-fno-sanitize=array-bounds" ;; esac; true; }
for n in "${DEP_NAMES[@]}"; do
  configure_and_install "$(dep_dir "$n")/src" "$B/fuzz/$n" "$FPFX" "$FPFX/lib/pkgconfig" \
      "$FUZZ_FLAGS $(dep_extra "$n")" "$SANITIZER_FLAGS"
done
configure_and_install "$SRC" "$B/fuzz/Cbc" "$FPFX" "$FPFX/lib/pkgconfig" "$FUZZ_FLAGS" "$SANITIZER_FLAGS"

# 2) Harnesses.
INC=(-I"$FPFX/include/coin-or" -I"$SRC/mayhem/harnesses")
LIBS=(-L"$FPFX/lib" -lCbc -lCgl -lOsiClp -lClp -lOsi -lCoinUtils -lbz2 -lz -lpthread -lm)
HFLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS"
mkdir -p "$B/obj"
$CXX $HFLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$B/obj/lsan_off.o"
$CC $HFLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/obj/standalone_main.o"
for h in "$SRC"/mayhem/harnesses/fuzz_*.cc; do
  name="$(basename "$h" .cc)"
  $CXX $HFLAGS -fsanitize=fuzzer-no-link "${INC[@]}" -c "$h" -o "$B/obj/$name.o"
  $CXX $HFLAGS $LIB_FUZZING_ENGINE "$B/obj/$name.o" "$B/obj/lsan_off.o" "${LIBS[@]}" -o "$SRC/$name"
  $CXX $HFLAGS "$B/obj/$name.o" "$B/obj/standalone_main.o" "$B/obj/lsan_off.o" "${LIBS[@]}" \
      -fsanitize=fuzzer-no-link -o "$SRC/$name-standalone"
done

# 3) Oracle build: Cbc with normal flags against the uninstrumented deps baked into the image.
PC=""
for n in "${DEP_NAMES[@]}"; do PC="$(dep_dir "$n")/lib/pkgconfig${PC:+:$PC}"; done
configure_and_install "$SRC" "$B/test/Cbc" "$B/test-prefix" "$PC" "-O2 $COVERAGE_FLAGS" "$COVERAGE_FLAGS"
