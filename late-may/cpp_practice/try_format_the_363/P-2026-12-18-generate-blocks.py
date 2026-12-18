#!/usr/bin/env python3
"""Generate P-2026-12-18-unicode-blocks.h from the UCD.

Blocks-16.0.0.txt -- the Unicode BLOCK boundaries, which the lesson's
legality analysis needs: "can this block be widened to?" is a question
about the block, not about the code point.

Version-pinned for the same reason P-2026-12-14-generate-sets.py is: the
oracle is a SPECIFIC standard library -- libc++ 21 -- whose own tables
were generated from Unicode 16.0.0, and the block boundaries have to be
the SAME release's or the legality analysis measures a version gap
instead of the table.

The script refuses to write a header that does not match what the UCD
actually says:

    blocks in Blocks-16.0.0.txt: 338

Regenerate with:
    python3 P-2026-12-18-generate-blocks.py

Source:
    https://www.unicode.org/Public/16.0.0/ucd/Blocks.txt
"""
import os
import urllib.request

VERSION = "16.0.0"
UCD = f"https://www.unicode.org/Public/{VERSION}/ucd"
OUT_DIR = os.path.dirname(os.path.abspath(__file__))

# What Blocks-16.0.0.txt contains, as measured by reading it.
EXPECT_BLOCKS = 338


def fetch(rel):
    url = f"{UCD}/{rel}"
    with urllib.request.urlopen(url, timeout=60) as r:
        data = r.read().decode("utf-8")
    print("fetched %s (%d bytes)" % (rel, len(data)))
    return data


def parse_blocks(text):
    """Every block: (lo, hi, name)."""
    out = []
    for line in text.split("\n"):
        line = line.split("#")[0].strip()
        if not line:
            continue
        rng, name = line.split(";")
        name = name.strip()
        a, b = (rng.strip().split("..") if ".." in rng else (rng.strip(), rng.strip()))
        out.append((int(a, 16), int(b, 16), name))
    return out


def cpp_string(s):
    out = s.replace("\\", "\\\\").replace('"', '\\"')
    return '"%s"' % out


blocks = parse_blocks(fetch("Blocks.txt"))

# The check that makes the header trustworthy: it must be the UCD's own
# block list, not a hand-typed one.
assert len(blocks) == EXPECT_BLOCKS, (
    "Blocks.txt has %d blocks, expected %d" % (len(blocks), EXPECT_BLOCKS))
assert blocks[0][0] == 0x0000 and blocks[0][1] == 0x007F, "the first block is Basic Latin"
assert blocks[-1][0] == 0x100000 and blocks[-1][1] == 0x10FFFF, (
    "the last block is Supplementary Private Use Area-B")
assert blocks[-2][0] == 0xF0000 and blocks[-2][1] == 0xFFFFF, (
    "the block before it is Supplementary Private Use Area-A")
prev_hi = -1
for lo, hi, _ in blocks:
    assert lo > prev_hi, "the blocks must be sorted and disjoint"
    prev_hi = hi
print("  all checks against Blocks-%s.txt: OK" % VERSION)

hdr = [
    "// P-2026-12-18-unicode-blocks.h -- GENERATED, do not edit by hand.",
    "//",
    "// Regenerate with:",
    "//   python3 P-2026-12-18-generate-blocks.py",
    "//",
    "// Source: the Unicode Character Database, %s:" % VERSION,
    "//   Blocks.txt",
    "//",
    "// WHAT THIS IS FOR",
    "// -----------------",
    "//   The lesson asks whether the arc's own Extend table can be",
    "//   WIDENED -- extended to whole Unicode blocks -- instead of",
    "//   enumerating its exceptions one code point at a time.  That",
    "//   question is a question about BLOCKS: a block may be widened to",
    "//   only if EVERY code point in it is an Extend, because widening",
    "//   claims the whole block.",
    "//",
    "//   The blocks are the UCD's own, from the SAME release as the",
    "//   Extend sets in P-2026-12-14-unicode-extend-sets.h.",
    "//",
    "#pragma once",
    "",
    "#include <cstdint>",
    "",
    "struct UnicodeBlock {",
    "    char32_t lo;",
    "    char32_t hi;",
    "    const char* name;",
    "};",
    "",
    "inline constexpr UnicodeBlock kUnicodeBlocks[] = {",
]
for lo, hi, name in blocks:
    hdr.append("    {0x%04Xu, 0x%04Xu, %s}," % (lo, hi, cpp_string(name)))
hdr.append("};")
hdr.append("")

path = os.path.join(OUT_DIR, "P-2026-12-18-unicode-blocks.h")
open(path, "w", encoding="utf-8").write("\n".join(hdr))
print("wrote %s (%d bytes)" % (path, os.path.getsize(path)))
