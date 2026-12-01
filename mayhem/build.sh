#!/usr/bin/env bash
# mayhem/build.sh — builds TGUI twice and the fuzz harnesses:
#   build-fuzz/   libtgui-s.a with $SANITIZER_FLAGS + SanCov + DWARF 3 (fuzzed code is instrumented)
#   build-tests/  upstream's Catch test suite with the project's normal Release flags (test.sh runs it)
# Both use TGUI_BACKEND=SDL_RENDERER so the generated include/TGUI/Config.hpp (written into the
# source tree by upstream's CMake) is identical for both and neither build invalidates the other.
# The harnesses install their own headless stub backend (mayhem/harnesses/stub_backend.hpp).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

COMMON_CMAKE=(-G Ninja -DTGUI_BACKEND=SDL_RENDERER -DTGUI_SHARED_LIBS=OFF -DBUILD_SHARED_LIBS=OFF
              -DTGUI_BUILD_GUI_BUILDER=OFF -DTGUI_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release)

# 1) Sanitized + coverage-instrumented library. CMAKE_CXX_FLAGS_RELEASE drops upstream's -DNDEBUG so
#    TGUI's own asserts stay live under fuzzing.
#    UBSan's float-cast-overflow is relaxed (only that check; ASan and the rest of UBSan stay on and
#    halting): TextArea::updateScrollbars() casts a negative float viewport size to unsigned whenever
#    a TextArea is narrower than its scrollbar (TextArea.cpp, static_cast<unsigned int>(innerSize -
#    scrollbar - padding)), which fires on essentially every input that creates a TextArea and would
#    make all targets crash on their first seed.
FUZZ_FLAGS="$SANITIZER_FLAGS -fno-sanitize=float-cast-overflow -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake -S . -B build-fuzz "${COMMON_CMAKE[@]}" -DTGUI_BUILD_TESTS=OFF \
      -DCMAKE_C_FLAGS="$FUZZ_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
      -DCMAKE_C_FLAGS_RELEASE="-O1" -DCMAKE_CXX_FLAGS_RELEASE="-O1"
cmake --build build-fuzz -j"$MAYHEM_JOBS"
LIB=$(find build-fuzz/lib -name 'libtgui*.a' | head -1)
[ -n "$LIB" ] || { echo "libtgui static library not found under build-fuzz/lib" >&2; exit 1; }

# 2) Harnesses: libFuzzer binary + standalone reproducer for each.
mkdir -p build-fuzz/obj
HFLAGS=(-std=c++17 -DTGUI_STATIC -I"$SRC/include" -I"$SRC/mayhem/harnesses" -O1)
LIBS=("$LIB" -lSDL2_ttf -lSDL2 -lpthread -ldl)
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/obj/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/obj/standalone_main.o
for t in form theme deserialize widgetevents richtext image; do
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "${HFLAGS[@]}" -fsanitize=fuzzer-no-link -c "mayhem/harnesses/fuzz_$t.cpp" -o "build-fuzz/obj/fuzz_$t.o"
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build-fuzz/obj/fuzz_$t.o" build-fuzz/obj/lsan_off.o \
         "${LIBS[@]}" -o "$SRC/fuzz_$t"
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "build-fuzz/obj/fuzz_$t.o" build-fuzz/obj/standalone_main.o build-fuzz/obj/lsan_off.o \
         "${LIBS[@]}" -o "$SRC/fuzz_$t-standalone"
done

# 3) Upstream's test suite, normal flags (functional oracle for test.sh).
cmake -S . -B build-tests "${COMMON_CMAKE[@]}" -DTGUI_BUILD_TESTS=ON \
      -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS"
test -x build-tests/tests/tests
