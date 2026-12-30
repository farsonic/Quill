/*
 * bench.c - Quill's benchmark: the heavy paths on a long document, timed (docs/performance.md).
 *
 *   cc -std=c99 -O2 -I. core/*.c tests/bench.c -o /tmp/quill_bench && /tmp/quill_bench [fonts] [pages]
 *
 * It makes a document of `pages` * 7 paragraphs (150 if not given: 1,050 paragraphs, 120 pages; a
 * heading every twelfth, bold and italic words now and then), then times: saving and reading it as .docx, laying it all out,
 * typing a key in its middle (the layout brought up to date after each, as the window does), copying
 * and cutting 200 paragraphs, Undo and Redo, a PDF of the whole document, and rasterising glyphs. Each
 * line is "bench: <what> <milliseconds> ms"; the sizes of the files written are printed too. Memory is
 * measured from outside (valgrind's massif natively; AvailMem on the Amiga). The same file builds
 * with vbcc for the Amiga (a Shell command: run it from Quill's drawer, `bench TrueType 150`: its
 * first argument is the TrueType drawer):
 *
 *   vc +aos68k -c99 -O2 -cpu=68040 -I. -I$NDK core/*.c tests/bench.c -o bench -lamiga
 *
 * Natively clock(); on the Amiga dos.library's DateStamp (1/50 s), in whole numbers (Quill links no
 * floating-point library there, and vbcc's clock() gave 0 on Copperline).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../core/doc.h"
#include "../core/docx.h"
#include "../core/layout.h"
#include "../core/pdf.h"
#include "../core/fonts.h"
#include "../core/ttraster.h"

#if defined(__amigaos__) || defined(__VBCC__) || defined(AMIGA)
#define BENCH_AMIGA 1
#endif
#ifdef BENCH_AMIGA
#include <dos/dos.h>
#include <proto/dos.h>
static struct DateStamp t0;
static void start(void) { DateStamp(&t0); }
static long ms(void)
{
  struct DateStamp t;
  DateStamp(&t);
  return (((t.ds_Days - t0.ds_Days) * 1440L + (t.ds_Minute - t0.ds_Minute)) * 3000L + (t.ds_Tick - t0.ds_Tick)) * 20L;
}
#else
static clock_t t0;
static void start(void) { t0 = clock(); }
static long ms(void) { return (long)(((long long)(clock() - t0) * 1000) / CLOCKS_PER_SEC); }
#endif
/* with -DBENCH_CALLGRIND, under valgrind --tool=callgrind: each step's instructions dumped apart
   (callgrind.out.N.K, named after the step), the measure docs/performance.md uses natively */
#ifdef BENCH_CALLGRIND
#include <valgrind/callgrind.h>
#define DUMP(what) CALLGRIND_DUMP_STATS_AT(what)
#else
#define DUMP(what)
#endif
static long fsize(const char *path)
{
  FILE *f = fopen(path, "rb");
  long n = -1;
  if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fclose(f); }
  return n;
}
/* on the Amiga each line also says how much memory was free after the step (the least of them
   against the figure at the start is about the most the work held at once) */
#ifdef __VBCC__
#include <proto/exec.h>
#define FREE_MEM() ((long)(AvailMem(MEMF_ANY) / 1024))
struct Library *MathIeeeDoubBasBase;     /* (the core's doubles go through it, as in Quill: amiga/wp_chartkeep.c) */
#else
#define FREE_MEM() 0L
#endif
static void report(const char *what, long t)
{
  long fk = FREE_MEM();
  DUMP(what);
  if (fk) printf("bench: %-34s %7ld ms  %6ld KB free\n", what, t, fk);
  else printf("bench: %-34s %7ld ms\n", what, t);
  fflush(stdout);
}

static const char *const words[] = { "the", "quick", "brown", "fox", "jumps", "over", "a", "lazy", "dog", "while",
  "Amiga", "documents", "are", "laid", "out", "in", "twips", "with", "fonts", "measured", "from", "their", "own", "tables",
  "and", "every", "line", "breaks", "where", "Word", "would", "break", "it", "paragraph", "page", "section" };
#define NWORDS (sizeof words / sizeof words[0])

static unsigned long rnd = 12345;
static unsigned next(void) { rnd = rnd * 1103515245UL + 12345UL; return (unsigned)(rnd >> 16) & 0x7FFF; }

/* about pages pages of text: a heading every 12 paragraphs, words in bold or italic now and then */
static Doc *make_doc(int pages)
{
  Doc *d = doc_new();
  int np = pages * 7, i, w, h1 = d ? doc_style_by_name(d, "Heading 1") : -1;
  Pos at;
  CharFmt bold, ital;
  if (!d) return NULL;
  memset(&bold, 0, sizeof bold); bold.flags = CF_BOLD; ital = bold; ital.flags = CF_ITALIC;
  for (i = 0; i < np; i++) {
    char buf[1200];
    int n = 0, len = 50 + (int)(next() % 60), fa[8], fb[8], nf = 0;
    u32 pi;
    at.para = d->np - 1; at.off = d->p[at.para]->len;
    if (i) doc_insert(d, &at, "\n", 1, NULL);
    pi = at.para;
    if (i % 12 == 0) {
      sprintf(buf, "Chapter %d: the %s %s", i / 12 + 1, words[next() % NWORDS], words[next() % NWORDS]);
      doc_insert(d, &at, buf, (u32)strlen(buf), NULL);
      if (h1 >= 0) doc_apply_style(d, pi, pi, h1);
      continue;
    }
    for (w = 0; w < len && n < (int)sizeof buf - 40; w++) {
      const char *s = words[next() % NWORDS];
      int k = (int)strlen(s);
      if (n) buf[n++] = ' ';
      if (next() % 10 == 0 && nf < 8) { fa[nf] = n; fb[nf] = n + k; nf++; }
      memcpy(buf + n, s, (size_t)k); n += k;
    }
    buf[n++] = '.';
    doc_insert(d, &at, buf, (u32)n, NULL);
    for (w = 0; w < nf; w++) {
      Pos a, b;
      a.para = b.para = pi; a.off = (u32)fa[w]; b.off = (u32)fb[w];
      doc_format(d, a, b, w & 1 ? CM_ITALIC : CM_BOLD, w & 1 ? &ital : &bold);
    }
  }
  doc_clear_undo(d);
  return d;
}

int main(int argc, char **argv)
{
  static FontSet fs;
  const char *fontdir = argc > 1 ? argv[1] : "fonts";
  int pages = argc > 2 ? atoi(argv[2]) : 150, i;
  Doc *d, *e;
  Layout *L;
  char err[100];
  unsigned lost = 0;
  long t;
  if (pages < 1) pages = 1;
#ifdef __VBCC__
  if (!(MathIeeeDoubBasBase = OpenLibrary((CONST_STRPTR)"mathieeedoubbas.library", 0))) { fprintf(stderr, "bench: needs mathieeedoubbas.library\n"); return 10; }
#endif
  if (fonts_init(&fs, fontdir) <= 0) { fprintf(stderr, "bench: no fonts in %s\n", fontdir); return 10; }
  DUMP("start");
  start(); d = make_doc(pages); t = ms();
  if (!d) return 10;
  printf("bench: %d paragraphs\n", (int)d->np);
  report("making the document", t);
  start(); i = doc_save_file(d, "bench.docx"); report("saving .docx", ms());
  if (!i) { fprintf(stderr, "bench: couldn't save\n"); return 10; }
  printf("bench: .docx of %ld bytes\n", fsize("bench.docx"));
  start(); e = doc_load_file("bench.docx", &lost, err, sizeof err); report("reading .docx", ms());
  if (e) { doc_free(d); d = e; }
  L = lay_new(d, &fs);
  start(); lay_update(L); t = ms();
  printf("bench: %lu pages\n", (unsigned long)L->npages);
  report("laying out every page", t);
  start(); lay_update(L); report("laying out again, nothing changed", ms());
  {
    /* typing in the middle: 20 keys, the layout brought up to date after each */
    Pos at;
    CharFmt f;
    at.para = d->np / 2; at.off = d->p[at.para]->len / 2;
    f = d->p[at.para]->r[0].f;
    start();
    for (i = 0; i < 20; i++) { doc_begin(d, at); doc_insert(d, &at, "x", 1, &f); doc_end(d, at); lay_update(L); }
    report("a key typed (each of 20)", ms() / 20);
    at.para = 3; at.off = 2;
    start();
    for (i = 0; i < 20; i++) { doc_begin(d, at); doc_insert(d, &at, "x", 1, &f); doc_end(d, at); lay_update(L); }
    report("a key typed on page 1", ms() / 20);
  }
  {
    /* copy and cut 200 paragraphs, then Undo and Redo, each with the layout brought up to date */
    Pos a, b, c;
    Fragment *fr;
    u32 n;
    char *txt;
    a.para = d->np / 3; a.off = 0; b.para = a.para + 200 < d->np ? a.para + 200 : d->np - 1; b.off = d->p[b.para]->len;
    start(); txt = doc_text(d, a, b, &n); fr = doc_fragment(d, a, b); report("copying 200 paragraphs", ms());
    free(txt);
    c = a;
    start(); doc_begin(d, a); doc_delete(d, a, b); doc_end(d, a); lay_update(L); report("cutting them", ms());
    start(); doc_undo(d, &c); lay_update(L); report("Undo", ms());
    start(); doc_redo(d, &c); lay_update(L); report("Redo", ms());
    start(); doc_begin(d, c); doc_paste(d, &c, fr, 0); doc_end(d, c); lay_update(L); report("pasting them back", ms());
    fragment_free(fr);
  }
  start(); i = pdf_save_file(L, "bench.pdf"); report("PDF of every page", ms());
  printf("bench: PDF of %ld bytes\n", fsize("bench.pdf"));
  {
    TTRaster r;
    TTBitmap bm;
    Face *fc = fonts_face(&fs, "Liberation Serif", 0, 0);
    memset(&r, 0, sizeof r);
    if (fc && ttf_load(fc) && ttr_open(&r, fc->path, 0)) {
      int g, k = 0;
      ttr_hint(&r, fc->latin_glyph);
      start();
      for (i = 0; i < 4; i++)
        for (g = 33; g < 127; g++) {
          memset(&bm, 0, sizeof bm);
          if (ttr_glyph(&r, fc->latin_glyph[g], (i32)(13 + i * 8) * 64, &bm)) k++;
          free(bm.cov);
        }
      report("rasterising 376 glyphs (13-37 px)", ms());
      ttr_close(&r);
    }
  }
  lay_free(L);
  doc_free(d);
  fonts_free(&fs);
  if (!getenv("BENCH_KEEP")) { remove("bench.docx"); remove("bench.pdf"); }
#ifdef __VBCC__
  CloseLibrary(MathIeeeDoubBasBase);
#endif
  return 0;
}
