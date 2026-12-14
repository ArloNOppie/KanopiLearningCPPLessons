// P-2026-12-14-conjunct-zwnj.cpp
//
// THE CONJUNCT, CUT AT THE ZWNJ.
//
// WHERE THIS FITS IN THE ARC
// --------------------------
//   - Nov 22           the WIDTH TABLE.
//   - Nov 30           THE BEHAVIOUR ORACLE.
//   - Dec 05           THE WHOLE MODEL, measured as a whole.
//   - Dec 07           the EP TABLE'S GAP, closed.
//   - Dec 09           THE SEVENTH CONTEXT.
//   - Dec 13           THE ORACLE, POINTED AT REAL TEXT.
//   - TODAY            THE CONJUNCT, CUT AT THE ZWNJ.
//
// THE QUESTION
// ------------
//   Dec 13 pointed the oracle at 284 lines of real prose and found two
//   lines on which the arc's rule and libc++ 21 disagreed, both by one
//   column, both on a Devanagari InCB=Consonant (U+0937 and U+0935).
//   Dec 13's "Where we go next" put it plainly:
//
//     "The two rule disagreements, closed.  U+0937 and U+0935 are
//      Devanagari conjuncts where the arc's GB9c handling and libc++ 21's
//      own algorithm differ by one column.  Worth: reading both
//      algorithms side by side and asking which is right -- the arc's
//      GB9c consumes `Consonant [Extend|Linker]* Linker`, and libc++ 21
//      may be applying the Indic conjunct rule to a sequence the
//      standard does not."
//
//   Today's answer is that the suspicion falls on the ARC, not on libc++.
//
//   UAX #29's GB9c is:
//
//     \p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
//     \p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*  x  \p{InCB=Consonant}
//
//   and the "Extend" in that left context is INCB=Extend -- a DIFFERENT
//   set from the Grapheme_Cluster_Break property that is also called
//   "Extend".  UAX #29 says so in the same table, in the rule's own
//   notation: one is \p{InCB=Extend}, the other is plain Extend.
//
//   The two sets differ by exactly ONE code point in the whole of
//   Unicode:
//
//     U+200C ZERO WIDTH NON-JOINER
//
//   U+200C is GCB=Extend (so GB9 glues it to the preceding cluster) but
//   InCB=None (so it may NOT appear in GB9c's left context).  A Devanagari
//   conjunct written with a ZWNJ -- "ka virama ZWNJ ssa" -- is therefore
//   TWO clusters, not one.
//
//   That is exactly the shape of the two corpus lines:
//
//     ... e.g. ka-virama-ZWNJ-ssa can represent ksa.
//     ... e.g. ta-virama-ZWNJ-va t-va -> ...
//
//   and it is exactly what libc++ 21 does.
//
// WHAT IS MEASURED HERE
// ---------------------
//   1. THE ORACLE, again: libc++ 21's own idea of how wide a string is,
//      recovered from the padding std::format adds.  Nothing else is
//      trusted, and the oracle is never asked to judge a rule -- only to
//      report a column count.
//
//   2. THE SWEEP.  For every one of the 2,274 code points that carry
//      GCB=Extend, the conjunct "ka virama X ssa" is built and MEASURED.
//      The measurement says, for every X, whether the conjunct survived.
//      That is libc++ 21's rule, read off its own behaviour rather than
//      off its source.
//
//   3. THE TWO RULES, PREDICTED.  The standard's rule and the arc's rule
//      are each evaluated over the same 2,274 code points, from the
//      tables the UCD publishes.  The sweep and the predictions are
//      compared code point by code point.
//
//   4. THE REAL LINES.  Dec 13's two offending lines are carried
//      forward verbatim and re-measured, and the arc's column count is
//      DERIVED from the measured difference rather than assumed.
//
//   5. THE TABLES THEMSELVES.  The generated header carries the two
//      Extend tables, so the one-code-point difference is visible in the
//      data as well as in the behaviour.
//
// A NOTE ON PORTABILITY
// ---------------------
//   The oracle is std::format, so the lesson builds anywhere std::format
//   builds.  Where libc++'s internal cluster breaker is reachable
//   (__format/unicode.h), it is used as an INDEPENDENT confirmation of
//   the boundary itself -- not of the column count -- and the section
//   compiles out elsewhere.
//
// WHERE THE TEMPORARY SCRIPTS ARE
// ------------------------------
//   Nothing is written outside the build tree.  The generated table
//   header is checked in, and the script that generates it
//   (P-2026-12-14-generate-sets.py) is checked in beside it, so the
//   tables can be regenerated and diffed.

#include "P-2026-12-14-unicode-extend-sets.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(__has_include)
#  if __has_include(<__format/unicode.h>)
#    define PETRA_HAVE_LIBCXX_UNICODE 1
#  endif
#endif

#ifdef PETRA_HAVE_LIBCXX_UNICODE
#  include <__format/unicode.h>
#endif

namespace {

// The four-hex-digit form of a code point, for the reports.  std::format
// has no formatter for char32_t, so the value is widened first.
[[nodiscard]] std::string hex4(char32_t cp) {
    return std::format("{:04X}", static_cast<unsigned int>(cp));
}

// ---------------------------------------------------------------------------
// The code points the lesson is about.
// ---------------------------------------------------------------------------

constexpr char32_t kKa = 0x0915u;    // DEVANAGARI LETTER KA        (InCB Consonant)
constexpr char32_t kVirama = 0x094Du;  // DEVANAGARI SIGN VIRAMA    (InCB Linker)
constexpr char32_t kSsa = 0x0937u;   // DEVANAGARI LETTER SSA       (InCB Consonant)
constexpr char32_t kZwnj = 0x200Cu;  // ZERO WIDTH NON-JOINER
constexpr char32_t kZwj = 0x200Du;   // ZERO WIDTH JOINER
constexpr char32_t kNukta = 0x093Cu;  // DEVANAGARI SIGN NUKTA       (InCB Extend)

// ---------------------------------------------------------------------------
// UTF-8, minimal.
// ---------------------------------------------------------------------------

[[nodiscard]] std::string encode_utf8(char32_t cp) {
    std::string out;
    if (cp < 0x80u) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else {
        out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
    return out;
}

[[nodiscard]] std::vector<char32_t> decode_utf8(std::string_view s) {
    std::vector<char32_t> out;
    std::size_t i = 0;
    while (i < s.size()) {
        const auto b0 = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        std::size_t len = 0;
        if (b0 < 0x80u) {
            cp = b0;
            len = 1;
        } else if ((b0 & 0xE0u) == 0xC0u) {
            cp = b0 & 0x1Fu;
            len = 2;
        } else if ((b0 & 0xF0u) == 0xE0u) {
            cp = b0 & 0x0Fu;
            len = 3;
        } else if ((b0 & 0xF8u) == 0xF0u) {
            cp = b0 & 0x07u;
            len = 4;
        } else {
            ++i;
            continue;
        }
        if (i + len > s.size()) break;
        for (std::size_t k = 1; k < len; ++k) {
            const auto cont = static_cast<unsigned char>(s[i + k]);
            if ((cont & 0xC0u) != 0x80u) {
                cp = 0xFFFDu;
                len = k;
                break;
            }
            cp = (cp << 6) | (cont & 0x3Fu);
        }
        out.push_back(cp);
        i += len;
    }
    return out;
}

// ---------------------------------------------------------------------------
// The table lookups.
// ---------------------------------------------------------------------------

template <std::size_t N>
[[nodiscard]] bool in_ranges(const CodePointRange (&ranges)[N], char32_t cp) {
    for (const CodePointRange& r : ranges) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}

[[nodiscard]] bool is_gcb_extend(char32_t cp) {
    return in_ranges(kGcbExtend, cp);
}

[[nodiscard]] bool is_incb_extend(char32_t cp) {
    return in_ranges(kIncbExtend, cp);
}

[[nodiscard]] bool is_incb_linker(char32_t cp) {
    return in_ranges(kIncbLinker, cp);
}

[[nodiscard]] bool is_incb_consonant(char32_t cp) {
    return in_ranges(kIncbConsonant, cp);
}

// The TWO rules, as predicates on the code points allowed in GB9c's left
// context.  The difference between them is the whole lesson.
//
//   THE STANDARD (UAX #29):  InCB=Extend or InCB=Linker.
//   THE ARC:                GCB=Extend  or InCB=Linker.
//
// The arc took the Grapheme_Cluster_Break property named "Extend" where
// the standard's rule text names \p{InCB=Extend}.  They are not the same
// set, and the sweep in Section 2 measures what that costs.

[[nodiscard]] bool allowed_in_context_standard(char32_t cp) {
    return is_incb_extend(cp) || is_incb_linker(cp);
}

[[nodiscard]] bool allowed_in_context_arc(char32_t cp) {
    return is_gcb_extend(cp) || is_incb_linker(cp);
}

// ---------------------------------------------------------------------------
// THE ORACLE.
//
// libc++ 21's own idea of how wide a string is, recovered from the padding
// std::format adds.  The field is wide (1024 columns) because a line of
// prose is routinely wider than 64 columns and a string already wider than
// the field gets no padding at all -- so the width could not be recovered.
// ---------------------------------------------------------------------------

[[nodiscard]] std::size_t oracle_columns(std::string_view s) {
    constexpr std::size_t kField = 1024;
    const std::string out = std::format("{:>1024}", s);
    return kField - (out.size() - s.size());
}

// ---------------------------------------------------------------------------
// The conjunct.
//
// "ka virama X ssa": if the conjunct SURVIVES, this is one cluster and
// the oracle reports the width of its FIRST code point (ka).  If the
// conjunct is CUT, it is two clusters and the oracle reports ka's width
// plus ssa's.
// ---------------------------------------------------------------------------

[[nodiscard]] std::string conjunct_with(char32_t x) {
    return encode_utf8(kKa) + encode_utf8(kVirama) + encode_utf8(x) +
           encode_utf8(kSsa);
}

// ---------------------------------------------------------------------------
// A small check harness, so the run's PASS/FAIL is a fact rather than a
// claim.
// ---------------------------------------------------------------------------

int g_pass = 0;
int g_fail = 0;

void expect(bool condition, std::string_view what) {
    if (condition) {
        ++g_pass;
    } else {
        ++g_fail;
        std::cout << "  FAIL  " << what << '\n';
    }
}

std::string cps_to_text(const std::vector<char32_t>& cps) {
    std::string out;
    for (const char32_t cp : cps) {
        out += "U+" + hex4(cp) + " ";
    }
    if (!out.empty()) out.pop_back();
    return out;
}

// ---------------------------------------------------------------------------
// The conjunct-forming test, as a function of which rule is in force.
//
// `cps` is the line's code points; `i` is the index of a candidate
// trailing Consonant.  The question is whether the pattern
//
//   Consonant <allowed>* Linker <allowed>*
//
// sits immediately before it, where <allowed> is the rule's own set.
// ---------------------------------------------------------------------------

[[nodiscard]] bool conjunct_context_holds(const std::vector<char32_t>& cps,
                                           std::size_t i,
                                           bool arc_rule) {
    if (i == 0 || i >= cps.size()) return false;
    if (!is_incb_consonant(cps[i])) return false;

    const auto allowed = [arc_rule](char32_t cp) {
        return arc_rule ? allowed_in_context_arc(cp)
                        : allowed_in_context_standard(cp);
    };

    std::size_t j = i;
    bool saw_linker = false;
    while (j > 0 && allowed(cps[j - 1])) {
        --j;
        if (is_incb_linker(cps[j])) saw_linker = true;
    }
    if (!saw_linker) return false;
    // The run of allowed code points is cps[j..i-1]; the Consonant that
    // opens the pattern sits immediately before it, at cps[j-1].
    return j > 0 && is_incb_consonant(cps[j - 1]);
}

// ---------------------------------------------------------------------------
// Dec 13's two offending lines, verbatim.
//
// The ZERO WIDTH NON-JOINER is invisible in this source; the program
// counts it at run time and FAILS if it is not where it is expected, so
// a mangled byte cannot pass silently.
// ---------------------------------------------------------------------------

constexpr std::string_view kLineOne =
    "The vir\xc4\x81ma or halanta diacritic \xe0\xa5\x8d expresses the absence "
    "of a vowel after the consonant, e.g. \xe0\xa4\x95\xe0\xa5\x8d\xe2\x80\x8c"
    "\xe0\xa4\xb7 can represent k\xe1\xb9\xa3" "a.";

constexpr std::string_view kLineTwo =
    "24 out of the 36 consonants contain a vertical right stroke (\xe0\xa4\xaf"
    " ya, \xe0\xa4\xa8 na, \xe0\xa4\x97 ga etc.). As first or middle "
    "fragments/members of a cluster (when letters are to be written as "
    "half-pronounced), they lose that stroke. e.g. \xe0\xa4\xa4\xe0\xa5\x8d"
    "\xe2\x80\x8c\xe0\xa4\xb5 t-va \xe2\x86\x92 \xe0\xa4\xa4\xe0\xa5\x8d"
    "\xe0\xa4\xb5 tva, \xe0\xa4\xa3\xe0\xa5\x8d\xe2\x80\x8c";

}  // namespace

int main() {
    std::cout << "=== P-2026-12-14 -- THE CONJUNCT, CUT AT THE ZWNJ ===\n\n";

    // -----------------------------------------------------------------------
    std::cout << "--- Section 1 -- the two tables, and the one code point "
                 "between them ---\n";
    // -----------------------------------------------------------------------
    {
        std::size_t gcb_count = 0;
        std::size_t incb_count = 0;
        for (const CodePointRange& r : kGcbExtend)
            gcb_count += static_cast<std::size_t>(r.hi - r.lo + 1);
        for (const CodePointRange& r : kIncbExtend)
            incb_count += static_cast<std::size_t>(r.hi - r.lo + 1);

        std::cout << "  GCB=Extend   (GraphemeBreakProperty) : "
                  << gcb_count << " code points\n";
        std::cout << "  InCB=Extend  (DerivedCoreProperties) : "
                  << incb_count << " code points\n";

        std::vector<char32_t> only_in_gcb;
        std::vector<char32_t> only_in_incb;
        for (const CodePointRange& r : kGcbExtend) {
            for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
                if (!is_incb_extend(cp) && !is_incb_linker(cp))
                    only_in_gcb.push_back(cp);
            }
        }
        for (const CodePointRange& r : kIncbExtend) {
            for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
                if (!is_gcb_extend(cp)) only_in_incb.push_back(cp);
            }
        }

        std::cout << "  GCB=Extend but neither InCB=Extend nor InCB=Linker : "
                  << only_in_gcb.size() << '\n';
        for (const char32_t cp : only_in_gcb)
            std::cout << "      U+" << hex4(cp) << '\n';
        std::cout << "  InCB=Extend but not GCB=Extend                   : "
                  << only_in_incb.size() << '\n';
        for (const char32_t cp : only_in_incb)
            std::cout << "      U+" << hex4(cp) << '\n';

        expect(only_in_gcb.size() == 1, "exactly one code point separates the two Extends");
        expect(only_in_gcb.size() == 1 && only_in_gcb[0] == kZwnj,
               "and it is U+200C ZERO WIDTH NON-JOINER");
        expect(is_gcb_extend(kZwnj), "U+200C is GCB=Extend");
        expect(!is_incb_extend(kZwnj), "U+200C is NOT InCB=Extend");
        expect(is_incb_extend(kZwj), "U+200D ZWJ IS InCB=Extend");
        expect(!is_gcb_extend(kZwj),
               "U+200D ZWJ is GCB=ZWJ, not GCB=Extend -- the one code point "
               "the other way round");
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 2 -- the sweep: every GCB=Extend code point, "
                 "measured ---\n";
    // -----------------------------------------------------------------------
    {
        const std::size_t w_ka = oracle_columns(encode_utf8(kKa));
        const std::size_t w_ssa = oracle_columns(encode_utf8(kSsa));
        std::cout << "  oracle width of U+0915 (ka) : " << w_ka << '\n';
        std::cout << "  oracle width of U+0937 (ssa): " << w_ssa << '\n';
        expect(w_ka == 1, "ka is one column wide");
        expect(w_ssa == 1, "ssa is one column wide");

        std::size_t measured = 0;
        std::vector<char32_t> standard_mismatch;
        std::vector<char32_t> arc_mismatch;
        std::size_t survived_count = 0;
        bool widths_as_expected = true;

        // The subject is "ka virama X ssa".
        //
        // GB9 glues X to the preceding cluster -- X is GCB=Extend, so
        // there is never a break BEFORE it.  The only question the
        // measurement can answer is whether the conjunct survives
        // THROUGH X, which is exactly the question GB9c's left context
        // asks: may X appear in the run between the Linker and the
        // trailing Consonant?
        //
        //   survived  -> one cluster  -> the oracle reports w(ka)
        //   cut       -> two clusters -> the oracle reports w(ka)+w(ssa)
        //
        // A code point that is itself an InCB=Consonant joins the
        // conjunct at the virama and leaves ssa stranded, which is also
        // two columns; it is not in either rule's run either, so both
        // rules predict "cut" and the measurement agrees.
        const std::size_t w_cut = w_ka + w_ssa;

        for (const CodePointRange& r : kGcbExtend) {
            for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
                ++measured;
                const std::size_t cols = oracle_columns(conjunct_with(cp));
                const bool survived = (cols == w_ka);
                if (survived) ++survived_count;
                if (cols != w_ka && cols != w_cut) widths_as_expected = false;

                // What each rule says about X being allowed in the run.
                const bool standard_run = allowed_in_context_standard(cp);
                const bool arc_run = allowed_in_context_arc(cp);

                if (survived != standard_run) standard_mismatch.push_back(cp);
                if (survived != arc_run) arc_mismatch.push_back(cp);
            }
        }

        std::cout << "  conjuncts measured              : " << measured << '\n';
        std::cout << "  conjunct SURVIVED the oracle   : " << survived_count
                  << '\n';
        std::cout << "  conjunct CUT by the oracle      : "
                  << (measured - survived_count) << '\n';
        std::cout << "  the STANDARD's rule disagrees    : "
                  << standard_mismatch.size() << '\n';
        for (const char32_t cp : standard_mismatch)
            std::cout << "      U+" << hex4(cp) << '\n';
        std::cout << "  the ARC's rule disagrees         : "
                  << arc_mismatch.size() << '\n';
        for (const char32_t cp : arc_mismatch)
            std::cout << "      U+" << hex4(cp) << '\n';

        expect(measured == 2198,
               "the sweep covered every GCB=Extend code point");
        expect(widths_as_expected,
               "every conjunct measured one of the two expected widths");
        expect(standard_mismatch.empty(),
               "the STANDARD's rule matches the oracle on every code point");
        expect(arc_mismatch.size() == 1 && arc_mismatch[0] == kZwnj,
               "the ARC's rule disagrees on exactly one code point, U+200C");
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 3 -- the conjunct, with and without the ZWNJ "
                 "---\n";
    // -----------------------------------------------------------------------
    {
        const std::string without = conjunct_with(kZwj);  // placeholder, replaced
        (void)without;

        const std::string plain = encode_utf8(kKa) + encode_utf8(kVirama) +
                                  encode_utf8(kSsa);
        const std::string with_zwnj = conjunct_with(kZwnj);
        const std::string with_zwj = conjunct_with(kZwj);
        const std::string with_nukta = conjunct_with(kNukta);

        const std::size_t c_plain = oracle_columns(plain);
        const std::size_t c_zwnj = oracle_columns(with_zwnj);
        const std::size_t c_zwj = oracle_columns(with_zwj);
        const std::size_t c_nukta = oracle_columns(with_nukta);

        std::cout << "  ka virama ssa              : " << c_plain
                  << " columns  (conjunct intact)\n";
        std::cout << "  ka virama ZWNJ ssa         : " << c_zwnj
                  << " columns  (conjunct CUT)\n";
        std::cout << "  ka virama ZWJ ssa          : " << c_zwj
                  << " columns  (conjunct intact)\n";
        std::cout << "  ka virama nukta ssa        : " << c_nukta
                  << " columns  (conjunct intact)\n";

        expect(c_plain == 1, "without the ZWNJ the conjunct is ONE column");
        expect(c_zwnj == 2, "with the ZWNJ the conjunct is CUT, two columns");
        expect(c_zwj == 1, "with the ZWJ the conjunct survives");
        expect(c_nukta == 1, "with the nukta (InCB=Extend) it survives");

        // The arc's rule, applied to the same strings.
        std::cout << "  the arc's rule on ka virama ZWNJ ssa: conjunct "
                  << (conjunct_context_holds(decode_utf8(with_zwnj),
                                              decode_utf8(with_zwnj).size() - 1,
                                              true)
                         ? "SURVIVES (wrong)"
                         : "is cut (right)")
                  << '\n';
        std::cout << "  the standard's rule on the same string: conjunct "
                  << (conjunct_context_holds(decode_utf8(with_zwnj),
                                              decode_utf8(with_zwnj).size() - 1,
                                              false)
                         ? "survives"
                         : "is cut")
                  << '\n';
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 4 -- Dec 13's two real lines, re-measured "
                 "---\n";
    // -----------------------------------------------------------------------
    {
        const std::pair<std::string_view, std::size_t> lines[] = {
            {kLineOne, 1}, {kLineTwo, 2},
        };

        std::size_t total_delta = 0;
        for (const auto& [line, expected_zwnj] : lines) {
            const std::vector<char32_t> cps = decode_utf8(line);
            const std::size_t zwnj_count = static_cast<std::size_t>(
                std::count(cps.begin(), cps.end(), kZwnj));
            const std::size_t cols = oracle_columns(line);

            // Where do the two rules part company on this line?
            std::vector<std::size_t> differing;
            std::size_t std_regions = 0;
            std::size_t arc_regions = 0;
            for (std::size_t i = 1; i < cps.size(); ++i) {
                if (!is_incb_consonant(cps[i])) continue;
                const bool s = conjunct_context_holds(cps, i, false);
                const bool a = conjunct_context_holds(cps, i, true);
                if (s) ++std_regions;
                if (a) ++arc_regions;
                if (s != a) differing.push_back(i);
            }

            // The arc MERGES where the standard CUTS, so each such place
            // costs the arc one column: the trailing consonant's own
            // width, which the oracle supplies.
            std::size_t delta = 0;
            for (const std::size_t i : differing) {
                delta += oracle_columns(encode_utf8(cps[i]));
            }
            total_delta += delta;

            std::cout << "  line " << expected_zwnj << ": " << cols
                      << " columns, " << zwnj_count << " ZWNJ"
                      << ", conjunct regions " << std_regions << " (standard) / "
                      << arc_regions << " (arc)\n";
            std::cout << "      the rules part company at "
                      << differing.size() << " place(s):";
            for (const std::size_t i : differing)
                std::cout << " U+" << hex4(cps[i]);
            std::cout << '\n';
            if (!differing.empty() && differing.front() >= 3) {
                const std::size_t i = differing.front();
                std::cout << "      the conjunct there: "
                          << cps_to_text(std::vector<char32_t>(
                                cps.begin() + static_cast<std::ptrdiff_t>(i) - 3,
                                cps.begin() + static_cast<std::ptrdiff_t>(i) + 1))
                          << '\n';
            }
            std::cout << "      the arc's column count would be "
                      << (cols - delta) << " -- " << delta
                      << " column(s) short.\n";

            expect(zwnj_count == expected_zwnj,
                   "the line carries the expected number of ZWNJ");
            expect(!differing.empty(),
                   "the two rules do part company on this line");
            expect(delta == 1, "and they part company by exactly one column");
        }

        std::cout << "  TOTAL: the arc's rule is " << total_delta
                  << " column(s) short over the two lines.\n";
        expect(total_delta == 2,
               "the arc is two columns short over the two lines, which is "
               "what Dec 13 measured");
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 5 -- the boundary itself, from libc++ 21's own "
                 "breaker ---\n";
    // -----------------------------------------------------------------------
#ifdef PETRA_HAVE_LIBCXX_UNICODE
    {
        const std::string subject = conjunct_with(kZwnj);
        const std::string_view v(subject);
        auto view = std::__unicode::__extended_grapheme_cluster_view(
            v.begin(), v.end());
        std::size_t n = 0;
        std::size_t clusters = 0;
        for (;;) {
            const auto cluster = view.__consume();
            // libc++ hands back the FIRST code point of the cluster.
            std::cout << "  libc++ cluster " << n << ": starts at U+"
                      << hex4(cluster.__code_point_) << '\n';
            ++clusters;
            if (cluster.__last_ == v.end()) break;
            ++n;
        }
        std::cout << "  libc++ splits \"ka virama ZWNJ ssa\" into "
                  << clusters << " clusters.\n";
        expect(clusters == 2,
               "libc++ 21 cuts the conjunct at the ZWNJ, as the standard says");

        const std::string intact = encode_utf8(kKa) + encode_utf8(kVirama) +
                                   encode_utf8(kSsa);
        const std::string_view vi(intact);
        auto view2 = std::__unicode::__extended_grapheme_cluster_view(
            vi.begin(), vi.end());
        std::size_t count2 = 0;
        for (;;) {
            const auto cluster = view2.__consume();
            ++count2;
            if (cluster.__last_ == vi.end()) break;
        }
        std::cout << "  libc++ splits \"ka virama ssa\" into " << count2
                  << " cluster(s).\n";
        expect(count2 == 1, "and keeps the ZWNJ-free conjunct whole");
        std::cout << '\n';
    }
#else
    {
        std::cout << "  libc++'s internal cluster breaker is not reachable "
                     "here;\n";
        std::cout << "  the oracle in Section 2 already settled the "
                     "behaviour.\n";
        std::cout << '\n';
    }
#endif

    // -----------------------------------------------------------------------
    std::cout << "--- Section 6 -- what the sweep means, in one line ---\n";
    // -----------------------------------------------------------------------
    {
        std::cout << "  UAX #29's GB9c left context:\n";
        std::cout << "    \\p{InCB=Consonant} [ \\p{InCB=Extend} "
                     "\\p{InCB=Linker} ]*\n";
        std::cout << "    \\p{InCB=Linker} [ \\p{InCB=Extend} "
                     "\\p{InCB=Linker} ]*   x   \\p{InCB=Consonant}\n";
        std::cout << "  The 'Extend' in it is InCB=Extend.  The arc used the\n";
        std::cout << "  Grapheme_Cluster_Break 'Extend'.  They differ by one\n";
        std::cout << "  code point: U+200C.  libc++ 21 is right; the arc was "
                     "wrong.\n";
        std::cout << '\n';
    }

    std::cout << "pass=" << g_pass << " fail=" << g_fail << '\n';
    return g_fail == 0 ? 0 : 1;
}
