# P-2026-12-19 — THE SEVEN VIRAMA ROWS, ONE BLOCK AT A TIME

**Lesson file:** `P-2026-12-19-virama-blocks.cpp`
**Directory:** `late-may/cpp_practice/try_format_virama_blocks/`
**Standard:** C++23 (`-std=c++23`)
**Compiler flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` (zero warnings), plus an ASan+UBSan build
**Carried forward:** `P-2026-12-14-unicode-extend-sets.h` (the UCD's Unicode 16.0.0 sets), `P-2026-12-18-unicode-blocks.h` (the UCD's Unicode 16.0.0 block boundaries), the arc's own 15-row Extend table (`is_cluster_extend`) and the arc's own 13-row linker table (`kIndicLinker`), both copied row for row out of `P-2026-12-18-the-363.cpp`
**New today:** `P-2026-12-19-virama-blocks.cpp` / `.md`

## Topic

Closes Dec 18's "Where we go next" item (1):

> "The seven virama rows, one block at a time. […] Worth measuring what
> those seven leave behind: the Devanagari block (U+0900..U+097F) holds 23
> Extend code points and the arc's table has ONE of them (U+094D) — 22
> missing; Bengali 11, Gujarati 18, Oriya 13, Telugu 16, Kannada 15,
> Malayalam 12. […] Whether the rest of each block's Extend set is
> under-claim or deliberate scope is not yet measured."

**Today's answer: it is under-claim, and it is not only GB9's.** The
seven rows leave **107 code points in 47 intervals** behind across the
seven blocks, and **every one of the 107 is `InCB=Extend`** — none is
`InCB=Linker`, none is `InCB=None`. So the gap is not merely "these
combining marks don't join the cluster"; it sits squarely inside GB9c's
left context (`\p{InCB=Consonant} [ \p{InCB=Extend} \p{InCB=Linker} ]*`),
which the arc's table answers with the *same* predicate.

**And the premise of the seven rows fails for one of them.** The rows
exist to make GB9c's conjunct rule fire, and GB9c needs
`\p{InCB=Linker}`. In the UCD's Unicode 16.0.0 set, **U+0CCD (Kannada
virama) is `InCB=Extend`, not `InCB=Linker`** — the Kannada block holds
**zero** source linkers. The arc's own linker table claims it anyway.

## Per-block: what the seven rows leave behind

| block | range | Extend in block (source) | arc claims | missing | intervals | of missing, `InCB=Extend` | source linkers in block |
|---|---|---|---|---|---|---|---|
| Devanagari | U+0900..U+097F | 23 | 1 | 22 | 6 | 22 | U+094D |
| Bengali | U+0980..U+09FF | 12 | 1 | 11 | 7 | 11 | U+09CD |
| Gujarati | U+0A80..U+0AFF | 19 | 1 | 18 | 6 | 18 | U+0ACD |
| Oriya | U+0B00..U+0B7F | 14 | 1 | 13 | 6 | 13 | U+0B4D |
| Telugu | U+0C00..U+0C7F | 17 | 1 | 16 | 8 | 16 | U+0C4D |
| Kannada | U+0C80..U+0CFF | 16 | 1 | 15 | 8 | 15 | **(none)** |
| Malayalam | U+0D00..U+0D7F | 13 | 1 | 12 | 6 | 12 | U+0D4D |
| **total** | | **114** | **7** | **107** | **47** | **107** | **6** |

This also settles an ambiguity in Dec 18's note. Dec 18 wrote "the
Devanagari block holds 23 Extend code points and the arc's table has ONE
of them (U+094D) — 22 missing; Bengali 11, Gujarati 18, Oriya 13, Telugu
16, Kannada 15, Malayalam 12". Today's measurement confirms those
seven trailing numbers are the **missing** counts (22/11/18/13/16/15/12 =
107), not the block totals; the block totals are 23/12/19/14/17/16/13 =
114.

The missing runs, block by block:

```
Devanagari  U+0900..U+0902 U+093A U+093C U+0941..U+0948 U+0951..U+0957 U+0962..U+0963
Bengali     U+0981 U+09BC U+09BE U+09C1..U+09C4 U+09D7 U+09E2..U+09E3 U+09FE
Gujarati    U+0A81..U+0A82 U+0ABC U+0AC1..U+0AC5 U+0AC7..U+0AC8 U+0AE2..U+0AE3 U+0AFA..U+0AFF
Oriya       U+0B01 U+0B3C U+0B3E..U+0B3F U+0B41..U+0B44 U+0B55..U+0B57 U+0B62..U+0B63
Telugu      U+0C00 U+0C04 U+0C3C U+0C3E..U+0C40 U+0C46..U+0C48 U+0C4A..U+0C4C U+0C55..U+0C56 U+0C62..U+0C63
Kannada     U+0C81 U+0CBC U+0CBF..U+0CC0 U+0CC2 U+0CC6..U+0CC8 U+0CCA..U+0CCC U+0CD5..U+0CD6 U+0CE2..U+0CE3
Malayalam   U+0D00..U+0D01 U+0D3B..U+0D3C U+0D3E U+0D41..U+0D44 U+0D57 U+0D62..U+0D63
```

Every one of these is an unassigned-looking slot to the arc's table but
a real combining mark to the source: the per-block breakdown reports
`InCB=Extend` = the full missing count, `InCB=Linker` = 0, `InCB=None` =
0, in all seven blocks.

## The Kannada row, and the arc's linker table

The arc has *two* tables here, and today measured both:

```
source InCB=Linker total       : 6
arc's linker table claims     : 15
arc linker over-claims        : 9
source linkers the arc lacks  : 0
  source InCB=Linker runs     : U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D
  arc linker over-claim runs  : U+0CCD U+0D3B U+1B44 U+A9C0 U+11A34..U+11A35 U+11D44..U+11D45 U+11D97
```

The source's `InCB=Linker` set is **six code points**, and the arc's
restricted linker table claims **15** — the six real ones plus **nine
over-claims**. Two of the nine sit inside today's seven blocks
(U+0CCD Kannada, U+0D3B Malayalam vertical bar virama); the other seven
are Balinese, Javanese, Zanabazar Square, Masaram Gondi and Gunjala
Gondi viramas, in scripts the arc's battery may never exercise. That
reachability question is *not* measured today.

This is a **new defect direction** for the arc: a third table, over-
claiming rather than under-claiming, and it is not one of the three Dec
18 listed. Dec 16 found the arc's Extend table over-claims 49 code
points from a later Unicode vintage; today's nine are the arc's *linker*
table claiming `InCB=Linker` for code points the source does not have as
linkers.

The Kannada row is the sharpest case, because the arc has it in **both**
tables and it is a linker in neither of the source's senses:

- as an Extend row it is correct — U+0CCD is `GCB=Extend`;
- as a Linker row it is an over-claim — U+0CCD is `InCB=Extend`, not
  `InCB=Linker`, and no Kannada code point is `InCB=Linker` at all.

So the arc's Kannada conjunct rule (consonant + virama + consonant) is
built on a linker the source does not recognise. Whether that is
harmless depends on whether the source's `InCB=Consonant` set even
contains Kannada consonants — **not measured today** (see next steps).

## Important code

The measurement is a binary search over the carried UCD tables plus a
per-block sweep. The search is only correct on a sorted, disjoint table,
so that is *checked*, not assumed:

```cpp
template <std::size_t N>
[[nodiscard]] constexpr bool range_has(const CodePointRange (&r)[N],
                                       char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < r[mid].lo)      { hi = mid; }
        else if (cp > r[mid].hi) { lo = mid + 1; }
        else                     { return true; }
    }
    return false;
}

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
```

The per-block accounting closes by construction, and the check states it
out loud so a bad edit cannot pass silently:

```cpp
check(s.arc_in_block == 1, "arc claims exactly one code point in the block");
check(s.extend_in_block == s.arc_in_block + s.missing,
      "block accounting closes (extend = arc + missing)");
```

Note what that second check proves: since `extend` counts the source
only and `missing` counts `source && !arc`, `extend == arc + missing`
holds **only if the arc's single claimed code point is also in the
source** — i.e. it certifies that none of the seven rows is an
over-claim on the Extend side.

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=52 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, `pass=52 fail=0`, exit 0 |
| Strict vs ASan output | byte-identical |
| Carried tables | `kGcbExtend`, `kIncbExtend`, `kIncbLinker`, `kIncbConsonant`, `kUnicodeBlocks` all sorted + disjoint |
| Blocks | all seven match UCD 16.0.0 `Blocks.txt` on lo, hi **and** name |
| Faithfulness of the carried arc table | full sweep re-measures Dec 17/18's numbers unchanged: source 2,198 / arc 573 / under-claims 1,674 in 363 intervals / over-claims 49 in 1 interval (U+1ACF..U+1AFF) |

Builds were direct `clang++` invocations; binaries were written to `/tmp`
only, and nothing compiled was staged.

## Where we go next

1. **Is Kannada's GB9c structurally impossible?** Today measured that the
   Kannada block has **zero** `InCB=Linker` code points, so under the
   source's own rule GB9c cannot fire for Kannada at all — but the
   source's `InCB=Consonant` set was **not** measured per block today.
   If Kannada consonants are `InCB=Consonant` with no linker in the
   block, the arc's Kannada conjunct row is unreachable-by-construction
   and the arc's linker over-claim is inert; if they are not, the arc is
   inventing a rule the standard does not have. Measure the block's
   `InCB=Consonant` set next.

2. **Price the nine linker over-claims by reachability.** U+1B44,
   U+A9C0, U+11A34..U+11A35, U+11D44..U+11D45 and U+11D97 are viramas in
   scripts the battery may never touch. Running the battery's corpus
   against them says whether the arc's linker table is a live defect or
   an unreachable third vintage — the same question Dec 17 asked of the
   Extend table.

3. **The 47 intervals, against real text.** All 107 missing code points
   are `InCB=Extend`, so they matter for GB9c's left context. Dec 18's
   item (4) — a bigger corpus — would say how many of the 47 intervals
   real prose reaches; today's census is structural only.

4. **Dec 18's items (2) and (3) are still open.** The three width cells
   (U+16FE4, U+16FF0, U+16FF1) and the per-block pricing of the
   enumeration remain unmeasured.
