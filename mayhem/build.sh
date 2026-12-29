#!/usr/bin/env bash
# Builds (1) the three sanitized libFuzzer harnesses + their -standalone reproducers and
# (2) the functional self-test with NORMAL flags. r8brain-free-src is header-only (plus
# DLL/r8bsrc.cpp), so the "project" is compiled into each harness with $SANITIZER_FLAGS.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT=/mayhem
CXXF="-std=c++11 -O1 -I$SRC -include $SRC/mayhem/r8b_assert.h -DR8BSRC_DECL="

# Leak detection off (ASan/UBSan stay on); linked into every fuzz + standalone binary.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
# C driver compiled as C so LLVMFuzzerTestOneInput keeps C linkage.
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
# The exported C API is a normal .cpp; build it once with the sanitizers and SanCov
# (fuzzer-no-link) so the library code is coverage-guided, not just the harness.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $CXXF -fsanitize=fuzzer-no-link -c DLL/r8bsrc.cpp -o "$OUT/r8bsrc.o"

build() { # name extra-objects...
  local n="$1"; shift
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $CXXF $LIB_FUZZING_ENGINE "mayhem/$n/$n.cpp" "$@" \
      "$OUT/lsan_off.o" -o "$OUT/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $CXXF "mayhem/$n/$n.cpp" "$@" \
      "$OUT/standalone_main.o" "$OUT/lsan_off.o" -o "$OUT/$n-standalone"
}
build fuzz_resampler
build fuzz_resampler_presets
build fuzz_dll_api "$OUT/r8bsrc.o"

# Functional oracle: project's NORMAL flags, no sanitizers.
$CXX -std=c++11 -O2 $COVERAGE_FLAGS -I"$SRC" -DR8BSRC_DECL= mayhem/selftest.cpp DLL/r8bsrc.cpp \
    -o "$OUT/r8b_selftest"
