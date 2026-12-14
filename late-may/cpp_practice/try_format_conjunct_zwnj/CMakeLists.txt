# CMakeLists.txt -- today's P-2026-12-14 lesson:
#
#   try_format_conjunct_zwnj -- THE CONJUNCT, CUT AT THE ZWNJ.
#
# Dec 13's "Where we go next" item (1) asked:
#
#   "The two rule disagreements, closed.  U+0937 and U+0935 are
#    Devanagari conjuncts where the arc's GB9c handling and libc++ 21's
#    own algorithm differ by one column.  Worth: reading both algorithms
#    side by side and asking which is right -- the arc's GB9c consumes
#    `Consonant [Extend|Linker]* Linker`, and libc++ 21 may be applying
#    the Indic conjunct rule to a sequence the standard does not."
#
#   Today's finding answers the "which is right" half:
#
#     UAX #29's GB9c left context is
#
#       \p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
#       \p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*
#
#     and the "Extend" in it is INCB=Extend -- a DIFFERENT set from
#     the Grapheme_Cluster_Break property named Extend.  The two sets
#     differ, and the difference is what the two corpus lines turn on:
#     U+200C (ZWNJ) is GCB=Extend but InCB=None.
#
#     libc++ 21 implements the STANDARD (its own state machine asks the
#     InCB table, not the GCB table).  The ARC's rule does not: it lets
#     any GCB Extend keep a conjunct alive, so it joins across a ZWNJ
#     that the standard says breaks the conjunct.  The arc is one column
#     SHORT on exactly the two lines that contain a ZWNJ.
#
#   The lesson measures this with the ORACLE only -- std::format's own
#   padding, recovered arithmetically -- so it stays portable and does
#   not reach into libc++'s internal headers.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-14-conjunct-zwnj
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-14-conjunct-zwnj

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-14-conjunct-zwnj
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

add_executable(P-2026-12-14-conjunct-zwnj
               P-2026-12-14-conjunct-zwnj.cpp)
