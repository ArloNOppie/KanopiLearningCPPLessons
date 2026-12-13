# CMakeLists.txt -- today's P-2026-12-13 lesson:
#
#   try_format_real_text -- THE ORACLE, POINTED AT REAL TEXT.
#
# Dec 12's "Where we go next" item (61) asked:
#
#   "And the one that has been open since Nov 30, still open: the oracle
#    has never been pointed at real text.  Every cell measured in the arc
#    is synthetic.  Worth: pointing the oracle at actual prose, where
#    emoji, ZWJ sequences and combining marks occur in runs rather than
#    singly, and asking whether a table worth 12,397 synthetic cells is
#    worth a single column in real text.  Today's finding sharpens this:
#    the redundancy means 12,397 is not a worth at all -- it is one fact
#    read six times.  What real-text needs is not more contexts but
#    *different* ones."
#
#   The sweep is not re-run: the arc's synthetic corpus is SYNTHETIC, and
#   the point today is REAL PROSE -- 284 lines of Wikipedia plain-text
#   extracts, in which emoji, ZWJ sequences, regional indicator pairs and
#   combining marks occur in RUNS.  The corpus is embedded in the source
#   as a raw string literal, so the lesson needs no data files and builds
#   the same way every time.
#
#   Three things are measured against the same oracle (libc++ 21's own
#   idea of how wide a string is, recovered from the padding std::format
#   adds):
#
#     1. THE CROSS-CHECK: the arc's ONE rule against the linked stdlib,
#        line by line, in columns -- with the DIVERGENCE LOCATED, since
#        the arc's rule was fitted to libc++'s behaviour on synthetic
#        inputs and a rule that disagrees on real ones is overfitted;
#     2. THE WORTH: the arc's own restricted tables on real prose,
#        reported as a count of DISTINCT CODE POINTS with the marginal
#        (item 64's remedy), not as a cell count;
#     3. THE COUNTERFACTUAL, PER TABLE: each of the seven tables swapped
#        on its own and priced in real-text columns (item 65).
#
#   The oracle's field is WIDER than the arc's own 64-column helper,
#   because a line of prose is routinely wider than 64 columns and a
#   string already wider than the field gets no padding -- so the narrow
#   helper cannot recover a width at all.  The narrow helper is kept as a
#   cross-check on the oracle itself.
#
# WHERE THIS FITS IN THE ARC
# --------------------------
#   - Nov 22           the WIDTH TABLE.
#   - Nov 23           the PROPERTY TABLES.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE.
#   - Nov 30           THE BEHAVIOUR ORACLE.
#   - Dec 01           the ORDER DEFECT, FIXED.
#   - Dec 02           the Hangul table's five-code-point gap, closed.
#   - Dec 03           the SpacingMark table's 354-code-point gap, closed.
#   - Dec 04           THE CENSUS OF TABLES, in the other direction.
#   - Dec 05           THE WHOLE MODEL, measured as a whole.
#   - Dec 06           the TWO DIRECTIONS, separated.
#   - Dec 07           the EP TABLE'S GAP, closed.
#   - Dec 09           THE SEVENTH CONTEXT.
#   - Dec 10           THE WHOLE MODEL, IN EIGHT CONTEXTS.
#   - Dec 11           THE CODE POINTS, OVER EIGHT CONTEXTS.
#   - Dec 12           ARE THE EIGHT CONTEXTS INDEPENDENT?
#   - TODAY            THE ORACLE, POINTED AT REAL TEXT.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-13-real-text
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-13-real-text

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-13-real-text
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Apple Clang 21 / libc++ 21 requires -fexperimental-library for
# std::println and std::expected.  It is a libc++-only flag, so it is
# added for Clang only: the lesson is BUILT AND MEASURED under
# libstdc++ 15 too, and a flag g++ does not know would stop that.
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

add_executable(P-2026-12-13-real-text
               P-2026-12-13-real-text.cpp)
