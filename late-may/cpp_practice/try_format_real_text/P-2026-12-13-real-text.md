# P-2026-12-13 — THE ORACLE, POINTED AT REAL TEXT

**Lesson file:** `P-2026-12-13-real-text.cpp`
**Directory:** `late-may/cpp_practice/try_format_real_text/`
**Standard:** C++23 (`-std=c++23`, with `-fexperimental-library` on Apple Clang)
**Compiler flags:** `-Wall -Wextra -Wpedantic` (zero warnings), plus a sanitizer build

## Topic

Closes Dec 12's "Where we go next" item (61):

> "And the one that has been open since Nov 30, still open: the oracle has
> never been pointed at real text. Every cell measured in the arc is
> synthetic. Worth: pointing the oracle at actual prose, where emoji, ZWJ
> sequences and combining marks occur in runs rather than singly, and asking
> whether a table worth 12,397 synthetic cells is worth a single column in
> real text. … What real-text needs is not more contexts but *different*
> ones."

The arc's oracle is **libc++ 21's own idea of how wide a string is**,
recovered from the padding `std::format` adds:

```cpp
const std::string out = std::format("{:>64}", s);
return 64 - (out.size() - s.size());
```

Every measurement the arc has ever made used **synthetic** inputs: one code
point at a time, in a context built to expose it. Today's corpus is the
opposite — **284 lines of real prose**, in which emoji, ZWJ sequences,
regional indicator pairs, combining marks and wide characters occur in
*runs*.

The corpus is Wikipedia's plain-text extracts (the MediaWiki API's
`explaintext` mode), fetched 2026-12-13. Every line is a sentence that
occurs in an article.

## What was measured

Three things, all against the same oracle, on the same corpus:

1. **The cross-check.** The arc's ONE rule (`gb::all`) against the linked
   stdlib, line by line, in columns. The arc's rule was fitted to libc++'s
   behaviour on *synthetic* inputs; a rule that reproduces libc++ on
   synthetic inputs and disagrees on real ones has been **overfitted**.
2. **The arc's own tables, on real text.** The arc's own *restricted* tables
   measured against the same oracle, with the worth reported the way item
   (64) demands — as a **count of distinct code points discovered**, with the
   marginal, not as a cell count.
3. **The per-table counterfactual.** Item (65) asks for the counterfactual
   for *every* table in the mask. Here each of the seven tables is swapped
   from the arc's own to libc++ 21's, one at a time, and each swap is priced
   in **real-text columns**.

## Important code

### The oracle, with a field wide enough for prose

The arc's own helper pads to **64 columns**, which is right for the arc's
synthetic corpus and *wrong* for real prose: a line of prose is routinely
wider than 64 columns, and a string already wider than the field gets **no
padding**, so the width cannot be recovered. Today's oracle uses a
1024-column field:

```cpp
[[nodiscard]] std::size_t oracle_width(std::string_view s) {
    constexpr std::size_t kField = 1024;
    const std::string out = std::format("{:>1024}", s);
    return kField - (out.size() - s.size());
}
```

The narrow helper is kept as a **cross-check on the oracle itself**: on
every line that fits inside 64 columns, the two helpers must agree. They
did, on **50 / 50** lines — so the oracle's *semantics* are unchanged; only
the field is wider.

### Locating the divergence

A disagreement is not a number, it is a place. Today's lesson walks the
prefixes of a line at code point boundaries and finds the first prefix
whose two column counts differ — which *is* the offending code point:

```cpp
[[nodiscard]] std::size_t first_divergence(std::string_view line,
                                           std::uint64_t mask) {
    std::size_t i = 0;
    std::size_t prev = 0;
    for (;;) {
        const std::string_view prefix = line.substr(0, i);
        if (count_columns(prefix, mask) != oracle_width(prefix)) return prev;
        if (i == line.size()) return line.size();
        prev = i;
        const Utf8CodePoint cp = decode_utf8(line.substr(i));
        if (cp.length == 0) return line.size();
        i += cp.length;
    }
}
```

### The masks

```cpp
inline constexpr std::uint64_t kLive       = gb::all;                    // libc++'s tables
inline constexpr std::uint64_t kOwn        = gb::all & ~gb::props_full &
                                            ~gb::spacing_mark_full &
                                            ~gb::width_full;              // the arc's own
inline constexpr std::uint64_t kOwnClosed  = kOwn | gb::ep_closed;        // + Dec 07's EP closure
```

`gb::full_ep`, `gb::full_prepend`, `gb::full_extend`, `gb::full_consonant`,
`gb::full_linker`, `gb::spacing_mark_full` and `gb::width_full` are the
seven per-table swap bits.

## Observed output

```
=== Section 39 -- the real-text corpus ===
  the corpus: 284 lines of real prose
  source: Wikipedia plain-text extracts (explaintext), fetched 2026-12-13

  LINES
    total                 284
    with non-ASCII        247  (87.0%)
    widest line           276 columns

  LINES CARRYING
    ZWJ                   1
    a regional indicator  3
    an Extend code point  32
    a wide code point     88
    an EP code point      18

  CODE POINTS
    total                 48701
    wide                  495
    Extend                110
    SpacingMark           18
    Extended_Pictographic 28
    regional indicator    24

=== Section 40 -- the cross-check: the live rule on real text ===
  the live rule (gb::all) against the linked stdlib:
    lines agreeing        282 / 284  (99.30%)
    lines disagreeing     2
    columns of error      2
    net column error      -2  (model - stdlib)

  the oracle itself: the arc's 64-column helper agrees with the 1024-column one on 50 / 50 lines

  the disagreeing lines:
     -1 cols  model=112 stdlib=113  at U+0937 (InCB=Consonant)  ष can represent kṣa.
     -1 cols  model=233 stdlib=234  at U+0935 (InCB=Consonant)  व t-va → त्व tva, ण्‌

  the live rule consults libc++ 21's TABLES on both sides of this comparison, so every
  disagreement above is a difference in the RULE -- the arc's rule and libc++ 21's own
  algorithm, on text the arc's synthetic contexts never contained.

=== Section 41 -- the arc's own tables, on real text ===
  measured against the same oracle, on real prose:
    model                         lines    columns
    the live rule (libc++'s tables)        2          2
    the arc's own tables             11         55
    the arc's own, EP closed         11         55

  so the arc's own restricted tables are worth 55 columns on 11 of 284 lines of real prose
  -- against 12,397 synthetic cells
  and Dec 07's EP closure is worth 0 columns of that

  the disagreeing lines, blamed:
    a TABLE the arc's own gets wrong   11 lines
    the RULE itself                     0 lines
    distinct code points blamed         22

  the marginal -- code points, and the disagreeing lines they appear in:
    U+093C     3 lines  blamed on Extend
    U+0942     2 lines  blamed on Extend
    U+0947     2 lines  blamed on Extend
    U+200C     2 lines  blamed on Extend
    U+0941     1 lines  blamed on Extend
    U+0943     1 lines  blamed on Extend
    U+0951     1 lines  blamed on Extend
    U+0952     1 lines  blamed on Extend
    U+25CC     1 lines  blamed on Extended_Pictographic
    U+E0061     1 lines  blamed on Extend
    U+E0062     1 lines  blamed on Extend
    ...

=== Section 42 -- the counterfactual, per table, on real text ===
  the arc's own tables, and each swap, priced on real prose:
    table swapped             lines    columns      worth
    (none: the arc's own)        11         55          -
    Extended_Pictographic        11         55          0 cols, +0 lines
    Prepend                      11         55          0 cols, +0 lines
    Extend                        2          2         53 cols, +9 lines
    InCB=Consonant               11         55          0 cols, +0 lines
    InCB=Linker                  11         55          0 cols, +0 lines
    SpacingMark                  13         59         -4 cols, -2 lines
    width                        11         55          0 cols, +0 lines

  tables worth NOTHING on real prose: 6 of 7
  the sum of the per-table worths: 53 columns

  swapping every table: 2 lines, 2 columns
  the live rule, for comparison: 2 lines, 2 columns

=== summary ===
  pass=818  fail=0
```

## The findings

**1. The live rule is not overfitted to its synthetic corpus — but it is
not perfect either.** It agrees with libc++ 21 on **282 of 284** lines of
real prose (99.30%), for a total of **2 columns** of error. The two
disagreements are both **1 column short**, and both land on a **Devanagari
InCB=Consonant** (U+0937, U+0935). Because the live rule consults libc++'s
*own* tables on both sides of the comparison, these two are differences in
the **rule**, not the tables — the arc's GB9c handling and libc++ 21's own
algorithm part company on a conjunct the arc's synthetic contexts never
contained. The arc had been measuring tables; the rule was the thing
underneath them.

**2. The 12,397 synthetic cells are worth 55 columns of real prose — on 11
of 284 lines, and it is 22 distinct code points, not 12,397.** This is
item (64)'s remedy applied to real text: the worth is a *count of distinct
code points discovered*, with the marginal, and the marginal is tiny.
U+093C (DEVANAGARI SIGN NUKTA) appears in 3 disagreeing lines, U+0942 and
U+0947 and U+200C in 2 each, the rest in 1 each. The arc's own Extend table
is wrong about Devanagari matras — code points that occur in real prose in
*runs*, which is exactly what the synthetic contexts could not show.

**3. Dec 07's EP closure is worth 0 columns of that.** Swapping the EP
table changes nothing on real prose (11 lines, 55 columns, before and
after). U+25CC (DOTTED CIRCLE) is the one code point blamed on EP, and it
appears in a single line.

**4. Six of the seven tables are worth nothing on real prose, and one is
worth negative.** Only the **Extend** table has a real-text worth (53
columns, +9 lines). The **SpacingMark** swap is worth **−4 columns**: making
the model *worse*. That is a fact the measurement reports rather than
explains — the arc's own restricted SpacingMark table happens to agree with
libc++ 21's *behaviour* on these lines better than libc++ 21's own full
SpacingMark table does through the arc's rule. The cause is not yet
established, and saying so is the honest form of the finding.

The sum of the per-table worths (53 columns) is less than the total (55),
because the SpacingMark worth is negative.

**5. Swapping every table lands exactly on the live rule** — 2 lines, 2
columns — which is the standing cross-check: the two models are the same
model written twice.

## Verification performed

1. **Strict compile**, `-std=c++23 -fexperimental-library -Wall -Wextra
   -Wpedantic`: clean, **zero warnings** (including `-Wignored-attributes`
   on the `[[nodiscard]]` that was removed from the corpus constant).
2. **Sanitizer run**, `-fsanitize=address,undefined -g`: clean — **no
   AddressSanitizer report and no UBSan runtime error**, exit 0.
3. **Full program exit 0**, `pass=818 fail=0`. Every measurement the arc
   made before today is re-measured in the carried-forward sections and
   still passes.
4. **The oracle cross-checks itself**: the arc's 64-column helper and
   today's 1024-column helper agree on 50 / 50 lines that fit inside 64
   columns.
5. **The all-swaps mask lands on the live rule** (2 lines, 2 columns),
   checked as a `c.expect_eq`.

## Where we go next

- **The two rule disagreements, closed.** U+0937 and U+0935 are Devanagari
  conjuncts where the arc's GB9c handling and libc++ 21's own algorithm
  differ by one column. Worth: reading both algorithms side by side and
  asking which is right — the arc's GB9c consumes `Consonant [Extend|
  Linker]* Linker`, and libc++ 21 may be applying the Indic conjunct rule to
  a sequence the standard does not.
- **The negative SpacingMark worth, explained.** A table whose swap makes
  the model worse is either a compensating pair of errors or a genuine
  disagreement between libc++ 21's table and libc++ 21's behaviour. Worth:
  finding out which, since the arc's rule claims to model the linked stdlib.
- **A bigger corpus.** 284 lines is a sample, not a population. Worth:
  measuring the same three things over a corpus large enough for the
  marginal to be meaningful — and the marginal is the measurement that
  matters now, not the total.
- **The corpus as a *distribution*.** The arc has been reporting totals.
  Item (64) asks for a count of distinct code points discovered and the
  marginal; today only the marginal was carried. Worth: reporting both, for
  every context, in one table.
- **Real text in the scripts that matter.** Today's corpus is prose; the
  arc's subject is `std::format`, and the text that reaches `std::format`
  is a *format string* plus arguments. Worth: pointing the oracle at
  format strings and at the strings users actually pass to them.
