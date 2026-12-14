# P-2026-12-14 — THE CONJUNCT, CUT AT THE ZWNJ

## Topic

Dec 13 pointed the oracle at 284 lines of real prose and found two lines
where the arc's rule and libc++ 21 disagreed — by one column each, both on
a Devanagari InCB=Consonant (U+0937 and U+0935). Dec 13's "Where we go
next" put the question plainly:

> "The two rule disagreements, closed. U+0937 and U+0935 are Devanagari
> conjuncts where the arc's GB9c handling and libc++ 21's own algorithm
> differ by one column. Worth: reading both algorithms side by side and
> asking which is right — the arc's GB9c consumes `Consonant
> [Extend|Linker]* Linker`, and libc++ 21 may be applying the Indic
> conjunct rule to a sequence the standard does not."

**Today's answer: the suspicion falls on the arc, not on libc++ 21.**

UAX #29's GB9c is:

```
\p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
\p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*   ×   \p{InCB=Consonant}
```

and the "Extend" in that left context is **InCB=Extend** — a *different*
set from the Grapheme_Cluster_Break property that is also called "Extend".
UAX #29 says so in the rule's own notation: one is `\p{InCB=Extend}`, the
other is plain `Extend`.

The two sets differ by **exactly one code point in the whole of Unicode**:

**U+200C ZERO WIDTH NON-JOINER** — GCB=Extend (so GB9 glues it to the
preceding cluster) but InCB=None (so it may **not** appear in GB9c's left
context).

A Devanagari conjunct written with a ZWNJ — "ka virama ZWNJ ssa" — is
therefore **two** clusters, not one. That is exactly the shape of the two
corpus lines, and exactly what libc++ 21 does.

## What was measured

1. **The oracle**, again: libc++ 21's own idea of how wide a string is,
   recovered from the padding `std::format` adds. Nothing else is trusted,
   and the oracle is never asked to judge a rule — only to report a column
   count.
2. **The sweep.** For every one of the 2,198 code points that carry
   GCB=Extend, the conjunct "ka virama X ssa" is built and **measured**.
   The measurement says, for every X, whether the conjunct survived. That
   is libc++ 21's rule, read off its own behaviour rather than off its
   source.
3. **The two rules, predicted.** The standard's rule and the arc's rule
   are each evaluated over the same 2,198 code points, from the tables the
   UCD publishes. Sweep and predictions are compared code point by code
   point.
4. **The real lines.** Dec 13's two offending lines are carried forward
   verbatim and re-measured, and the arc's column count is *derived* from
   the measured difference rather than assumed.
5. **The boundary itself**, from libc++ 21's own cluster breaker, where
   libc++'s internal header is reachable.

### A note on versions — the measurement's hidden dependency

The oracle is a *specific* standard library, and libc++ 21's Unicode
tables were generated from **Unicode 16.0.0**. The sweep is only
meaningful if the tables the lesson reasons with are the same tables the
oracle uses; otherwise the sweep measures the *version gap* instead of the
rule.

This is not hypothetical. A first run of the sweep against UCD "latest"
(18.0.0) reported **76** disagreements for the standard's rule — every one
of them a code point added to InCB=Extend in Unicode 17.0 or 18.0, which
libc++ 21 has never heard of. The lesson's tables are therefore pinned to
16.0.0, and the generator **asserts all four counts against libc++ 21's
own tables** (2198 / 2192 / 6 / |D|=1) so the header cannot drift:

```
  GCB=Extend   : 2198
  InCB=Extend  : 2192
  InCB=Linker  : 6
  D (GCB=Extend minus InCB=Extend u InCB=Linker): 1
      U+200C
  all four checks against libc++ 21's own tables: OK
```

## Important code

### The oracle, with a field wide enough for prose

```cpp
[[nodiscard]] std::size_t oracle_columns(std::string_view s) {
    constexpr std::size_t kField = 1024;
    const std::string out = std::format("{:>1024}", s);
    return kField - (out.size() - s.size());
}
```

### The two rules, as one predicate each

The whole lesson is the difference between these two lines:

```cpp
[[nodiscard]] bool allowed_in_context_standard(char32_t cp) {
    return is_incb_extend(cp) || is_incb_linker(cp);
}

[[nodiscard]] bool allowed_in_context_arc(char32_t cp) {
    return is_gcb_extend(cp) || is_incb_linker(cp);
}
```

The arc took the Grapheme_Cluster_Break property named "Extend" where the
standard's rule text names `\p{InCB=Extend}`.

### The conjunct, and what the measurement of it means

```cpp
[[nodiscard]] std::string conjunct_with(char32_t x) {
    return encode_utf8(kKa) + encode_utf8(kVirama) + encode_utf8(x) +
           encode_utf8(kSsa);
}
```

GB9 glues X to the preceding cluster — X is GCB=Extend, so there is never
a break *before* it. The only question the measurement can answer is
whether the conjunct survives **through** X, which is exactly what GB9c's
left context asks: may X appear in the run between the Linker and the
trailing Consonant?

- **survived** → one cluster → the oracle reports `w(ka)` = 1
- **cut** → two clusters → the oracle reports `w(ka) + w(ssa)` = 2

### Locating the conjunct in a real line

```cpp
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
```

## Observed output

```
=== P-2026-12-14 -- THE CONJUNCT, CUT AT THE ZWNJ ===

--- Section 1 -- the two tables, and the one code point between them ---
  GCB=Extend   (GraphemeBreakProperty) : 2198 code points
  InCB=Extend  (DerivedCoreProperties) : 2192 code points
  GCB=Extend but neither InCB=Extend nor InCB=Linker : 1
      U+200C
  InCB=Extend but not GCB=Extend                   : 1
      U+200D

--- Section 2 -- the sweep: every GCB=Extend code point, measured ---
  oracle width of U+0915 (ka) : 1
  oracle width of U+0937 (ssa): 1
  conjuncts measured              : 2198
  conjunct SURVIVED the oracle   : 2197
  conjunct CUT by the oracle      : 1
  the STANDARD's rule disagrees    : 0
  the ARC's rule disagrees         : 1
      U+200C

--- Section 3 -- the conjunct, with and without the ZWNJ ---
  ka virama ssa              : 1 columns  (conjunct intact)
  ka virama ZWNJ ssa         : 2 columns  (conjunct CUT)
  ka virama ZWJ ssa          : 1 columns  (conjunct intact)
  ka virama nukta ssa        : 1 columns  (conjunct intact)
  the arc's rule on ka virama ZWNJ ssa: conjunct SURVIVES (wrong)
  the standard's rule on the same string: conjunct is cut

--- Section 4 -- Dec 13's two real lines, re-measured ---
  line 1: 113 columns, 1 ZWNJ, conjunct regions 0 (standard) / 1 (arc)
      the rules part company at 1 place(s): U+0937
      the conjunct there: U+0915 U+094D U+200C U+0937
      the arc's column count would be 112 -- 1 column(s) short.
  line 2: 234 columns, 2 ZWNJ, conjunct regions 1 (standard) / 2 (arc)
      the rules part company at 1 place(s): U+0935
      the conjunct there: U+0924 U+094D U+200C U+0935
      the arc's column count would be 233 -- 1 column(s) short.
  TOTAL: the arc's rule is 2 column(s) short over the two lines.

--- Section 5 -- the boundary itself, from libc++ 21's own breaker ---
  libc++ cluster 0: starts at U+0915
  libc++ cluster 1: starts at U+0937
  libc++ splits "ka virama ZWNJ ssa" into 2 clusters.
  libc++ splits "ka virama ssa" into 1 cluster(s).

--- Section 6 -- what the sweep means, in one line ---
  UAX #29's GB9c left context:
    \p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
    \p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*   x   \p{InCB=Consonant}
  The 'Extend' in it is InCB=Extend.  The arc used the
  Grapheme_Cluster_Break 'Extend'.  They differ by one
  code point: U+200C.  libc++ 21 is right; the arc was wrong.

pass=25 fail=0
```

## The findings

**1. The two rules differ by exactly one code point, and the sweep finds
it by measurement.** Over all 2,198 GCB=Extend code points, the
standard's rule disagrees with libc++ 21's behaviour **zero** times. The
arc's rule disagrees **once** — on U+200C. Everything else about the
conjunct, including 2,197 code points of the Extend run, the Linker, and
the ZWJ, is agreed.

**2. libc++ 21 implements the standard; the arc did not.** libc++ 21's own
state machine (`__format/unicode.h`) consults the *InCB* table for GB9c's
left context, which is what UAX #29's rule text says. The arc consulted
the Grapheme_Cluster_Break Extend table. On U+200C the two answers differ,
and libc++'s is the one the standard specifies.

**3. The arc's error is exactly one column per line, on exactly the two
lines.** Re-measured on Dec 13's real text, the arc's rule produces 112
columns where libc++ 21 produces 113, and 233 where libc++ 21 produces
234. The total error is **2 columns over 284 lines** — precisely what
Dec 13 measured, now explained rather than merely observed.

**4. The offending code point is now identified, and it is a ZWNJ.** Both
divergences land on the conjunct "Consonant Linker ZWNJ Consonant":
U+0915 U+094D U+200C U+0937 and U+0924 U+094D U+200C U+0935. A ZWNJ in
that position is *precisely* what a ZWNJ is for — it exists to *prevent* a
conjunct. The arc's rule let it fail to.

**5. The version trap, and what it teaches.** The first sweep, against UCD
"latest", blamed the standard's rule on 76 code points. Every one was a
code point Unicode 17.0 or 18.0 added to InCB=Extend — code points
libc++ 21 does not have. The lesson was measuring the *version gap*, not
the rule. The tables are now pinned to 16.0.0 and asserted against
libc++ 21's own counts, so this particular false finding cannot recur.

## Verification performed

1. **Strict compile**, `-std=c++23 -fexperimental-library -Wall -Wextra
   -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`: clean,
   **zero warnings**.
2. **Sanitizer run**, `-fsanitize=address -fsanitize=undefined`: clean —
   **no AddressSanitizer report and no UBSan runtime error**, exit 0.
3. **Full program exit 0**, `pass=25 fail=0`. Every claim in the output
   above is asserted by the program, not asserted by this note.
4. **The tables are checked against the oracle's own tables**: the
   generator asserts GCB=Extend=2198, InCB=Extend=2192, InCB=Linker=6
   and |D|=1 — all four read directly out of libc++ 21's
   `__format/unicode.h` and `__format/indic_conjunct_break_table.h`.
5. **The boundary itself is confirmed independently** by libc++ 21's own
   cluster breaker (Section 5): it splits "ka virama ZWNJ ssa" into two
   clusters and keeps "ka virama ssa" as one.
6. **The corpus lines are byte-identical to Dec 13's**, and the program
   counts their ZWNJs at run time and fails if they are not where they
   are expected — so a mangled byte cannot pass silently.

## Where we go next

- **The arc's rule, repaired.** The fix is one predicate — GB9c's left
  context asks the InCB table, not the GCB table — but the arc's model
  has been carrying the wrong Extend set since November. Worth:
  changing it and re-running every measurement the arc has made, to see
  which of them move. Dec 13's negative SpacingMark worth and Dec 05's
  whole-model sweep are both candidates.
- **The negative SpacingMark worth, explained.** Still open from Dec 13.
  A table whose swap makes the model worse is either a compensating pair
  of errors or a genuine disagreement between libc++ 21's table and
  libc++ 21's behaviour. Worth: finding out which.
- **A bigger corpus.** 284 lines is a sample, not a population — and
  today showed that the sample contains exactly two instances of the
  thing being measured. Worth: a corpus large enough for the marginal
  to mean something.
- **The version trap, generalised.** Today's false finding came from
  reasoning with a Unicode version the oracle does not use. Worth: a
  standing check that every table the arc reasons with is the version
  the oracle's stdlib was built from, so "the version gap" stops being a
  class of finding the arc has to rediscover each time.
