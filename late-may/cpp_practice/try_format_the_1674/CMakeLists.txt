# CMakeLists.txt -- today's P-2026-12-17 lesson:
#
#   try_format_the_1674 -- THE 1,674.
#
# Dec 16's "Where we go next" item (1) asked:
#
#   "The 1,674, not the 49. Today's 49 are an over-claim worth 147
#    columns on a battery; the 1,674 under-claims make the arc charge
#    too *much*, and they are 34x more code points. Worth: the same
#    battery, the same differential, run over the under-claims -- which
#    is where the arc's own tables are wrong in the direction that
#    costs columns on *ordinary* text, not only on text nobody writes."
#
#   Today's lesson MEASURES the 1,674 instead of asserting them:
#
#     - they are identified from TWO INDEPENDENT sources (libc++ 21's
#       own tables and the UCD's Unicode 16.0.0 sets), and the two
#       name the SAME set;
#     - their WORTH is measured against the oracle (libc++ 21's own
#       idea of how wide a string is, recovered from the padding
#       std::format adds) in the same three contexts Dec 16 used;
#     - the worth is a DIFFERENTIAL, not a claim: the new bit
#       `gb::own_plus_underclaim` gives the arc's own Extend table the
#       1,674, and with the bit ON the arc's own tables agree with the
#       oracle on every "a" + X and every conjunct cell -- so the
#       1,674 are shown to be the CAUSE;
#     - and the NAIVE repair (the corrected table answering BOTH the
#       Extend question and the InCB=Extend question) is measured too,
#       and is wrong about exactly ONE code point: U+200C, the ZWNJ.
#       Separating the two questions is what fixes it;
#     - the real corpus is measured too, so the 1,674 are priced on
#       text that was never in the arc's synthetic battery.
#
#   The oracle is never asked to judge a rule -- only to report a
#   column count.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-17-the-1674
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-17-the-1674

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-17-the-1674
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

add_executable(P-2026-12-17-the-1674
               P-2026-12-17-the-1674.cpp)
