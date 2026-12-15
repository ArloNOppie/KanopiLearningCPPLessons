# CMakeLists.txt -- today's P-2026-12-15 lesson:
#
#   try_format_rule_repaired -- THE ARC'S RULE, REPAIRED.
#
# Dec 14's "Where we go next" item (1) asked:
#
#   "The arc's rule, repaired.  The fix is one predicate -- GB9c's left
#    context asks the InCB table, not the GCB table -- but the arc's
#    model has been carrying the wrong Extend set since November.
#    Worth: changing it and re-running every measurement the arc has
#    made, to see which of them move.  Dec 13's negative SpacingMark
#    worth and Dec 05's whole-model sweep are both candidates."
#
#   Today's finding answers the "changing it and re-running every
#   measurement" half:
#
#     UAX #29's GB9c left context is
#
#       \p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
#       \p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*
#
#     and the "Extend" in it is INCB=Extend -- a DIFFERENT set from the
#     Grapheme_Cluster_Break property that is also called "Extend".  The
#     arc consulted the GCB set, so U+200C (the ZWNJ) was allowed to
#     sit inside a conjunct's left context, and a conjunct SURVIVED a
#     ZWNJ -- which is precisely what a ZWNJ exists to prevent.
#
#     The repair is ONE predicate, carried by the mask bit
#     `gb::gb9c_incb`, and the lesson MEASURES it: with the bit OFF
#     the arc's old rule is reproduced exactly, so the repair is
#     compared with the ORACLE rather than asserted.
#
#   The lesson measures against the ORACLE only -- std::format's own
#   padding, recovered arithmetically -- so it stays portable and does
#   not reach into libc++'s internal headers.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-15-rule-repaired
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-15-rule-repaired

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-15-rule-repaired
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

add_executable(P-2026-12-15-rule-repaired
               P-2026-12-15-rule-repaired.cpp)
