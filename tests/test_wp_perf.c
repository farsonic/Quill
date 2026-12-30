/*
 * test_wp_perf.c - the optimisations of 2026-12-30 (docs/performance.md) give what the plain code
 * gave: buf_printf's own formatting against the C library's, the faster deflate against inflate,
 * and a layout brought up to date after a long cut, Undo and Redo against one made afresh.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testutil.h"
#include "../core/util.h"
#include "../core/zip.h"
#include "../core/layout.h"

/* buf_printf against snprintf, for the conversions it formats itself and some it hands on */
static void printf_same(void)
{
  static const long vals[] = { 0, 1, -1, 7, 9, 10, 99, 100, 255, 1000, -1440, 65535, 65536, 2147483647L, -2147483647L - 1, 123456789 };
  static const char *const fmts[] = { "%d", "%5d", "%-5d|", "%05d", "%03d", "%ld", "%8ld", "%x", "%X", "%04lX", "%lu", "%u", "%08x", "%c" };
  char want[128];
  Buf b;
  int bad = 0, f;
  unsigned k;
  for (f = 0; f < (int)(sizeof fmts / sizeof fmts[0]); f++)
    for (k = 0; k < sizeof vals / sizeof vals[0]; k++) {
      long v = vals[k];
      int isl = strchr(fmts[f], 'l') != NULL, isc = strchr(fmts[f], 'c') != NULL;
      if (isc && (v <= 0 || v > 126)) continue;
      buf_init(&b);
      if (isl) { buf_printf(&b, fmts[f], v); snprintf(want, sizeof want, fmts[f], v); }
      else if (strpbrk(fmts[f], "xXu")) { buf_printf(&b, fmts[f], (unsigned)v); snprintf(want, sizeof want, fmts[f], (unsigned)v); }
      else { buf_printf(&b, fmts[f], (int)v); snprintf(want, sizeof want, fmts[f], (int)v); }
      if (!b.data || strcmp(b.data, want)) { if (bad++ < 5) printf("  buf_printf(\"%s\", %ld): \"%s\", not \"%s\"\n", fmts[f], v, b.data ? b.data : "", want); }
      buf_free(&b);
    }
  ok("perf: buf_printf formats numbers as printf does", !bad);
  buf_init(&b);
  buf_printf(&b, "<w:%s w:val=\"%d\"/>%% %-6s| %6s|%s", "sz", 24, "ab", "cd", "");
  ok("perf: buf_printf: strings, widths and %%", b.data && !strcmp(b.data, "<w:sz w:val=\"24\"/>% ab    |     cd|"));
  buf_free(&b);
  buf_init(&b);
  buf_printf(&b, "%.2f %.*s|%5.1f", 1.5, 3, "abcdef", 2.5);            /* (handed to vsnprintf) */
  ok("perf: buf_printf: precisions go to the C library", b.data && !strcmp(b.data, "1.50 abc|  2.5"));
  buf_free(&b);
  buf_init(&b);
  buf_printf(&b, "a%cb", 0);
  ok("perf: buf_printf: %c of NUL adds nothing (as before)", b.data && !strcmp(b.data, "ab"));
  buf_free(&b);
}

/* deflate: what comes out inflates to what went in, for text, repeats, noise and the edges */
static void deflate_round(void)
{
  static const size_t sizes[] = { 0, 1, 2, 3, 4, 257, 258, 259, 1000, 32768, 32769, 70000, 300000 };
  unsigned k;
  int bad = 0;
  unsigned long seed = 7;
  for (k = 0; k < sizeof sizes / sizeof sizes[0]; k++) {
    int kind;
    for (kind = 0; kind < 3; kind++) {
      size_t n = sizes[k], i, clen = 0;
      u8 *in = (u8 *)malloc(n + 1), *out = (u8 *)malloc(n + 16), *c;
      long got;
      for (i = 0; i < n; i++) {
        seed = seed * 1103515245UL + 12345UL;
        in[i] = kind == 0 ? (u8)("<w:r><w:t>the quick brown fox</w:t></w:r>\n"[i % 42])
              : kind == 1 ? (u8)(i % 300 < 260 ? 'a' : (seed >> 16))
              : (u8)(seed >> 16);
      }
      c = zdeflate(in, n, &clen);
      got = c ? zinflate(c, clen, out, n + 16) : -1;
      if (!c || got != (long)n || (n && memcmp(in, out, n))) { if (bad++ < 3) printf("  deflate of %lu bytes (kind %d) didn't come back\n", (unsigned long)n, kind); }
      if (kind == 0 && n == 300000 && clen > n / 20) { bad++; printf("  repeated text squeezed only to %lu bytes\n", (unsigned long)clen); }
      free(c); free(in); free(out);
    }
  }
  ok("perf: deflate and inflate again, every size and kind", !bad);
}

/* a document of n paragraphs, a few words each, every seventh a heading */
static Doc *long_doc(int n)
{
  Doc *d = doc_new();
  int i, h1 = doc_style_by_name(d, "Heading 1");
  Pos at = P(0, 0);
  for (i = 0; i < n; i++) {
    char t[160];
    u32 pi;
    if (i) doc_insert(d, &at, "\n", 1, NULL);
    pi = at.para;
    sprintf(t, "Paragraph %d of the long document, with enough words in it to need a second line at least once in a while %d.", i, i * 7);
    doc_insert(d, &at, t, (u32)strlen(t), NULL);
    if (i % 7 == 0 && h1 >= 0) doc_apply_style(d, pi, pi, h1);
  }
  doc_clear_undo(d);
  return d;
}
static int same_layout(Layout *a, Layout *b)
{
  u32 k;
  if (a->nplaced != b->nplaced || a->npages != b->npages) { printf("  %lu lines on %lu pages, afresh %lu on %lu\n", (unsigned long)a->nplaced, (unsigned long)a->npages, (unsigned long)b->nplaced, (unsigned long)b->npages); return 0; }
  for (k = 0; k < a->nplaced; k++) {
    const Placed *x = &a->placed[k], *y = &b->placed[k];
    if (x->para != y->para || x->line != y->line || x->page != y->page || x->y != y->y || x->x != y->x) { printf("  line %lu differs\n", (unsigned long)k); return 0; }
    if (a->pl[x->para].nlines != b->pl[y->para].nlines) return 0;
  }
  return 1;
}
/* layouts kept across edits that take many paragraphs away and give them back */
static void layout_kept(void)
{
  Doc *d = long_doc(600);
  Layout *L = lay_new(d, &fs), *F;
  Pos a = P(100, 0), b = P(399, 0), c;
  u32 laid;
  b.off = d->p[399]->len;
  lay_update(L);
  doc_begin(d, a); doc_delete(d, a, b); doc_end(d, a);
  lay_update(L); laid = L->laid;
  F = lay_new(d, &fs); lay_update(F);
  ok("perf: after cutting 300 paragraphs only the one left is laid out again", laid <= 2);
  ok("perf: ... and the layout is the one made afresh", same_layout(L, F));
  lay_free(F);
  c = a;
  doc_undo(d, &c); lay_update(L);
  F = lay_new(d, &fs); lay_update(F);
  ok("perf: Undo: the layout is the one made afresh", same_layout(L, F));
  lay_free(F);
  doc_redo(d, &c); lay_update(L); laid = L->laid;
  F = lay_new(d, &fs); lay_update(F);
  ok("perf: Redo lays out only what changed", laid <= 2);
  ok("perf: Redo: the layout is the one made afresh", same_layout(L, F));
  lay_free(F);
  /* a key typed at the end, then in the middle */
  c = P(d->np - 1, 3); doc_insert(d, &c, "x", 1, NULL); lay_update(L); laid = L->laid;
  c = P(d->np / 2, 2); doc_insert(d, &c, "y", 1, NULL); lay_update(L);
  F = lay_new(d, &fs); lay_update(F);
  ok("perf: a key typed lays out one paragraph", laid == 1 && L->laid == 1);
  ok("perf: ... and the layout is the one made afresh", same_layout(L, F));
  lay_free(F);
  lay_free(L);
  doc_free(d);
}

void test_wp_perf(void)
{
  printf_same();
  deflate_round();
  layout_kept();
}
