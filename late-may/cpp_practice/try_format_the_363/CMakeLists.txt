# CMakeLists.txt -- today's P-2026-12-18 lesson:
#
#   try_format_the_363 -- THE SHAPE OF THE 363.
#
# Dec 17's "Where we go next" item (1) asked:
#
#   "The 363 intervals, one at a time. The 1,674 are 363 separate
#    intervals and only their COUNT was measured. The next thing worth
#    knowing is their SHAPE: which intervals are long (a whole script's
#    worth of combining marks -- e.g. the Devanagari and Arabic blocks)
#    and which are one code point (like U+200C). A histogram of the 363
#    would say whether the arc's own table is missing whole SCRIPTS or
#    just a scatter of stragglers -- which decides whether the right fix
#    is 'widen the table' or 'enumerate the exceptions'."
#
#   Today's lesson MEASURES the shape instead of asserting it:
#
#     - a HISTOGRAM of the 363 intervals by length, and the mass split
#       (how much of the 1,674 sits in the singletons);
#     - a BLOCK CENSUS of the 119 Unicode blocks the under-claims touch,
#       and for each whether the block may be WIDENED to legally -- a
#       block may be widened to only if EVERY code point in it is an
#       Extend, and only ONE of the 119 is;
#     - the arc's own 15 rows put through the SAME census, which shows
#       the arc's table WAS widened by block wherever that was legal,
#       and that the one illegal widening is exactly Dec 16's 49
#       over-claims;
#     - and a ROW COUNT: what "enumerate the exceptions" would cost,
#       against what the source's own table costs.
#
#   The oracle is not asked anything: this is a census of tables.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-18-the-363
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-18-the-363

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-18-the-363
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Apple Clang 21 / libc++ 21 requires -fexperimental-library for
# std::format's width estimation on non-ASCII strings.  It is a
# libc++-only flag, so it is added for Clang only.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-fexperimental-library)
    add_link_options(-fexperimental-library)
endif()

# Optional strict-warning mode toggle.
option(ENABLE_STRICT_WARNINGS
       "Enable -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion"
       OFF)
if(ENABLE_STRICT_WARNINGS)
    add_compile_options(
        -Wall -Wextra -Wpedantic -Werror
        -Wshadow -Wconversion -Wsign-conversion)
endif()

# Optional ASan/UBSan mode toggle.
option(ENABLE_ASAN
       "Enable -fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer"
       OFF)
if(ENABLE_ASAN)
    add_compile_options(
        -fsanitize=address -fsanitize=undefined
        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address -fsanitize=undefined)
endif()

add_executable(P-2026-12-18-the-363
               P-2026-12-18-the-363.cpp)
