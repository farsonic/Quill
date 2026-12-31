# Quill on a small Amiga: what was measured and what was changed

The target is a 25 MHz 68040 with 16 MB of Fast RAM and 2 MB of Chip RAM. Everything here was measured
before it was changed, and measured again after, with the same benchmark. Nothing was traded for
correctness: each change has a native test that compares its result with the plain code's
(`tests/test_wp_perf.c`), and the whole native suite passes.

## The benchmark

`tests/bench.c` makes a long document (1,050 paragraphs, 120 Letter pages: a heading every twelfth
paragraph, bold and italic words here and there), then times the heavy paths one after another:

| Step | What it does |
|---|---|
| making the document | 1,050 paragraphs typed in, formatting applied |
| saving / reading .docx | the document written as .docx and read back |
| laying out every page | the whole layout, from nothing |
| laying out again, nothing changed | what the window does when nothing changed |
| a key typed (each of 20) | one letter in the middle of the document, the layout brought up to date after each, as the window does |
| a key typed on page 1 | the same near the start |
| copying 200 paragraphs | their text and the formatted fragment (what Copy keeps) |
| cutting them, Undo, Redo, pasting them back | each with the layout brought up to date |
| PDF of every page | Export to PDF |
| rasterising 376 glyphs | the TrueType rasteriser, 13 to 37 pixels |

Natively:

    cc -std=c99 -O2 -I. core/*.c tests/bench.c -o /tmp/quill_bench && /tmp/quill_bench fonts 150

Counting instructions (the measure used below: it doesn't depend on the machine's load, and the
proportions carry over to the 68040 far better than a PC's milliseconds do), with each step dumped
apart:

    gcc -m32 -std=c99 -O2 -g -DBENCH_CALLGRIND -I. core/*.c tests/bench.c -o bench32
    valgrind --tool=callgrind ./bench32 fonts 150      # callgrind.out.N.K, one per step
    valgrind --tool=massif ./bench32 fonts 150         # the peak of the heap

`-m32` gives 32-bit pointers and `long`, as on the Amiga, so the memory figures are the Amiga's.

On the Amiga (a Shell command; vbcc):

    vc +aos68k -c99 -O2 -cpu=68040 -I. -I$NDK core/*.c tests/bench.c -o bench -lamiga
    bench TrueType 150

## Results

Instructions (millions, x86 32-bit, callgrind) before and after; "before" is the branch before this
work (commit `fcaa1b7`), "after" is this branch.

| Step | Before | After | |
|---|---:|---:|---|
| making the document | 116.2 | 107.3 | buf_printf |
| saving .docx | 309.6 | 220.9 | deflate, buf_printf |
| reading .docx | 160.0 | 118.6 | inflate's look-up table |
| laying out every page | 102.9 | 105.7 | (+3%: shared formattings) |
| laying out again, nothing changed | 2.6 | 1.6 | |
| a key typed (per key) | 2.73 | 1.69 | floating objects looked for once |
| copying 200 paragraphs | 6.1 | 6.1 | |
| cutting 200 paragraphs | 50.0 | 2.1 | **24x**: layouts found further on |
| Undo | 21.9 | 21.9 | (200 paragraphs laid out again: needed) |
| Redo | 49.6 | 1.7 | **29x** |
| pasting them back | 27.4 | 27.0 | |
| PDF of every page | 1,646 | 654 | **2.5x**: deflate, printf, colours |
| rasterising 376 glyphs | 23.3 | 23.3 | |

Memory (massif, peak of the heap, the whole run): **36.9 MB before, 9.0 MB after**. The layout of
the 120 pages took 17.8 MB of it (boxes alone) and now takes 3.7 MB; Export to PDF held every page's
content uncompressed (6 MB for these pages) and now holds each page deflated.

Files: the .docx is 168,978 bytes (167,284 before: deflate stops a search at a 32-byte match), the
PDF 824,087 (845,015 before: colours not repeated). Tagged PDF (structure tree and marked content, added
later on this branch for the gap document) makes the same PDF 1,035,581 bytes.

On the Amiga: see the last section.

## What was changed, and why

**Cut, Copy, Redo (the 12-45 s seen in the emulator).** The layout keeps each paragraph's lines and
boxes, and after an edit it walks the old and new paragraph lists together, looking up to 64 entries
ahead for each paragraph's old layout. When more than 64 paragraphs went at once (Cut, Redo of a
Cut, Undo of a Paste), nothing after the gap was found, and every later paragraph was laid out
again. Now an index of the old layouts by paragraph, made only when the near search fails, finds
them (`old_index` in core/layout.c). Test: `perf: after cutting 300 paragraphs only the one left is
laid out again`, and the layout after Cut, Undo and Redo is compared line by line with one made
afresh.

**Memory of the layout.** Every box (a word or a space) carried an 80-byte copy of its character
formatting: 100 bytes a box, about 200 boxes a paragraph. Now a box points to one shared copy of each
different formatting (`lay_cf`: hashed field by field, kept in blocks that never move; a document has
a few dozen to a few hundred), and a box is 24 bytes. The arrays are also cut to size when a
paragraph's layout is done (they grew by doubling). Result: 17.8 MB to 3.7 MB for 120 pages.

**Export to PDF.** Each page's content is deflated as soon as it is made instead of all pages being
held as text until the end. The text writer no longer calls `printf` for every glyph (four hex digits
written by hand) or every colour, and a word's fill colour isn't written again when the word before
it left it set (every word is a text object of its own; this was a fifth of the bytes).

**buf_printf.** The writers (PDF, .docx, ODT, RTF, HTML) format through `buf_printf`, which called
`vsnprintf` each time: about 1,000 instructions a call natively, more with vbcc's C library. It now
formats `%d %i %u %x %X %c %s %%` with `l`, a width, `0` and `-` itself and hands anything else
(precisions, floating point) to `vsnprintf` whole. Test: `perf: buf_printf formats numbers as printf
does` (every conversion it does against `snprintf`).

**Deflate and inflate (core/zip.c).** The fixed Huffman codes are reversed once into a table, length
and distance symbols are looked up instead of searched for, the hash rolls on through a match, a
candidate that can't beat the best match is passed over on one byte, and a 32-byte match ends the
search. Inflate decodes codes of up to 9 bits through a look-up table (most of them) and longer ones
a bit at a time as before. Adler-32 sums 5,552 bytes between divisions, as zlib does. Test: `perf:
deflate and inflate again, every size and kind` (text, runs, noise, the 32 KB window's edges).

**The interface's words.** The table of 4,435 strings in five languages (`amiga/lang_table.h`) was
680 KB of the binary and of memory: 575 KB of strings and 88 KB of pointers, all five languages
resident whatever the one in use. `tools/mklang.py` now also writes `amiga/lang_pack.h`: each English
string's 32-bit hash (FNV-1a; mklang refuses two strings with one hash), sorted, and for each other
language its translations in that order as one raw-deflated block (40 KB each). `amiga/lang.c` keeps
nothing for English (tr() gives the English back) and inflates only the language chosen at start
(120 KB and a 17 KB index; a language once inflated is kept, so what tr() gave stays valid after a
change of language). lang.c's object went from 1,136,884 to 184,196 bytes. The plain table is still
made and used with `-DQUILL_LANG_TABLE`. Test: `lang pack:` in tests/test_wp_parity2.c (the hashes
sorted and different, every block inflating to a string a row, words found).

**Typing.** Pagination looked through every box of every paragraph for floating objects, for every
key; a paragraph now remembers whether it has any. Typing a key relays out one paragraph and
paginates the document (1.7 million instructions here, about 0.1 s on a 25 MHz 68040).

## Not changed, and why

- **Paginating from the edited paragraph on** rather than from the first page would make a key on a
  long document cheaper still. Pagination is linear and now about 1.5 million instructions for 120
  pages; the risk (footnotes, floats and section breaks that move earlier pages) isn't worth it yet.
- **Dynamic Huffman codes** would make files about a fifth smaller, at some speed; not done.
- **The .docx writer's word count** (docProps/app.xml) counts the whole document at every save (about
  a seventh of saving); kept, Word's own files have it.

## On the Amiga

Copperline (AmigaOS 3.1.4, 68040 at 25 MHz without its JIT, the speed of a real A4000/040), `bench`
built with vbcc (`-O2 -cpu=68040`) from the branch before this work (`fcaa1b7`) and from this branch,
run one after the other from Work:Quill (`bench Work:Quill/TrueType 150`); free memory is AvailMem's
after each step (`Avail` before: 68,829 KB of Fast RAM free).

| Step | Before | After | Faster |
|---|---:|---:|---:|
| making the document | 93.16 s | 89.60 s | 1.0x |
| saving .docx | 44.08 s | 34.68 s | 1.3x |
| reading .docx | 40.80 s | 30.52 s | 1.3x |
| laying out every page | 28.68 s | 24.78 s | 1.2x |
| laying out again, nothing changed | 0.88 s | 0.52 s | 1.7x |
| a key typed (each of 20) | 0.90 s | 0.54 s | 1.7x |
| a key typed on page 1 | 0.90 s | 0.53 s | 1.7x |
| copying 200 paragraphs | 2.12 s | 2.22 s | 1.0x |
| cutting them | 14.76 s | 1.36 s | 10.9x |
| Undo | 6.02 s | 5.28 s | 1.1x |
| Redo | 14.04 s | 0.66 s | 21.3x |
| pasting them back | 8.16 s | 7.40 s | 1.1x |
| PDF of every page | 309.40 s | 113.82 s | 2.7x |
| rasterising 376 glyphs (13-37 px) | 8.54 s | 8.54 s | 1.0x |
| all of it | 572.4 s | 320.4 s | 1.8x |

The PDF is bigger after (1,035,581 bytes against 845,015) because it is tagged now (a structure tree for
screen readers, parity work); it is still made 2.7 times quicker. Making the document (1,050 paragraphs
typed in through the editing calls, each with its undo step) ran at a quarter of the other steps'
instructions per second: once the undo list was full (300 actions) every new action moved the whole
list down one place (about 17 KB through vbcc's memmove). It now forgets the oldest 32 at a time
(core/doc.c, `UNDO_SLACK`): 107.3 million x86 instructions down to 72.1 natively, and on the Amiga
**89.6 s down to 23.1 s** (3.9x; the same bench run again with that change: the other steps within 0.1 s
of the table's). With it the whole run is about 254 s against 572 s before this work. Memory allocation is not what is slow there: the step makes
about 37,000 blocks (counted natively with a wrapper round malloc).
(Times are emulated, DateStamp's 50ths of a second; each run was a boot of its own with nothing else
running. The clipboard steps aren't in this test; see NEXT.md for the menus' overflow that slowed them in
Quill itself.)

Memory used at the worst moment (the lowest free memory, against 68,829 KB free before the run): **28.4 MB
before** (40,378 KB free after Undo), **9.4 MB after** (59,421 KB free at the end). On a 16 MB machine
the old code couldn't lay out this 120-page document at all; the new one does with room to spare.

The Amiga binary: 4,348,148 bytes before (master), 4,031,408 after (0.16-test6) (vbcc, the same options); most of the
difference is the interface's strings (lang_pack.h).
