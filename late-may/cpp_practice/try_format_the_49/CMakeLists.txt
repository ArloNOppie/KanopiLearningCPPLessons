# CMakeLists.txt -- today's P-2026-12-16 lesson:
#
#   try_format_the_49 -- THE 49.
#
# Dec 15's "Where we go next" item (2) asked:
#
#   "The 49. The arc's own Extend table contains 49 code points
#    (U+1ACF..U+1AFF) that are neither InCB=Extend nor InCB=Linker.
#    Under the arc's own tables the repair is a no-op *because* of
#    them. Worth: measuring what those 49 are worth -- they are the
#    arc's own table being wrong in the same direction the rule was
#    wrong."
#
#   Today's lesson MEASURES the 49 instead of asserting them:
#
#     - the 49 are identified from TWO INDEPENDENT sources (libc++ 21's
#       own tables and the UCD's Unicode 16.0.0 sets);
#     - their WORTH is measured against the oracle (libc++ 21's own
#       idea of how wide a string is, recovered from the padding
#       std::format adds) in two contexts;
#     - the worth is a DIFFERENTIAL, not a claim: the new bit
#       `gb::own_no_overclaim` removes the 49 from the arc's own
#       Extend table, and with the bit ON the arc's own tables agree
#       with the oracle on all 49 -- so the 49 are shown to be the
#       CAUSE of the disagreement;
#     - the real corpus is measured too, so the 49 are priced on text
#       that was never in the arc's synthetic battery.
#
#   The oracle is never asked to judge a rule -- only to report a
#   column count.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-16-the-49
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-16-the-49

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-16-the-49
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

add_executable(P-2026-12-16-the-49
               P-2026-12-16-the-49.cpp)
