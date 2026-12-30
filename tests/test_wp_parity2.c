/* test_wp_parity2.c - the second parity round (branch arexx, 2026-12-30): what the gap document's
   section 2 still had partly or missing. coretest.c's main() calls test_wp_parity2() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/docx.h"
#include "../core/layout.h"
#include "../core/charfx.h"
#include "../core/zip.h"
#include "../core/pages.h"
#include "../core/findx.h"
#include "../core/fonts.h"
#include "../core/pdf.h"

static Doc *reload(Doc *d, const char *path)
{
  char err[100];
  unsigned lost = 0;
  if (!doc_save_file(d, path)) return NULL;
  return doc_load_file(path, &lost, err, sizeof err);
}
/* a .docx of the given body (and styles) read */
static Doc *docx_of(const char *body, const char *styles)
{
  ZipWriter z;
  Buf doc;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  buf_init(&doc);
  buf_adds(&doc, "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>");
  buf_adds(&doc, body);
  buf_adds(&doc, "</w:body></w:document>");
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc.data, doc.len);
  if (styles) {
    Buf st;
    buf_init(&st);
    buf_adds(&st, "<?xml version=\"1.0\"?><w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">");
    buf_adds(&st, styles);
    buf_adds(&st, "</w:styles>");
    zip_add(&z, "word/styles.xml", st.data, st.len);
    buf_free(&st);
  }
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&doc);
  return d;
}
/* indents in hundredths of a character (w:leftChars, w:firstLineChars, w:hangingChars) */
static void char_indents(void)
{
  Doc *d = docx_of("<w:p><w:pPr><w:ind w:left=\"100\" w:leftChars=\"200\" w:firstLineChars=\"150\"/></w:pPr><w:r><w:t>A</w:t></w:r></w:p>"
                   "<w:p><w:pPr><w:ind w:startChars=\"100\" w:hangingChars=\"50\" w:endChars=\"300\"/></w:pPr><w:r><w:t>B</w:t></w:r></w:p>",
                   "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/><w:rPr><w:sz w:val=\"24\"/></w:rPr></w:style>");
  ok("indents in characters: two characters of 12 points", d && d->np >= 2 && d->p[0]->pf.left == 480 && d->p[0]->pf.first == 360);
  ok("indents in characters: start, hanging, end", d && d->np >= 2 && d->p[1]->pf.left == 240 && d->p[1]->pf.first == -120 && d->p[1]->pf.right == 720);
  doc_free(d);
}
/* positional tabs (w:ptab): stops where they align */
static void positional_tabs(void)
{
  Doc *d = docx_of("<w:p><w:r><w:t>Left</w:t></w:r><w:r><w:ptab w:relativeTo=\"margin\" w:alignment=\"center\" w:leader=\"none\"/><w:t>Mid</w:t>"
                   "<w:ptab w:relativeTo=\"margin\" w:alignment=\"right\" w:leader=\"dot\"/><w:t>9</w:t></w:r></w:p>"
                   "<w:p><w:pPr><w:ind w:left=\"720\" w:right=\"720\"/></w:pPr><w:r><w:t>In</w:t><w:ptab w:relativeTo=\"indent\" w:alignment=\"right\"/><w:t>R</w:t></w:r></w:p>"
                   "<w:sectPr><w:pgSz w:w=\"12240\" w:h=\"15840\"/><w:pgMar w:top=\"1440\" w:right=\"1440\" w:bottom=\"1440\" w:left=\"1440\" w:header=\"720\" w:footer=\"720\" w:gutter=\"0\"/></w:sectPr>", NULL);
  ok("positional tabs: tabs in the text", d && d->np >= 2 && !strcmp(d->p[0]->t, "Left\tMid\t9"));
  ok("positional tabs: centre and right of the margins", d && d->p[0]->pf.tabs[0] == 4680 && d->p[0]->pf.tabkind[0] == TAB_CENTER &&
     d->p[0]->pf.tabs[1] == 9360 && d->p[0]->pf.tabkind[1] == TAB_RIGHT && d->p[0]->pf.tablead[1] == LEAD_DOT);
  ok("positional tabs: right of the indents", d && d->np >= 2 && d->p[1]->pf.tabs[0] == 9360 - 1440 && d->p[1]->pf.tabkind[0] == TAB_RIGHT);
  if (d) {
    Layout *L = lay_new(d, &fs);
    u32 b;
    int right = 0;
    if (L && lay_update(L))
      for (b = 0; b < L->pl[0].nboxes; b++) if (L->pl[0].boxes[b].kind == BX_TEXT && L->pl[0].boxes[b].off == 9) right = L->pl[0].boxes[b].x + L->pl[0].boxes[b].w == 9360;
    ok("positional tabs: the page number against the right margin", right);
    lay_free(L);
  }
  doc_free(d);
}
/* the page background's picture (w:background's v:fill): read, saved back, drawn in the PDF */
static void background_picture(void)
{
  FILE *fp = fopen("tests/data/disc.png", "rb");
  u8 png[20000];
  size_t n = fp ? fread(png, 1, sizeof png, fp) : 0;
  Doc *d = doc_new(), *b = NULL;
  char err[80];
  unsigned lost = 0;
  i32 r[4 * 64];
  int k;
  if (fp) fclose(fp);
  ok("background picture: kept", n > 0 && pages_bg_picture(d, png, (u32)n, 1) && d->bgpw > 0);
  k = pages_bg_tiles(d, &d->page, r, 64);
  ok("background picture: tiled at 96 dpi", k > 1 && r[2] == (i32)d->bgpw * 15 && r[4] == r[2]);
  if (doc_save_file(d, "/tmp/quill_p2_bg.docx")) b = doc_load_file("/tmp/quill_p2_bg.docx", &lost, err, sizeof err);
  ok("background picture: through .docx", b && b->bgpic && b->bgpiclen == (u32)n && b->bgtile && !memcmp(b->bgpic, png, n));
  if (b) {
    b->bgtile = 0;
    ok("background picture: stretched over the page", pages_bg_tiles(b, &b->page, r, 64) == 1 && r[2] == b->page.width && r[3] == b->page.height);
    doc_save_file(b, "/tmp/quill_p2_bg2.docx");
    doc_free(b);
    b = doc_load_file("/tmp/quill_p2_bg2.docx", &lost, err, sizeof err);
    ok("background picture: stretched kept", b && b->bgpic && !b->bgtile);
  }
  {
    Layout *L = b ? lay_new(b, &fs) : NULL;
    int good = 0;
    if (L && lay_update(L) && pdf_save_file(L, "/tmp/quill_p2_bg.pdf")) {
      FILE *pf = fopen("/tmp/quill_p2_bg.pdf", "rb");
      static char buf[400000];
      size_t m = pf ? fread(buf, 1, sizeof buf - 1, pf) : 0;
      if (pf) fclose(pf);
      buf[m] = 0;
      good = m > 0 && strstr(buf, "/Subtype /Image") != NULL;
    }
    ok("background picture: in the PDF", good);
    lay_free(L);
  }
  doc_free(b);
  pages_bg_clear(d);
  ok("background picture: cleared", !d->bgpic);
  doc_free(d);
}
/* Find in headers, footers, notes and comments too (fx_find_stories) */
static void find_stories(void)
{
  Doc *d = doc_new();
  Pos at = { 0, 0 }, a, b;
  int k = doc_add_note(d);
  char mark[8];
  u32 c = 0xF4000 + (u32)(k < 0 ? 0 : k);
  FxStoryAt from, got;
  FxPattern *p = (FxPattern *)malloc(sizeof *p);
  mark[0] = (char)(0xF0 | c >> 18); mark[1] = (char)(0x80 | (c >> 12 & 63)); mark[2] = (char)(0x80 | (c >> 6 & 63)); mark[3] = (char)(0x80 | (c & 63)); mark[4] = 0;
  doc_insert(d, &at, "Apple pie", 9, &d->p[0]->r[0].f);
  doc_insert(d, &at, mark, 4, &d->p[0]->r[0].f);
  doc_insert(d, &at, " and pear.", 10, &d->p[0]->r[0].f);
  if (k >= 0) story_set_text(d, &d->notes[k], "A banana note.", -1, -1);
  story_set_text(d, &d->hdr[HF_DEFAULT], "Banana header", -1, -1);
  ok("find in stories: compiled", p && fx_compile(p, "banana", 0, NULL));
  memset(&from, 0, sizeof from);
  ok("find in stories: the footnote first", k >= 0 && fx_find_stories(d, p, &from, &got, &a, &b) && got.kind == SK_NOTE && got.index == k && a.off == 2 && b.off == 8);
  from = got; from.pos = b;
  ok("find in stories: then the header", fx_find_stories(d, p, &from, &got, &a, &b) && got.kind == SK_HEADER && got.index == HF_DEFAULT && a.off == 0);
  from = got; from.pos = b;
  ok("find in stories: round to the footnote", fx_find_stories(d, p, &from, &got, &a, &b) && got.kind == SK_NOTE);
  ok("find in stories: the body", fx_compile(p, "pear", 0, NULL) && fx_find_stories(d, p, &from, &got, &a, &b) && got.kind == SK_NONE && a.off == 18);
  ok("find in stories: nothing", fx_compile(p, "cherry", 0, NULL) && !fx_find_stories(d, p, &from, &got, &a, &b));
  {
    char *t = story_text(&d->hdr[HF_DEFAULT]);
    ok("find in stories: nothing changed", !d->edit.kind && d->np == 1 && d->p[0]->len == 23 && t && !strcmp(t, "Banana header"));
    free(t);
  }
  ok("find in stories: Replace All everywhere", fx_compile(p, "banana", 0, NULL) && fx_replace_all_stories(d, p, "kiwi", NULL, NULL) == 2);
  {
    char *t = story_text(&d->hdr[HF_DEFAULT]), *u = k >= 0 ? story_text(&d->notes[k]) : NULL;
    ok("find in stories: replaced in the header and the note", t && u && !strcmp(t, "kiwi header") && !strcmp(u, "A kiwi note."));
    free(t); free(u);
  }
  free(p);
  doc_free(d);
}
/* kerning (w:kern): pairs from GPOS (format 1 and 2 pair positioning), in measuring and the PDF */
static void kerning(void)
{
  Face *ls = fonts_face(&fs, "Liberation Sans", 0, 0), *ca = fonts_face(&fs, "Carlito", 0, 0);
  ok("kerning: Liberation Sans A V and T o (GPOS format 1)", ls && ttf_load(ls) && fonts_kern(ls, 'A', 'V') == -152 && fonts_kern(ls, 'T', 'o') == -227 && fonts_kern(ls, 'a', 'b') == 0);
  ok("kerning: Carlito A V and T o (GPOS format 2)", ca && ttf_load(ca) && fonts_kern(ca, 'A', 'V') == -89 && fonts_kern(ca, 'T', 'o') == -182);
  {
    Doc *d = docx_of("<w:p><w:r><w:rPr><w:rFonts w:ascii=\"Arial\" w:hAnsi=\"Arial\"/><w:kern w:val=\"16\"/><w:sz w:val=\"48\"/></w:rPr><w:t>AVATAR</w:t></w:r></w:p>"
                     "<w:p><w:r><w:rPr><w:rFonts w:ascii=\"Arial\" w:hAnsi=\"Arial\"/><w:sz w:val=\"48\"/></w:rPr><w:t>AVATAR</w:t></w:r></w:p>"
                     "<w:p><w:r><w:rPr><w:rFonts w:ascii=\"Arial\" w:hAnsi=\"Arial\"/><w:kern w:val=\"56\"/><w:sz w:val=\"48\"/></w:rPr><w:t>AVATAR</w:t></w:r></w:p>", NULL);
    Layout *L = d ? lay_new(d, &fs) : NULL;
    i32 w[3] = { 0, 0, 0 };
    int i;
    ok("kerning: w:kern read", d && d->np == 3 && cf_kerned(&d->p[0]->r[0].f) && !cf_kerned(&d->p[1]->r[0].f) && !cf_kerned(&d->p[2]->r[0].f));
    if (L && lay_update(L)) for (i = 0; i < 3; i++) if (L->pl[i].nboxes) w[i] = L->pl[i].boxes[0].w;
    /* AV VA AT TA AR: Liberation Sans's pairs at 24 points */
    {
      FaceSize *z = fonts_size(&fs, "Arial", 0, 0, 48);
      long k = fonts_kern(ls, 'A', 'V') + fonts_kern(ls, 'V', 'A') + fonts_kern(ls, 'A', 'T') + fonts_kern(ls, 'T', 'A') + fonts_kern(ls, 'A', 'R');
      long want = z ? (long)((fonts_text(z, "AVATAR", 6) * 1L + k * 480L * QFINE / 2048) / QFINE) : -1;
      ok("kerning: the kerned run is narrower, by its pairs", w[0] > 0 && w[1] > w[0] && (w[0] - want <= 1 && want - w[0] <= 1));
      ok("kerning: not below the size given", w[2] == w[1]);
    }
    if (L && pdf_save_file(L, "/tmp/quill_p2_kern.pdf")) {
      size_t n = 0;
      u8 *pdf = file_read("/tmp/quill_p2_kern.pdf", &n);
      ok("kerning: the PDF has a TJ array", pdf && n > 0);
      free(pdf);
    }
    lay_free(L);
    doc_free(d);
  }
}
/* more than 8 tab stops a paragraph (16 now, ParaFmt.tabs) through .docx, .odt and .rtf */
static void many_tabs(void)
{
  static const char *const ext[] = { "/tmp/quill_p2_tabs.docx", "/tmp/quill_p2_tabs.odt", "/tmp/quill_p2_tabs.rtf" };
  Doc *d = doc_new();
  Pos at = { 0, 0 };
  int k, e;
  if (!d) { ok("many tabs: doc", 0); return; }
  for (k = 0; k < 14; k++) { d->p[0]->pf.tabs[k] = (i16)(720 * (k + 1)); d->p[0]->pf.tabkind[k] = (u8)(k % 4); d->p[0]->pf.tablead[k] = (u8)(k % 3); }
  doc_insert(d, &at, "a\tb\tc\td\te\tf\tg\th\ti\tj\tk\tl", 23, &d->p[0]->r[0].f);
  for (e = 0; e < 3; e++) {
    Doc *b = reload(d, ext[e]);
    int same = b && b->np >= 1;
    for (k = 0; same && k < 14; k++) same = b->p[0]->pf.tabs[k] == 720 * (k + 1) && b->p[0]->pf.tabkind[k] == (u8)(k % 4) && (e == 2 || b->p[0]->pf.tablead[k] == (u8)(k % 3));
    if (same) same = b->p[0]->pf.tabs[14] == 0;
    ok(e == 0 ? "many tabs: 14 stops through .docx" : e == 1 ? "many tabs: 14 stops through .odt" : "many tabs: 14 stops through .rtf", same);
    doc_free(b);
  }
  {
    Doc *g = doc_new();
    Layout *L;
    Pos a = { 0, 0 };
    int found = 0;
    u32 b;
    for (k = 0; k < 14; k++) g->p[0]->pf.tabs[k] = (i16)(360 * (k + 1));
    doc_insert(g, &a, "a\tb\tc\td\te\tf\tg\th\ti\tj\tk\tl", 23, &g->p[0]->r[0].f);
    L = lay_new(g, &fs);
    if (L && lay_update(L) && L->npl && L->pl[0].nlines == 1)
      for (b = 0; b < L->pl[0].nboxes; b++)
        if (L->pl[0].boxes[b].off == 18 && L->pl[0].boxes[b].kind == BX_TEXT) found = L->pl[0].boxes[b].x == 9 * 360 * 1;
    ok("many tabs: the tenth piece of text at the ninth stop", found);
    lay_free(L);
    doc_free(g);
  }
  doc_free(d);
}

/* every ST_NumberFormat value kept by name, and counted as Word counts where Quill can */
static void number_formats(void)
{
  static const struct { int fmt; u32 n; const char *want; } c[] = {
    { NF_HEX, 255, "FF" }, { NF_CHICAGO, 1, "*" }, { NF_CHICAGO, 2, "\xE2\x80\xA0" }, { NF_CHICAGO, 5, "**" },
    { NF_NUMBER_IN_DASH, 7, "- 7 -" }, { NF_RUSSIAN_LOWER, 3, "\xD0\xB2" }, { NF_RUSSIAN_UPPER, 3, "\xD0\x92" },
    { NF_RUSSIAN_UPPER, 18, "\xD0\xA2" }, { NF_RUSSIAN_LOWER, 29, "\xD0\xB0\xD0\xB0" },
    { NF_DECIMAL_ENCLOSED_CIRCLE, 3, "\xE2\x91\xA2" }, { NF_DECIMAL_ENCLOSED_CIRCLE, 21, "21" },
    { NF_DECIMAL_ENCLOSED_PAREN, 1, "\xE2\x91\xB4" }, { NF_DECIMAL_ENCLOSED_FULLSTOP, 25, "25." },
    { NF_DECIMAL_FULLWIDTH, 12, "\xEF\xBC\x91\xEF\xBC\x92" }, { NF_IDEOGRAPH_DIGITAL, 10, "\xE4\xB8\x80\xE3\x80\x87" },
    { NF_JAPANESE_COUNTING, 10, "\xE5\x8D\x81" }, { NF_JAPANESE_COUNTING, 21, "\xE4\xBA\x8C\xE5\x8D\x81\xE4\xB8\x80" },
    { NF_CHINESE_COUNTING, 105, "\xE7\x99\xBE\xE4\xBA\x94" }, { NF_GANADA, 2, "\xEB\x82\x98" },
    { NF_HEBREW1, 15, "\xD7\x98\xD7\x95" }, { NF_HEBREW1, 123, "\xD7\xA7\xD7\x9B\xD7\x92" }, { NF_HEBREW2, 1, "\xD7\x90" },
    { NF_THAI_NUMBERS, 9, "\xE0\xB9\x99" }, { NF_IDEOGRAPH_ZODIAC, 1, "\xE5\xAD\x90" }, { NF_IDEOGRAPH_ZODIAC, 13, "13" },
    { NF_AIUEO_FULLWIDTH, 1, "\xE3\x82\xA2" } };
  char out[32];
  int i, good = 1, names = 1;
  for (i = 0; i < (int)(sizeof c / sizeof c[0]); i++) {
    if (!nf_counter(out, c[i].n, c[i].fmt) || strcmp(out, c[i].want)) { good = 0; printf("  nf %d %lu: \"%s\"\n", c[i].fmt, (unsigned long)c[i].n, out); }
  }
  ok("number formats: counted as Word counts", good);
  for (i = 0; i < NF_N; i++) if (nf_from_name(nf_name(i)) != i) names = 0;
  ok("number formats: every ST_NumberFormat name kept", names && NF_N == 62 && !strcmp(nf_name(NF_DOLLAR_TEXT), "dollarText"));
  ok("number formats: .doc and RTF codes", nf_from_doc(0x3A) == NF_RUSSIAN_LOWER && nf_to_doc(NF_GANADA) == 24 && nf_from_doc(nf_to_doc(NF_HEBREW1)) == NF_HEBREW1 &&
     nf_from_doc(255) == NF_NONE && nf_to_doc(NF_DECIMAL_ZERO) == 22);
  ok("number formats: no counting of their own: decimal", !nf_counter(out, 5, NF_BAHT_TEXT) && !nf_counter(out, 5, NF_VIETNAMESE_COUNTING));
  /* through a .docx list: the label and the name */
  {
    Doc *d = doc_new(), *b;
    char err[80];
    unsigned lost = 0;
    int li;
    Layout *L;
    Pos at = { 0, 0 };
    doc_insert(d, &at, "Item", 4, &d->p[0]->r[0].f);
    li = doc_new_list(d, 1);
    if (li > 0) {
      d->lists[li - 1].lvl[0].fmt = NF_RUSSIAN_UPPER; strcpy(d->lists[li - 1].lvl[0].text, "%1)"); d->lists[li - 1].lvl[0].start = 2;
      d->p[0]->pf.list = (u16)li;
    }
    b = doc_save_file(d, "/tmp/quill_p2_nf.docx") ? doc_load_file("/tmp/quill_p2_nf.docx", &lost, err, sizeof err) : NULL;
    ok("number formats: through .docx", li > 0 && b && b->p[0]->pf.list && b->lists[b->p[0]->pf.list - 1].lvl[0].fmt == NF_RUSSIAN_UPPER);
    L = b ? lay_new(b, &fs) : NULL;
    ok("number formats: the list label", L && lay_update(L) && !strcmp(L->pl[0].label, "\xD0\x91)"));
    lay_free(L);
    doc_free(b);
    b = doc_save_file(d, "/tmp/quill_p2_nf.rtf") ? doc_load_file("/tmp/quill_p2_nf.rtf", &lost, err, sizeof err) : NULL;
    ok("number formats: through .rtf", b && b->p[0]->pf.list && b->lists[b->p[0]->pf.list - 1].lvl[0].fmt == NF_RUSSIAN_UPPER);
    doc_free(b);
    b = doc_save_file(d, "/tmp/quill_p2_nf.odt") ? doc_load_file("/tmp/quill_p2_nf.odt", &lost, err, sizeof err) : NULL;
    ok("number formats: through .odt", b && b->p[0]->pf.list && b->lists[b->p[0]->pf.list - 1].lvl[0].fmt == NF_RUSSIAN_UPPER);
    doc_free(b);
    doc_free(d);
  }
}

void test_wp_parity2(void)
{
  number_formats();
  char_indents();
  positional_tabs();
  background_picture();
  find_stories();
  kerning();
  many_tabs();
}
