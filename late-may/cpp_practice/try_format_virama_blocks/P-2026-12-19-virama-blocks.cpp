// P-2026-12-19-virama-blocks.cpp
//
// Closes Dec 18's "Where we go next" item (1) -- "The seven virama rows,
// one block at a time."
//
// THE ARC'S OWN EXTEND TABLE (carried forward verbatim from
// P-2026-12-18-the-363.cpp, is_cluster_extend()) answers GB9's "is this
// Extend?" with 15 hand-written rows.  Seven of them are a SINGLE code
// point -- one virama per Indic block:
//
//     U+094D Devanagari   U+09CD Bengali      U+0ACD Gujarati
//     U+0B4D Oriya        U+0C4D Telugu       U+0CCD Kannada
//     U+0D4D Malayalam
//
// Dec 18 measured the 363 under-claim intervals as a SHAPE and concluded
// the fix is neither "widen the rows to whole blocks" nor "enumerate the
// exceptions" -- it is the source's own table.  What Dec 18 left open is
// what those seven rows LEAVE BEHIND inside their own blocks: each block
// holds far more Extend code points than the one the arc claims.
//
// The question Dec 18 called unmeasured: is the rest of each block's
// Extend set an UNDER-CLAIM, or deliberate scope?
//
// THIS LESSON MEASURES IT, per block, against the SAME Unicode 16.0.0
// source the arc's oracle (libc++ 21) was generated from, and then asks
// the question that decides whether the under-claim is a DEFECT: which of
// the missing code points are InCB=Extend / InCB=Linker (GB9c's left
// context) rather than InCB=None.
//
// IT ALSO CHECKS THE PREMISE OF THE SEVEN ROWS.  The arc's rows exist to
// make GB9c's conjunct rule work, and GB9c needs \p{InCB=Linker} -- so
// each row is measured against the source's InCB=Linker set, and the
// arc's own restricted LINKER table (kIndicLinker) is measured against
// the same source.  One of the seven is not a source linker at all.
//
// Standard: C++23.
// Flags:    -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion
//           -Wsign-conversion   (strict build, zero warnings)
//           plus an ASan+UBSan build of the same source.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "P-2026-12-14-unicode-extend-sets.h"
#include "P-2026-12-18-unicode-blocks.h"

namespace {

// ---- the arc's own Extend table, 15 rows, carried forward ---------------
//
// Copied row for row from P-2026-12-18-the-363.cpp's is_cluster_extend().
// The global sweep in section 3 RE-MEASURES the arc's headline numbers
// (573 claimed / 1,674 under-claims / 49 over-claims / 363 intervals), so
// a copy that drifted would fail the run rather than quietly mislead.
struct ArcRow {
    char32_t lo;
    char32_t hi;
    const char* note;
};

constexpr ArcRow kArcExtendRows[] = {
    {0x0300u, 0x036Fu, "combining diacritics"},
    {0x1AB0u, 0x1AFFu, "combining ext. A"},
    {0x1DC0u, 0x1DFFu, "combining supplement"},
    {0x20D0u, 0x20F0u, "combining for symbols"},
    {0xFE00u, 0xFE0Fu, "variation selectors"},
    {0xFE20u, 0xFE2Fu, "combining half marks"},
    {0x1F3FBu, 0x1F3FFu, "emoji modifiers"},
    {0xE0100u, 0xE01EFu, "variation selectors supp."},
    {0x094Du, 0x094Du, "Devanagari virama"},
    {0x09CDu, 0x09CDu, "Bengali virama"},
    {0x0ACDu, 0x0ACDu, "Gujarati virama"},
    {0x0B4Du, 0x0B4Du, "Oriya virama"},
    {0x0C4Du, 0x0C4Du, "Telugu virama"},
    {0x0CCDu, 0x0CCDu, "Kannada virama"},
    {0x0D4Du, 0x0D4Du, "Malayalam virama"},
};

[[nodiscard]] constexpr bool arc_extend(char32_t cp) noexcept {
    for (const ArcRow& r : kArcExtendRows) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}

// ---- the arc's own restricted LINKER table, 13 rows, carried forward ----
//
// Copied row for row from P-2026-12-18-the-363.cpp's kIndicLinker.  This
// is the table GB9c consults for "is this a linker?"; the Extend table
// above is the one GB9 consults for "is this Extend?".  They are separate
// tables in the arc, and they are measured separately in section 4.
constexpr ArcRow kArcLinkerRows[] = {
    {0x094Du, 0x094Du, "Devanagari virama"},
    {0x09CDu, 0x09CDu, "Bengali virama"},
    {0x0ACDu, 0x0ACDu, "Gujarati virama"},
    {0x0B4Du, 0x0B4Du, "Oriya virama"},
    {0x0C4Du, 0x0C4Du, "Telugu virama"},
    {0x0CCDu, 0x0CCDu, "Kannada virama"},
    {0x0D3Bu, 0x0D3Bu, "Malayalam vertical bar virama"},
    {0x0D4Du, 0x0D4Du, "Malayalam virama"},
    {0x1B44u, 0x1B44u, "Balinese adeg adeg"},
    {0xA9C0u, 0xA9C0u, "Javanese pangkon"},
    {0x11A34u, 0x11A35u, "Zanabazar Square virama"},
    {0x11D44u, 0x11D45u, "Masaram Gondi virama"},
    {0x11D97u, 0x11D97u, "Gunjala Gondi virama"},
};

[[nodiscard]] constexpr bool arc_linker(char32_t cp) noexcept {
    for (const ArcRow& r : kArcLinkerRows) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}

// ---- the UCD 16.0.0 source sets (P-2026-12-14-unicode-extend-sets.h) ----

template <std::size_t N>
[[nodiscard]] constexpr bool range_has(const CodePointRange (&r)[N],
                                       char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < r[mid].lo) {
            hi = mid;
        } else if (cp > r[mid].hi) {
            lo = mid + 1;
        } else {
            return true;
        }
    }
    return false;
}

// The binary search above is only correct on a sorted, disjoint table.
// Check that rather than assume it.
template <std::size_t N>
[[nodiscard]] constexpr bool sorted_disjoint(const CodePointRange (&r)[N]) noexcept {
    if (N == 0) return true;
    if (r[0].lo > r[0].hi) return false;
    for (std::size_t i = 1; i < N; ++i) {
        if (r[i].lo > r[i].hi) return false;
        if (r[i].lo <= r[i - 1].hi) return false;
    }
    return true;
}

[[nodiscard]] constexpr bool src_gcb_extend(char32_t cp) noexcept {
    return range_has(kGcbExtend, cp);
}
[[nodiscard]] constexpr bool src_incb_extend(char32_t cp) noexcept {
    return range_has(kIncbExtend, cp);
}
[[nodiscard]] constexpr bool src_incb_linker(char32_t cp) noexcept {
    return range_has(kIncbLinker, cp);
}

[[nodiscard]] const UnicodeBlock* block_of(char32_t cp) noexcept {
    for (const UnicodeBlock& b : kUnicodeBlocks) {
        if (cp >= b.lo && cp <= b.hi) return &b;
    }
    return nullptr;
}

// ---- the seven virama rows and their blocks -----------------------------

struct Target {
    char32_t lo;
    char32_t hi;
    char32_t virama;
    const char* name;
};

constexpr Target kTargets[] = {
    {0x0900u, 0x097Fu, 0x094Du, "Devanagari"},
    {0x0980u, 0x09FFu, 0x09CDu, "Bengali"},
    {0x0A80u, 0x0AFFu, 0x0ACDu, "Gujarati"},
    {0x0B00u, 0x0B7Fu, 0x0B4Du, "Oriya"},
    {0x0C00u, 0x0C7Fu, 0x0C4Du, "Telugu"},
    {0x0C80u, 0x0CFFu, 0x0CCDu, "Kannada"},
    {0x0D00u, 0x0D7Fu, 0x0D4Du, "Malayalam"},
};

// ---- pass/fail harness --------------------------------------------------

int g_pass = 0;
int g_fail = 0;

void check(bool ok, const char* what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
    }
    std::printf("    [%s] %s\n", ok ? "PASS" : "FAIL", what);
}

template <class Pred>
void print_runs(char32_t lo, char32_t hi, Pred p, const char* label) {
    std::printf("      %-28s:", label);
    bool any = false;
    bool in_run = false;
    char32_t run_lo = 0;
    for (char32_t cp = lo; cp <= hi; ++cp) {
        const bool v = p(cp);
        if (v && !in_run) {
            in_run = true;
            run_lo = cp;
        } else if (!v && in_run) {
            in_run = false;
            any = true;
            std::printf(" U+%04X", static_cast<unsigned>(run_lo));
            if (cp - 1 != run_lo) {
                std::printf("..U+%04X", static_cast<unsigned>(cp - 1));
            }
        }
    }
    if (in_run) {
        any = true;
        std::printf(" U+%04X", static_cast<unsigned>(run_lo));
        if (hi != run_lo) std::printf("..U+%04X", static_cast<unsigned>(hi));
    }
    if (!any) std::printf(" (none)");
    std::printf("\n");
}

struct BlockStat {
    int extend_in_block = 0;
    int arc_in_block = 0;
    int missing = 0;
    int missing_intervals = 0;
    int missing_incb_extend = 0;
    int missing_incb_linker = 0;
    int missing_incb_none = 0;
    int linkers_in_block = 0;
    int linkers_arc_misses = 0;
};

}  // namespace

int main() {
    std::printf("P-2026-12-19 -- THE SEVEN VIRAMA ROWS, ONE BLOCK AT A TIME\n");
    std::printf("source: UCD 16.0.0 (P-2026-12-14-unicode-extend-sets.h)\n");
    std::printf("arc's own tables: 15 Extend rows + 13 Linker rows, carried from Dec 18\n\n");

    std::printf("section 1 -- the carried tables are usable as given\n");
    check(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    check(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    check(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    check(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    {
        bool ok = true;
        for (std::size_t i = 1; i < std::size(kUnicodeBlocks); ++i) {
            if (kUnicodeBlocks[i].lo <= kUnicodeBlocks[i - 1].hi) ok = false;
        }
        check(ok, "kUnicodeBlocks sorted + disjoint");
    }

    std::printf("\nsection 2 -- per block: what the seven rows leave behind\n");

    int total_missing = 0;
    int total_missing_intervals = 0;
    int total_linkers_missed = 0;
    int viramas_that_are_linkers = 0;
    int block_linkers_total = 0;

    for (const Target& t : kTargets) {
        std::printf("\n  == %s  U+%04X..U+%04X ==\n", t.name,
                    static_cast<unsigned>(t.lo), static_cast<unsigned>(t.hi));

        const UnicodeBlock* b = block_of(t.lo);
        check(b != nullptr && b->lo == t.lo && b->hi == t.hi &&
                  std::strcmp(b->name, t.name) == 0,
              "block matches UCD 16.0.0 Blocks.txt (lo, hi, name)");
        check(arc_extend(t.virama) && t.virama >= t.lo && t.virama <= t.hi,
              "arc's row is the block's virama, inside the block");
        check(src_gcb_extend(t.virama),
              "arc's virama is GCB=Extend in the source");
        if (src_incb_linker(t.virama)) {
            ++viramas_that_are_linkers;
            std::printf("      arc's virama U+%04X in source: InCB=Linker\n",
                        static_cast<unsigned>(t.virama));
        } else if (src_incb_extend(t.virama)) {
            std::printf("      arc's virama U+%04X in source: InCB=Extend, NOT Linker\n",
                        static_cast<unsigned>(t.virama));
        } else {
            std::printf("      arc's virama U+%04X in source: InCB=None, NOT Linker\n",
                        static_cast<unsigned>(t.virama));
        }

        BlockStat s;
        bool in_run = false;
        for (char32_t cp = t.lo; cp <= t.hi; ++cp) {
            const bool src = src_gcb_extend(cp);
            const bool arc = arc_extend(cp);
            if (src) ++s.extend_in_block;
            if (arc) ++s.arc_in_block;
            if (src && !arc) {
                ++s.missing;
                if (!in_run) ++s.missing_intervals;
                in_run = true;
                if (src_incb_extend(cp)) {
                    ++s.missing_incb_extend;
                } else if (src_incb_linker(cp)) {
                    ++s.missing_incb_linker;
                } else {
                    ++s.missing_incb_none;
                }
            } else {
                in_run = false;
            }
            if (src_incb_linker(cp)) {
                ++s.linkers_in_block;
                if (!arc) ++s.linkers_arc_misses;
            }
        }

        std::printf("      GCB=Extend in block (source): %d\n", s.extend_in_block);
        std::printf("      arc's own table claims      : %d\n", s.arc_in_block);
        std::printf("      missing (source && !arc)    : %d in %d intervals\n",
                    s.missing, s.missing_intervals);
        std::printf("        of those InCB=Extend      : %d\n", s.missing_incb_extend);
        std::printf("        of those InCB=Linker      : %d\n", s.missing_incb_linker);
        std::printf("        of those InCB=None        : %d\n", s.missing_incb_none);
        std::printf("      InCB=Linker in block        : %d\n", s.linkers_in_block);
        std::printf("        arc's Extend table MISSES : %d\n", s.linkers_arc_misses);

        print_runs(t.lo, t.hi,
                   [](char32_t cp) { return src_gcb_extend(cp) && !arc_extend(cp); },
                   "missing runs");
        print_runs(t.lo, t.hi,
                   [](char32_t cp) { return src_incb_linker(cp); },
                   "source linkers");
        print_runs(t.lo, t.hi,
                   [](char32_t cp) { return src_incb_linker(cp) && !arc_extend(cp); },
                   "linkers arc's Extend misses");

        check(s.arc_in_block == 1, "arc claims exactly one code point in the block");
        check(s.extend_in_block == s.arc_in_block + s.missing,
              "block accounting closes (extend = arc + missing)");

        total_missing += s.missing;
        total_missing_intervals += s.missing_intervals;
        total_linkers_missed += s.linkers_arc_misses;
        block_linkers_total += s.linkers_in_block;
    }

    std::printf("\n  totals over the seven blocks: missing=%d intervals=%d "
                "linkers-missed=%d\n",
                total_missing, total_missing_intervals, total_linkers_missed);
    check(viramas_that_are_linkers == 6,
          "exactly 6 of the 7 arc viramas are InCB=Linker in the source");
    check(block_linkers_total == 6,
          "the seven blocks hold 6 source linkers in total");
    check(total_linkers_missed == 0,
          "no source linker in the seven blocks is missed by the Extend table");

    std::printf("\nsection 3 -- the copy of the arc's Extend table is faithful\n");
    std::printf("    full sweep, U+0000..U+10FFFF\n");

    long src_n = 0;
    long arc_n = 0;
    long under_n = 0;
    long over_n = 0;
    long under_intervals = 0;
    long over_intervals = 0;
    bool under_run = false;
    bool over_run = false;
    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        const bool src = src_gcb_extend(cp);
        const bool arc = arc_extend(cp);
        if (src) ++src_n;
        if (arc) ++arc_n;
        if (src && !arc) {
            ++under_n;
            if (!under_run) ++under_intervals;
            under_run = true;
        } else {
            under_run = false;
        }
        if (arc && !src) {
            ++over_n;
            if (!over_run) ++over_intervals;
            over_run = true;
        } else {
            over_run = false;
        }
    }

    std::printf("    source GCB=Extend : %ld\n", src_n);
    std::printf("    arc's own table   : %ld\n", arc_n);
    std::printf("    under-claims      : %ld in %ld intervals\n", under_n,
                under_intervals);
    std::printf("    over-claims       : %ld in %ld intervals\n", over_n,
                over_intervals);
    print_runs(0x1A00u, 0x1BFFu,
               [](char32_t cp) { return arc_extend(cp) && !src_gcb_extend(cp); },
               "over-claim runs (U+1A00..1BFF)");

    check(src_n == 2198, "source Extend set is 2,198 code points (Dec 17/18)");
    check(arc_n == 573, "arc's own table is 573 code points (Dec 17/18)");
    check(under_n == 1674, "under-claims are 1,674 code points (Dec 17/18)");
    check(under_intervals == 363, "under-claims are 363 intervals (Dec 17/18)");
    check(over_n == 49, "over-claims are 49 code points (Dec 16)");

    std::printf("\nsection 4 -- the arc's own LINKER table against the source\n");
    {
        long src_linker_n = 0;
        long arc_linker_n = 0;
        long arc_linker_over = 0;
        long src_linker_arc_lacks = 0;
        for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
            const bool s = src_incb_linker(cp);
            const bool a = arc_linker(cp);
            if (s) ++src_linker_n;
            if (a) ++arc_linker_n;
            if (a && !s) ++arc_linker_over;
            if (s && !a) ++src_linker_arc_lacks;
        }
        std::printf("    source InCB=Linker total       : %ld\n", src_linker_n);
        std::printf("    arc's linker table claims     : %ld\n", arc_linker_n);
        std::printf("    arc linker over-claims        : %ld\n", arc_linker_over);
        std::printf("    source linkers the arc lacks  : %ld\n", src_linker_arc_lacks);
        print_runs(0u, 0x10FFFFu,
                   [](char32_t cp) { return src_incb_linker(cp); },
                   "source InCB=Linker runs");
        print_runs(0u, 0x10FFFFu,
                   [](char32_t cp) { return arc_linker(cp) && !src_incb_linker(cp); },
                   "arc linker over-claim runs");

        check(arc_linker_n == 15, "the arc's linker table claims 15 code points");
        check(arc_linker_over > 0, "the arc's linker table over-claims the source");
        check(arc_linker(0x0CCDu) && !src_incb_linker(0x0CCDu),
              "Kannada U+0CCD is in the arc's linker table but NOT InCB=Linker");
        check(arc_linker(0x094Du) && arc_linker(0x09CDu) && arc_linker(0x0ACDu) &&
                  arc_linker(0x0B4Du) && arc_linker(0x0C4Du) && arc_linker(0x0D4Du),
              "the arc's linker table claims all six source linkers");
    }

    std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
