#!/usr/bin/env bash
#
# mayhem/build.sh — builds the Qt-free wxdata parsing library twice (sanitized for the fuzz
# harnesses, normal flags for the functional oracle), then every harness + its -standalone reproducer.
# Dependencies: apt -dev packages plus units / hsluv-c from /opt/toolchains/deps (see Dockerfile).
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

SRC="${SRC:-/mayhem}"
cd "$SRC"

DEPS=/opt/toolchains/deps
INC="-I$SRC/wxdata/include -I$SRC/wxdata/source -I$DEPS/units-da6dd91/src/include -I$DEPS/hsluv-c-982217c/src/src"
LIBS="-lboost_json -lboost_iostreams $(pkg-config --libs re2) -lspdlog -lfmt -lbz2 -lz -lssl -lcrypto -ltbb -lpthread"

# The Qt-free, network-free subset of wxdata (config/, provider/ and network/{cpr,dir_list} need cpr and the AWS SDK).
mapfile -t SOURCES < <(find wxdata/source/scwx/awips wxdata/source/scwx/common wxdata/source/scwx/gr \
                            wxdata/source/scwx/util wxdata/source/scwx/wsr88d wxdata/source/scwx/types \
                            -name '*.cpp' | LC_ALL=C sort)
# util/time.cpp asks the NTP client for an offset; mayhem/ntp_stub.cpp stands in for the UDP client.
SOURCES+=(mayhem/ntp_stub.cpp)
HSLUV_C=("$DEPS/hsluv-c-982217c/src/src/hsluv.c")

# build_lib <dir> <flags...>: compile every source to <dir>/<name>.o (skipping up-to-date objects)
# and archive them into <dir>/libwxdata.a.
build_lib() {
  local dir="$1"; shift
  mkdir -p "$dir"
  local objs=()
  local jobs=()
  for f in "${SOURCES[@]}"; do
    local o="$dir/$(echo "${f#wxdata/source/scwx/}" | tr / _).o"
    objs+=("$o")
    if [ ! -f "$o" ] || [ "$f" -nt "$o" ]; then jobs+=("$f|$o"); fi
  done
  { printf '%s\n' "${jobs[@]}" | grep . || true; } | xargs -r -P "$MAYHEM_JOBS" -I{} bash -c \
    'IFS="|" read -r f o <<< "{}"; "$0" -std=c++20 -c '"$*"' '"$INC"' "$f" -o "$o"' "$CXX"
  $CC -c "${@}" -I"$DEPS/hsluv-c-982217c/src/src" "${HSLUV_C[0]}" -o "$dir/hsluv.o" 2>/dev/null || \
    $CC -c "${@/-std=c++20/}" -I"$DEPS/hsluv-c-982217c/src/src" "${HSLUV_C[0]}" -o "$dir/hsluv.o"
  rm -f "$dir/libwxdata.a"
  ar rcs "$dir/libwxdata.a" "${objs[@]}" "$dir/hsluv.o"
}

# 1) Fuzz library: project sources instrumented with sanitizers and DWARF 3.
# -fsanitize=fuzzer-no-link adds SanCov edge instrumentation to the library without the libFuzzer main.
build_lib build-fuzz $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link -O1

# 2) Harnesses: libFuzzer binary + standalone reproducer, both with the LSan-off hook.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/lsan_off.o
$CC  $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o
for h in mayhem/harnesses/fuzz_*.cc; do
  n="$(basename "$h" .cc)"
  $CXX -std=c++20 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link -O1 $INC -Imayhem/harnesses -c "$h" -o "build-fuzz/$n.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build-fuzz/$n.o" build-fuzz/lsan_off.o \
       build-fuzz/libwxdata.a $LIBS -o "$SRC/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS build-fuzz/standalone_main.o "build-fuzz/$n.o" build-fuzz/lsan_off.o \
       build-fuzz/libwxdata.a $LIBS -o "$SRC/$n-standalone"
done

# 3) Functional tests with the project's NORMAL flags (no sanitizers).
build_lib build-test -O1 $COVERAGE_FLAGS

# 3a) Upstream's gtest suite (test/source/scwx/**), the Qt-free, network-free wxdata subset, built into
# build-test/wxgtest. wxtest.cpp (upstream's main) needs Qt and the AWS SDK, so gtest_main replaces it.
# Excluded test files (not built):
#   network/dir_list.test.cpp, network/ntp_client.test.cpp  - need cpr / a live network (DirList fetches URLs)
#   config/*.test.cpp, provider/*.test.cpp                  - need cpr, the AWS SDK and live services
#   qt/**                                                   - need Qt, OpenGL, maplibre
# test/data is the submodule dpaulat/supercell-wx-test-data, cached by the Dockerfile.
TESTDATA=$DEPS/supercell-wx-test-data-e8894b4/src
mapfile -t TESTS < <(find test/source/scwx/awips test/source/scwx/common test/source/scwx/gr \
                          test/source/scwx/types test/source/scwx/util test/source/scwx/wsr88d \
                          -name '*.test.cpp' | LC_ALL=C sort)
mkdir -p build-test/tests
tobjs=()
for t in "${TESTS[@]}"; do tobjs+=("build-test/tests/$(echo "${t#test/source/scwx/}" | tr / _).o"); done
for i in "${!TESTS[@]}"; do printf '%s|%s\n' "${TESTS[$i]}" "${tobjs[$i]}"; done | xargs -r -P "$MAYHEM_JOBS" -I{} bash -c \
  'IFS="|" read -r f o <<< "{}"; "$0" -std=c++20 -O1 -c $1 -DSCWX_TEST_DATA_DIR="\"$2\"" '"$INC"' "$f" -o "$o"' \
  "$CXX" "$COVERAGE_FLAGS" "$TESTDATA"
$CXX -std=c++20 -O1 $COVERAGE_FLAGS "${tobjs[@]}" build-test/libwxdata.a -lgtest_main -lgtest $LIBS -o build-test/wxgtest

# 3b) Supplementary known-answer oracle.
$CXX -std=c++20 -O1 $COVERAGE_FLAGS $INC mayhem/oracle.cpp build-test/libwxdata.a $LIBS -o build-test/wxoracle
