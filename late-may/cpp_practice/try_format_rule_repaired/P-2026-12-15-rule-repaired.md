# P-2026-12-15 — THE ARC'S RULE, REPAIRED

**Lesson file:** `P-2026-12-15-rule-repaired.cpp`
**Directory:** `late-may/cpp_practice/try_format_rule_repaired/`
**Standard:** C++23 (`-std=c++23`, with `-fexperimental-library` on Apple Clang)
**Compiler flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` (zero warnings), plus a sanitizer build

## Topic

Closes Dec 14's "Where we go next" item (1):

> "The arc's rule, repaired. The fix is one predicate — GB9c's left
> context asks the InCB table, not the GCB table — but the arc's model
> has been carrying the wrong Extend set since November. Worth:
> changing it and re-running every measurement the arc has made, to see
> which of them move. Dec 13's negative SpacingMark worth and Dec 05's
> whole-model sweep are both candidates."

**Today's answer: the repair is one predicate, it moves exactly the
measurements it should, and it also closes Dec 13's second open
question — the negative SpacingMark worth — by naming the compensating
pair of errors that produced it.**

## The repair

UAX #29's GB9c left context is:

```
\p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
\p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*   ×   \p{InCB=Consonant}
```

The "Extend" in that rule is **InCB=Extend** — a different set from the
Grapheme_Cluster_Break property that is also called "Extend". The two
sets differ, and the difference is exactly one code point:

**U+200C ZERO WIDTH NON-JOINER** — GCB=Extend (so it joins the
preceding cluster) but InCB=None (so it may **not** appear in GB9c's
left context).

A Devanagari conjunct written with a ZWNJ — "ka virama ZWNJ ssa" — is
therefore **two** clusters, not one. That is exactly what libc++ 21
does.

The arc's rule consulted the GCB table, so the conjunct survived the
ZWNJ. A ZWNJ is precisely what a ZWNJ is *for*: it exists to break a
conjunct.

The repair is one predicate, carried by one new mask bit,
`gb::gb9c_incb` (the 41st). With the bit **OFF** the arc's old rule is
reproduced exactly, so the repair is *measured* against the oracle
rather than asserted; with the bit **ON** the conjunct's left context
asks the InCB table:

```cpp
// NEW TODAY (Dec 15): THE REPAIR.
//
// GB9c's LEFT CONTEXT is
//
//   \p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*
//   \p{InCB=Linker} [ \p{InCB=Extend} \p{InCB=Linker} ]*
//
// so the code points that may sit in that context are
// the INCB=Extend ones -- NOT the GCB=Extend ones.  The
// arc's rule consulted the GCB table here, so U+200C
// (the ZWNJ: GCB=Extend, InCB=None) was allowed to sit
// inside the context, and the conjunct SURVIVED it.
//
// With the bit ON, such a code point ENDS the conjunct's
// left context: the run the standard's rule needs is
// broken, so the next Consonant does not join.
//
// The ZWNJ still JOINS the preceding cluster -- GB9 is
// about the Grapheme_Cluster_Break property, and that is
// a different question.  What changes is only whether
// the conjunct forms.
if ((rules & gb::gb9c_incb) != 0u &&
    !incb_extend_is(cp.value, rules)) {
    cb_consonant = false;
    cb_linker = false;
}
```

The sixth property — InCB=Extend — had to be added, because the arc
never had it. It follows the same discipline as the other five: the
full table is libc++ 21's own, and the arc's own restricted table is
the arc's own Extend table (which is why the repair is a no-op under
the arc's own tables — Section 43 measures that too).

## What was measured

1. **Two independent sources, cross-checked.** libc++ 21's own tables
   (read out of the arc's own copies of them) and the UCD's Unicode
   16.0.0 sets (carried forward from Dec 14) agree on all four counts:
   GCB=Extend 2198, InCB=Extend 2192, InCB=Linker 6, and exactly **one**
   code point that is GCB=Extend and InCB=None — **U+200C**.
2. **The sweep.** Every one of the 2,198 GCB=Extend code points is
   built into the conjunct "ka virama X ssa" and measured against the
   oracle. The old rule disagrees with libc++ 21 on **exactly one** of
   them — U+200C — and the repaired rule disagrees on **none**.
3. **The corpus.** Dec 13's 284 lines of real prose, before and after.
4. **The counterfactual, again**, per table, before and after — because
   Dec 13's negative SpacingMark worth was a candidate explanation, and
   a rule repair is a candidate *explanation* for it.

The oracle is unchanged and unchanged in character: libc++ 21's own idea
of how wide a string is, recovered from the padding `std::format` adds.
It is never asked to judge a rule — only to report a column count.

## Important code

### The sixth property

```cpp
[[nodiscard]] constexpr bool incb_extend_is(char32_t cp,
                                             std::uint64_t rules) noexcept {
    if ((rules & (gb::props_full | gb::full_extend)) != 0u) {
        // libc++ 21's own table.
        return icb_property(cp) == IcbProp::extend;
    }
    // The arc's own table.
    return is_cluster_extend(cp);
}
```

### The compensating pair, and the test that distinguishes it

Dec 13 left the negative SpacingMark worth open with a two-way
question: "either a compensating pair of errors or a genuine
disagreement between libc++ 21's table and libc++ 21's behaviour."

The pair is found by asking each table about each code point, and the
claim is tested by swapping the two tables **together**:

```cpp
const auto [sp_lines, sp_cols] =
    measure(own_new | table_bit(Table::SpacingMark));
const auto [pair_lines, pair_cols] =
    measure(own_new | table_bit(Table::SpacingMark) |
                     table_bit(Table::Extend));
```

Swapping one table of a pair breaks it; swapping both fixes it. That
is the test, and it is decisive.

## Observed output

```
=== Section 43 -- the repair: GB9c's left context asks the INCB table ===
  the two sets, from TWO INDEPENDENT sources:
    set                         libc++ 21 UCD 16.0.0
    GCB=Extend                       2198       2198
    InCB=Extend                      2192       2192
    InCB=Linker                         6          6
    GCB=Extend, InCB=None               1          1
        U+200C
    the two sources agree on all four counts: yes
    the arc's OWN Extend table: code points that are
    neither InCB=Extend nor InCB=Linker: 49
    (so the repair is a NO-OP under the arc's own tables)

  the sweep: every GCB=Extend code point, built into the
  conjunct "ka virama X ssa", measured against the oracle:
    conjuncts measured                    : 2198
    the OLD rule disagrees with the oracle : 1
        U+200C
    the REPAIRED rule disagrees           : 0

  the conjunct, four ways:
    string                         oracle      old repaired
    ka virama ssa                       1        1        1
    ka virama ZWNJ ssa                  2        1        2
    ka virama ZWJ ssa                   1        1        1
    ka virama nukta ssa                 1        1        1

=== Section 44 -- the corpus, before and after the repair ===
  the real corpus, 284 lines of real prose:
    rule                        lines    columns
    the OLD rule                    2          2
    the REPAIRED rule               0          0

  the lines the old rule got wrong:
    model=112 stdlib=113  The virāma or halanta diacritic ् expresses the absence o...
    model=233 stdlib=234  24 out of the 36 consonants contain a vertical right stroke ...

  the counterfactual, per table, before and after the repair:
    table swapped             worth (old)    worth (new)
    (the arc's own)              11/55          11/55
    Extended_Pictographic               0              0
    Prepend                             0              0
    Extend                             53             55
    InCB=Consonant                      0              0
    InCB=Linker                         0              0
    SpacingMark                        -4             -4
    width                               0              0

  Dec 13's NEGATIVE SpacingMark worth:
    before the repair : -4 columns
    after  the repair : -4 columns
    it did NOT move -- so the rule repair is NOT its explanation

  where the NEGATIVE worth lives -- the lines whose verdict the
  SpacingMark swap CHANGES:
    before 236/236  after 238/236  at U+0902 (Extend)
    before 238/238  after 240/238  at U+0901 (Extend)
    lines whose verdict the swap changes: 2

  why the worth is NEGATIVE -- the compensating pair:
    the arc's own SpacingMark table over-claims 5 code point(s)
    the arc's own Extend table misses 1674 code point(s)
    wrong in BOTH directions -- the PAIR: 5 code point(s)
        U+0901  (the arc says SpacingMark and does not say Extend;
                libc++ 21 says Extend)
        U+0902  ...
    the arc's own tables            : 11 lines,  55 columns
    swapping SpacingMark ALONE      : 13 lines,  59 columns  (WORSE)
    swapping SpacingMark + Extend   :  0 lines,   0 columns  (the PAIR)
    -> the negative worth is a COMPENSATING PAIR of errors in the arc's own
       tables, not a disagreement between libc++ 21's table and libc++ 21's
       behaviour

=== summary ===
  pass=845  fail=0
```

## The findings

**1. The repair is one predicate, and it is the right one.** The arc's
rule and the standard's rule differ on exactly one code point, U+200C,
and one predicate change closes the difference: the conjunct's left
context asks the InCB table. The old rule disagrees with libc++ 21 on
**1 of 2,198** conjuncts; the repaired rule disagrees on **0 of 2,198**.

**2. The repair is measured, not asserted.** The bit `gb::gb9c_incb`
carries it, and with the bit off the arc's old rule is reproduced
exactly. Both rules are run over the same 2,198 conjuncts and compared
against the same oracle in the same program.

**3. The repair is worth 2 columns on Dec 13's real corpus, and it
takes the live rule from 2 disagreeing lines to zero.** Dec 13's
cross-check was 282/284 lines agreeing with 2 columns of error; the
repaired rule agrees on **284/284** with **0** columns of error. The
two lines that moved are the two ZWNJ lines Dec 13 and Dec 14
identified. Nothing else moved: the arc's own restricted tables are
still worth 55 columns on 11 lines, exactly as Dec 13 measured them.

**4. The repair is a no-op under the arc's own tables, and that is
measurable.** The arc's own Extend table contains 49 code points that
are neither InCB=Extend nor InCB=Linker (U+1ACF..U+1AFF), so under
those tables the repaired rule and the old rule are the same rule. The
repair only bites where the arc consults libc++ 21's tables — which is
where the live rule lives.

**5. Dec 13's negative SpacingMark worth did NOT move, so the rule
repair is not its explanation — and the lesson found what is.** It is a
**compensating pair of errors** in the arc's own tables, and the test
is decisive: swapping the SpacingMark table *alone* makes the model
worse (13 lines, 59 columns, against 11 lines and 55), while swapping
the SpacingMark table **and** the Extend table *together* makes it
perfect (0 lines, 0 columns). The pair is 5 code points — U+0901,
U+0902, U+09BE, U+0A81, U+0A82 — where the arc's own SpacingMark
table claims the code point *and* the arc's own Extend table does not,
while libc++ 21 says Extend. So the arc's own tables disagree with
libc++ 21's table and libc++ 21's behaviour in **opposite** directions
on the same code points, and swapping one table of such a pair breaks
it. It is **not** a disagreement between libc++ 21's table and
libc++ 21's behaviour.

## Verification performed

1. **Strict compile**, `-std=c++23 -fexperimental-library -Wall -Wextra
   -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`: clean,
   **zero warnings**.
2. **Sanitizer run**, `-fsanitize=address -fsanitize=undefined -g`:
   clean — **no AddressSanitizer report and no UBSan runtime error**,
   exit 0.
3. **Full program exit 0**, `pass=845 fail=0`. Every claim in the output
   above is asserted by the program, not asserted by this note.
4. **Two independent sources cross-checked**: libc++ 21's own tables and
   the UCD's Unicode 16.0.0 sets agree on all four counts, and the
   singleton difference is U+200C in both.
5. **The repair is a differential**: both the old rule and the repaired
   rule are run over the same 2,198 conjuncts in the same program
   against the same oracle.
6. **The compensating-pair claim is tested, not argued**: swapping one
   table of the pair is measured to be worse, and swapping both is
   measured to be better.
7. **Everything Dec 05 through Dec 14 measured is re-measured** in the
   carried-forward sections and still passes.

## Where we go next

- **The arc's own tables, re-measured as a set.** The negative
  SpacingMark worth is now explained as a compensating pair, which
  means the arc's own tables cannot be priced one at a time — the
  *arc's own* configuration is worth 55 columns, and each individual
  table's worth is worth nothing (or negative) because the tables
  compensate. Worth: reporting the counterfactual against the arc's own
  tables *as a set*, and reporting each table's worth against the set
  rather than against its neighbours.
- **The 49.** The arc's own Extend table contains 49 code points
  (U+1ACF..U+1AFF) that are neither InCB=Extend nor InCB=Linker. Under
  the arc's own tables the repair is a no-op *because* of them. Worth:
  measuring what those 49 are worth — they are the arc's own table
  being wrong in the same direction the rule was wrong.
- **The whole-model sweep (Dec 05's candidate).** Dec 14 named Dec 05's
  whole-model sweep as the other candidate for re-running under the
  repaired rule. Worth: it, since the rule changed under it.
- **A bigger corpus.** 284 lines is a sample, not a population — and
  the repair shows the marginal is where the truth lives: the 2 ZWNJ
  lines were 2 lines of 284 and 2 columns of 2.
