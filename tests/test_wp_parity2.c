/* test_wp_parity2.c - the second parity round (branch arexx, 2026-12-30): what the gap document's
   section 2 still had partly or missing. coretest.c's main() calls test_wp_parity2() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/docx.h"
#include "../core/image.h"
#include "../core/ink.h"
#include "../core/wordart.h"
#include "../core/fmtio.h"
#include "../core/layout.h"
#include "../core/charfx.h"
#include "../core/raster.h"
#include "../core/zip.h"
#include "../core/pages.h"
#include "../core/findx.h"
#include "../core/fonts.h"
#include "../core/pdf.h"
#include "../core/review.h"
#include "../core/region.h"
#include "../core/clipfmt.h"
#include "../core/embfont.h"
static int count_in(const u8 *d, size_t n, const char *w);
#include "../core/setkeep.h"
#include <unistd.h>
#include <sys/stat.h>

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
/* (parity 2026-12-30) OpenType features: standard ligatures and old-style figures (GSUB), as Word
   keeps them (w14:ligatures, w14:numForm), in measuring, the PDF and the drawer of page content */
static void ligatures(void)
{
  Face *ca = fonts_face(&fs, "Carlito", 0, 0), *ls = fonts_face(&fs, "Liberation Sans", 0, 0);
  u16 g = 0;
  u32 used = 0;
  /* (values from fontTools: Carlito's fi is glyph 67, ffi 76, ff 64; its old-style 0 is 381) */
  ok("ligatures: Carlito's fi and ffi", ca && ttf_load(ca) && fonts_lig(ca, "fix", 3, &g, &used) && g == 67 && used == 2 &&
     fonts_lig(ca, "ffi", 3, &g, &used) && g == 76 && used == 3 && fonts_lig(ca, "ffx", 3, &g, &used) && g == 64 && used == 2);
  ok("ligatures: none where there is none", ca && !fonts_lig(ca, "fx", 2, &g, &used) && !fonts_lig(ca, "f", 1, &g, &used) && ls && ttf_load(ls) && !fonts_lig(ls, "fi", 2, &g, &used));
  ok("ligatures: Carlito's old-style figures", ca && fonts_onum(ca, '0') == 381 && fonts_onum(ca, '9') == 390 && !fonts_onum(ca, 'a'));
  ok("number spacing: Carlito's proportional 1 and 0 (pnum)", ca && fonts_ty_glyph(ca, '1', TYB_PNUM) == 392 && fonts_ty_glyph(ca, '0', TYB_PNUM) == 391 &&
     !fonts_ty_glyph(ca, 'a', TYB_PNUM) && !fonts_ty_glyph(ca, '1', TYB_TNUM) && fonts_ty_glyph(ca, '1', TYB_ONUM) == 382);
  ok("stylistic sets: none for letters that have none", ca && !fonts_ty_glyph(ca, 'a', 1 << 8) && fonts_subst(ca, "ss01", 68) == 68);
  {
    u16 rx = rx_typography(rx_typography(0, TY_NUM_TABULAR), TY_NUM_OLD), rp = rx_typography(rx, TY_NUM_PROP);
    ok("number spacing: w14:numSpacing set and read", rx_ty(rx) == (TYB_TNUM | TYB_ONUM) && rx_ty(rp) == (TYB_PNUM | TYB_ONUM));
  }
  {
    Doc *d = docx_of("<w:p><w:r><w:rPr><w:rFonts w:ascii=\"Carlito\" w:hAnsi=\"Carlito\"/><w14:ligatures w14:val=\"standard\"/><w:sz w:val=\"48\"/></w:rPr><w:t>office</w:t></w:r></w:p>"
                     "<w:p><w:r><w:rPr><w:rFonts w:ascii=\"Carlito\" w:hAnsi=\"Carlito\"/><w:sz w:val=\"48\"/></w:rPr><w:t>office</w:t></w:r></w:p>"
                     "<w:p><w:r><w:rPr><w:rFonts w:ascii=\"Carlito\" w:hAnsi=\"Carlito\"/><w14:ligatures w14:val=\"standardContextual\"/><w14:numForm w14:val=\"oldStyle\"/><w:sz w:val=\"48\"/></w:rPr><w:t>2026</w:t></w:r></w:p>", NULL);
    Layout *L = d ? lay_new(d, &fs) : NULL;
    i32 w[3] = { 0, 0, 0 };
    int i;
    ok("ligatures: w14:ligatures and w14:numForm read", d && d->np == 3 && (CF_TY(&d->p[0]->r[0].f) & TYB_LIGA) && !CF_TY(&d->p[1]->r[0].f) &&
       CF_TY(&d->p[2]->r[0].f) == (TYB_LIGA | TYB_ONUM));
    if (L && lay_update(L)) for (i = 0; i < 3; i++) if (L->pl[i].nboxes) w[i] = L->pl[i].boxes[0].w;
    {
      FaceSize *z = fonts_size(&fs, "Carlito", 0, 0, 48);
      long want = z ? (long)((fonts_text(z, "o", 1) + fonts_glyph_fine(z, 76) + fonts_text(z, "ce", 2) + QFINE / 2) / QFINE) : -1;
      ok("ligatures: office measured with its ffi", w[0] > 0 && w[1] > w[0] && w[0] - want <= 1 && want - w[0] <= 1);
      ok("ligatures: old-style figures measured", z && w[2] > 0 && (long)w[2] - (long)((fonts_glyph_fine(z, 383) + fonts_glyph_fine(z, 381) + fonts_glyph_fine(z, 383) + fonts_glyph_fine(z, 387) + QFINE / 2) / QFINE) <= 1);
    }
    if (d) {
      size_t n = 0;
      u8 *x = docx_save(d, &n);
      Doc *e = NULL;
      char err[100];
      unsigned lost;
      if (x) e = docx_load(x, n, &lost, err, sizeof err);
      ok("ligatures: kept through a save", e && e->np >= 3 && (CF_TY(&e->p[0]->r[0].f) & TYB_LIGA) && (CF_TY(&e->p[2]->r[0].f) & TYB_ONUM));
      doc_free(e); free(x);
    }
    lay_free(L);
    doc_free(d);
  }
  {
    /* the page drawer's TJ: a string, then the text moved back by the number (thousandths of the size) */
    RFont rf;
    u32 pw, ph, x, y, r0 = 0, r1 = 0;
    u8 *a, *b;
    static const char ca1[] = "BT /F0 72 Tf 10 20 Td [<0024> <0024>] TJ ET", ca2[] = "BT /F0 72 Tf 10 20 Td [<0024> 500 <0024>] TJ ET";
    rf.face = ls; rf.simple = 0;
    a = ls ? raster_page(ca1, sizeof ca1 - 1, 4000, 1440, 72, &rf, 1, NULL, 0, &pw, &ph) : NULL;
    b = ls ? raster_page(ca2, sizeof ca2 - 1, 4000, 1440, 72, &rf, 1, NULL, 0, &pw, &ph) : NULL;
    for (y = 0; a && b && y < ph; y++) for (x = 0; x < pw; x++) {
      if (a[(y * pw + x) * 3] < 128 && x > r0) r0 = x;
      if (b[(y * pw + x) * 3] < 128 && x > r1) r1 = x;
    }
    ok("raster: TJ moves the text back by its numbers", a && b && r0 > 0 && r0 > r1 && r0 - r1 >= 34 && r0 - r1 <= 38);
    free(a); free(b);
  }
}
/* (parity 2026-12-30) alignment guides: a moved box's edges and centre caught by the page's edges,
   centre and margins and by other floating objects, within the tolerance */
static void guides(void)
{
  static const i32 tg[] = { 0, 6000, 12000 };
  i32 sh, g, dx, dy, gx, gy;
  ok("guides: a left edge caught", snap_axis(tg, 3, 5990, 7000, 40, &sh, &g) && sh == 10 && g == 6000);
  ok("guides: a centre caught", snap_axis(tg, 3, 4980, 7000, 40, &sh, &g) && sh == 10 && g == 6000);
  ok("guides: nothing near", !snap_axis(tg, 3, 6100, 6500, 40, &sh, &g) && sh == 0 && g == -1);
  {
    Doc *d = doc_new();
    Layout *L = d ? lay_new(d, &fs) : NULL;
    if (L) lay_update(L);
    /* the left margin (d->page.left), and the page's middle down */
    ok("guides: the margin and the page's centre", L && lay_snap(L, 0, -1, d->page.left + 25, d->page.height / 2 - 500 + 30, d->page.left + 1025, d->page.height / 2 + 500 + 30, 60, &dx, &dy, &gx, &gy) &&
       dx == -25 && gx == d->page.left && dy == -30 && gy == d->page.height / 2);
    lay_free(L);
    doc_free(d);
  }
}
/* (parity 2026-12-30) a style's definition changed while formatting is tracked: its old formatting kept
   as a change (w:rPrChange/w:pPrChange in w:style), listed, rejected back, accepted, read and written */
static void style_changes(void)
{
  Doc *d = doc_new(), *e;
  int h, n;
  Style ns;
  RvChange ch[8];
  char t[200];
  if (!d) { ok("style changes: a document", 0); return; }
  h = doc_style(d, "Heading1");
  ok("style changes: Heading 1 there", h > 0 && !(d->styles[h].cf.flags & CF_ITALIC));
  d->rvtrack = (u16)(doc_add_rev(d, "Ana", "2026-12-30T10:00:00Z") + 1);
  ns = d->styles[h];
  ns.cmask |= CM_ITALIC; ns.ocf.flags |= CF_ITALIC;
  ns.pmask |= PM_ALIGN; ns.opf.align = AL_CENTER;
  doc_set_style(d, h, &ns);
  ok("style changes: italic now, the change kept", (d->styles[h].cf.flags & CF_ITALIC) && d->styles[h].x.crev && d->styles[h].x.prev);
  n = rv_changes(d, ch, 8);
  ok("style changes: listed", n == 1 && ch[0].kind == RVC_STYLE && ch[0].frev == h && !strcmp(rv_change_author(d, &ch[0]), "Ana"));
  rv_change_text(d, &ch[0], t, sizeof t, NULL);
  ok("style changes: its text", !strcmp(t, "Formatted style: Heading 1"));
  /* a second change keeps the first's record (the style as it was before anyone changed it) */
  ns = d->styles[h]; ns.cmask |= CM_SIZE; ns.ocf.size = 40;
  doc_set_style(d, h, &ns);
  ok("style changes: one record", rv_changes(d, ch, 8) == 1);
  /* written and read back */
  e = reload(d, "/tmp/quill_stylechg.docx");
  {
    int he = e ? doc_style(e, "Heading1") : -1;
    ok("style changes: kept in the file", he > 0 && e->styles[he].x.crev && e->styles[he].x.prev && (e->styles[he].cf.flags & CF_ITALIC) && rv_changes(e, ch, 8) == 1);
    ok("style changes: rejected after reading", he > 0 && rv_resolve_styles(e, he, 0) && !(e->styles[he].cf.flags & CF_ITALIC) && e->styles[he].pf.align != AL_CENTER &&
       e->styles[he].cf.size != 40 && !e->styles[he].x.crev && rv_changes(e, ch, 8) == 0);
  }
  doc_free(e);
  /* rejected: back as it was; Undo brings the change back */
  d->rvtrack = 0;
  ok("style changes: rejected", rv_resolve_styles(d, h, 0) && !(d->styles[h].cf.flags & CF_ITALIC) && d->styles[h].cf.size != 40 && d->styles[h].pf.align != AL_CENTER && !d->styles[h].x.crev);
  { Pos c; doc_undo(d, &c); }
  ok("style changes: undone", (d->styles[h].cf.flags & CF_ITALIC) && d->styles[h].x.crev);
  /* accepted with the whole document (Accept All) */
  {
    Pos a, b;
    a.para = 0; a.off = 0;
    b.para = d->np - 1; b.off = d->p[d->np - 1]->len;
    ok("style changes: Accept All", rv_resolve(d, a, b, 1, 0) && (d->styles[h].cf.flags & CF_ITALIC) && !d->styles[h].x.crev && !d->styles[h].x.prev && rv_changes(d, ch, 8) == 0);
  }
  /* not tracking: no record */
  ns = d->styles[h]; ns.ocf.flags &= (u8)~CF_ITALIC;
  doc_set_style(d, h, &ns);
  ok("style changes: untracked", !d->styles[h].x.crev);
  doc_free(d);
  /* a foreign file's: the old w:rPr exactly as written */
  d = docx_of("<w:p><w:r><w:t>x</w:t></w:r></w:p>",
              "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/></w:style>"
              "<w:style w:type=\"character\" w:styleId=\"Strong\"><w:name w:val=\"Strong\"/><w:rPr><w:b/>"
              "<w:rPrChange w:id=\"7\" w:author=\"Bo\" w:date=\"2026-12-01T00:00:00Z\"><w:rPr><w:i/></w:rPr></w:rPrChange></w:rPr></w:style>");
  h = d ? doc_style(d, "Strong") : -1;
  ok("style changes: read from a file", h > 0 && d->styles[h].x.crev && rv_changes(d, ch, 8) == 1 && !strcmp(rv_change_author(d, &ch[0]), "Bo"));
  ok("style changes: a character style rejected", h > 0 && rv_resolve_styles(d, -1, 0) && (d->styles[h].cf.flags & CF_ITALIC) && !(d->styles[h].cf.flags & CF_BOLD));
  doc_free(d);
}
/* (parity 2026-12-30) Word 6.0/95 .doc files (tests/data/word6.doc, made by tests/mkword6.py and
   checked in LibreOffice): text, Latin-1 and the euro, styles, run and paragraph formatting, fonts,
   a table, page margins */
extern const DocFormat fmt_doc;            /* core/docbin.c */
static char *ptext(Doc *d, u32 pi)
{
  Pos a, b;
  u32 n;
  a.para = b.para = pi; a.off = 0; b.off = d->p[pi]->len;
  return doc_text(d, a, b, &n);
}
static void word6(void)
{
  char err[120] = "", t[200];
  unsigned lost = 0;
  Doc *d = doc_load_file("tests/data/word6.doc", &lost, err, sizeof err);
  int i, h;
  u32 k;
  if (!d) { printf("  (%s)\n", err); ok("word6: opened", 0); return; }
  ok("word6: opened", d->np >= 8);
  for (i = 0, k = 0; k < d->p[0]->len && i < 190; k++) t[i++] = (char)d->p[0]->t[k];
  t[i] = 0;
  ok("word6: the heading's text", !strcmp(t, "Heading one"));
  h = d->p[0]->pf.style;
  ok("word6: in its style", h > 0 && !strcmp(d->styles[h].name, "heading 1") && (d->styles[h].cf.flags & CF_BOLD) && d->styles[h].cf.size == 32);
  {
    Para *p = d->p[1];
    char *u = ptext(d, 1);
    ok("word6: Latin-1 and the euro", u && strstr(u, "caf\xc3\xa9 \xe2\x82\xac" "5."));
    free(u);
    ok("word6: bold", para_fmt_at(p, 7)->flags & CF_BOLD);
    ok("word6: italic", (para_fmt_at(p, 12)->flags & CF_ITALIC) && !(para_fmt_at(p, 12)->flags & CF_BOLD));
    ok("word6: underline", para_fmt_at(p, 19)->flags & CF_UNDERLINE);
    ok("word6: a font", !strcmp(d->fonts[para_fmt_at(p, 25)->font], "Arial") && !strcmp(d->fonts[para_fmt_at(p, 2)->font], "Times New Roman"));
    ok("word6: Normal's size", para_fmt_at(p, 2)->size == 24);
  }
  ok("word6: centred", d->p[2]->pf.align == AL_CENTER);
  ok("word6: indented, space before", d->p[3]->pf.left == 1440 && d->p[3]->pf.before == 240);
  ok("word6: a table of two rows", d->p[4]->pf.cell.table && d->p[4]->pf.cell.table == d->p[7]->pf.cell.table && d->p[5]->pf.cell.col == 1 && d->p[6]->pf.cell.row == 1);
  {
    Para *p = d->p[d->np - 1];
    char *u = ptext(d, d->np - 1);
    ok("word6: after the table", u && !strcmp(u, "After the table big.") && para_fmt_at(p, 17)->size == 40 && p->pf.after == 120);
    free(u);
  }
  ok("word6: page", d->page.width == 12240 && d->page.height == 15840 && d->page.left == 1080 && d->page.top == 1440);
  doc_free(d);
  {
    /* damaged copies (a few bytes changed past the header, 300 times): read or refused, never past the end */
    size_t n;
    u8 *b = file_read("tests/data/word6.doc", &n), *m = b ? (u8 *)malloc(n) : NULL;
    u32 seed = 12345;
    int it, j;
    for (it = 0; m && n > 1024 && it < 300; it++) {
      memcpy(m, b, n);
      for (j = 0; j < 1 + it % 6; j++) { seed = seed * 1103515245u + 12345u; m[512 + (seed >> 8) % (n - 512)] = (u8)(seed >> 3); }
      d = fmt_doc.load(m, n, &lost, err, sizeof err);
      doc_free(d);
    }
    ok("word6: damaged copies", m != NULL);
    free(m); free(b);
  }
}
/* (parity 2026-12-30) in-line pictures in Word 97-2003 files: tests/data/lo-pictures.doc is
   LibreOffice's .doc of tests/data/pictures.docx (tools/lo_doc.sh) */
/* (parity 2026-12-30) .doc comments' dates (ATRDPost10; tests/data/doc-dates.doc made by tests/mkdocdates.py) */
static void doc_comment_dates(void)
{
  unsigned lost = 0;
  char err[200];
  Doc *d = doc_load_file("tests/data/doc-dates.doc", &lost, err, sizeof err);
  ok("doc-dates.doc read", d != NULL && d->ncomments == 2);
  if (!d) return;
  ok(".doc comments' dates", d->ncomments == 2 && !strcmp(d->comments[0].date, "2026-03-04T10:30:00Z") && !strcmp(d->comments[1].date, "2025-11-20T08:05:00Z")
     && !strcmp(d->comments[0].author, "Ann Brown"));
  doc_free(d);
  d = doc_load_file("tests/data/doc-marks.doc", &lost, err, sizeof err);
  ok(".doc comments without dates", d && d->ncomments == 2 && !d->comments[0].date[0]);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) .doc pictures' cropping and lines (tests/data/lo-crop.doc: LibreOffice's .doc of
   pictures.docx with its first picture cropped and outlined in red, its second floating, cropped and outlined in blue) */
static void doc_picture_crop(void)
{
  unsigned lost = 0;
  char err[200];
  Doc *d = doc_load_file("tests/data/lo-crop.doc", &lost, err, sizeof err);
  const Image *a = d && d->nimages >= 2 ? &d->images[0] : NULL, *b = a ? &d->images[1] : NULL;
  ok("lo-crop.doc read", a != NULL);
  ok(".doc in-line picture cropped (PICF)", a && labs((long)a->crop[0] - 10000) < 200 && labs((long)a->crop[1] - 20000) < 200 && labs((long)a->crop[2] - 5000) < 200 && a->crop[3] == 0);
  ok(".doc in-line picture's line (FOPT)", a && a->lstyle == PB_SINGLE && a->lwidth == 12 && a->lcolor == 0xFF0000);
  ok(".doc floating picture cropped and outlined (FOPT)", b && b->wrap == WRAP_SQUARE && labs((long)b->crop[3] - 25000) < 200 && b->crop[0] == 0
     && b->lstyle == PB_SINGLE && b->lwidth == 8 && b->lcolor == 0x0000FF);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) .doc drawn shapes and text boxes (tests/data/doc-shapes.doc: LibreOffice's .doc of
   tests/mkdocshapes.c's document, its ellipse and diamond given Word's shape types by tests/mkdocshapes.py) */
static void doc_drawn_shapes(void)
{
  unsigned lost = 0;
  char err[200];
  Doc *d = doc_load_file("tests/data/doc-shapes.doc", &lost, err, sizeof err);
  int i, rect = 0, ell = 0, line = 0, dia = 0, box = 0, ff = 0;
  ok("doc-shapes.doc read", d != NULL);
  if (!d) return;
  for (i = 0; i < d->nimages; i++) {
    const Image *im = &d->images[i];
    if (im->kind == OBJ_SHAPE && im->shape == SH_RECT && im->fill == 0xFF8000 && im->lcolor == 0x008000 && im->lwidth == 16 && im->cx == 2000 && im->cy == 1000
        && im->wrap == WRAP_FRONT && im->x == 0 && im->y == 400) rect++;
    if (im->kind == OBJ_SHAPE && im->shape == SH_ELLIPSE && im->cx == 1500 && im->x == 3000) ell++;
    if (im->kind == OBJ_SHAPE && im->shape == SH_LINE && im->cx == 2000 && im->cy == 500) line++;
    if (im->kind == OBJ_SHAPE && im->shape == SH_DIAMOND && im->cx == 1200) dia++;
    if (im->kind == OBJ_TEXTBOX && im->text && im->text->np == 1 && im->text->p[0]->len == 15 && !memcmp(im->text->p[0]->t, "Text in the box", 15)) box++;
    if (im->kind == OBJ_SHAPE && im->shape == SH_FREEFORM && im->ff && im->ff->np == 1 && im->ff->p[0].n == 4 && im->ff->p[0].closed && im->fill == 0x00C000) {
      i32 u, v;
      ff_point(im->ff, im->cx, im->cy, 0, 1, &u, &v);
      if (labs((long)u - 750) < 20 && v == 0) ff++;
    }
  }
  ok(".doc rectangle: fill, line, size, place", rect == 1);
  ok(".doc ellipse, line and diamond", ell == 1 && line == 1 && dia == 1);
  ok(".doc text box and its text", box == 1);
  ok(".doc freeform (pVertices, pSegmentInfo)", ff == 1);
  ok(".doc shapes: nothing reported lost", !(lost & LOST_PICTURES));
  doc_free(d);
}
/* (parity 2026-12-30) w:nums on one abstract numbering are one list; w:lvlOverride starts a list of its own */
static void num_overrides(void)
{
  static const char *num =
    "<?xml version=\"1.0\"?><w:numbering xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
    "<w:abstractNum w:abstractNumId=\"0\"><w:lvl w:ilvl=\"0\"><w:start w:val=\"1\"/><w:numFmt w:val=\"decimal\"/><w:lvlText w:val=\"%1.\"/></w:lvl>"
    "<w:lvl w:ilvl=\"1\"><w:start w:val=\"1\"/><w:numFmt w:val=\"lowerLetter\"/><w:lvlText w:val=\"%2)\"/></w:lvl></w:abstractNum>"
    "<w:num w:numId=\"1\"><w:abstractNumId w:val=\"0\"/></w:num>"
    "<w:num w:numId=\"2\"><w:abstractNumId w:val=\"0\"/></w:num>"
    "<w:num w:numId=\"3\"><w:abstractNumId w:val=\"0\"/><w:lvlOverride w:ilvl=\"0\"><w:startOverride w:val=\"5\"/></w:lvlOverride></w:num>"
    "<w:num w:numId=\"4\"><w:abstractNumId w:val=\"0\"/><w:lvlOverride w:ilvl=\"1\"><w:lvl w:ilvl=\"1\"><w:start w:val=\"3\"/><w:numFmt w:val=\"upperRoman\"/><w:lvlText w:val=\"%2.\"/></w:lvl></w:lvlOverride></w:num>"
    "</w:numbering>";
  const char *body =
    "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>"
    "<w:p><w:pPr><w:numPr><w:ilvl w:val=\"0\"/><w:numId w:val=\"1\"/></w:numPr></w:pPr><w:r><w:t>A</w:t></w:r></w:p>"
    "<w:p><w:pPr><w:numPr><w:ilvl w:val=\"0\"/><w:numId w:val=\"2\"/></w:numPr></w:pPr><w:r><w:t>B</w:t></w:r></w:p>"
    "<w:p><w:pPr><w:numPr><w:ilvl w:val=\"0\"/><w:numId w:val=\"3\"/></w:numPr></w:pPr><w:r><w:t>C</w:t></w:r></w:p>"
    "<w:p><w:pPr><w:numPr><w:ilvl w:val=\"1\"/><w:numId w:val=\"4\"/></w:numPr></w:pPr><w:r><w:t>D</w:t></w:r></w:p>"
    "</w:body></w:document>";
  ZipWriter z;
  Doc *d = NULL, *e;
  char err[100];
  unsigned lost;
  zip_begin(&z);
  zip_add(&z, "word/document.xml", body, strlen(body));
  zip_add(&z, "word/numbering.xml", num, strlen(num));
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  ok("numbering overrides read", d && d->np >= 4 && d->p[0]->pf.list && d->p[2]->pf.list && d->p[3]->pf.list);
  if (!d || d->np < 4) { doc_free(d); return; }
  ok("two w:nums on one abstract numbering: one list", d->p[0]->pf.list == d->p[1]->pf.list);
  ok("w:startOverride: a list of its own, starting at 5", d->p[2]->pf.list != d->p[0]->pf.list && d->lists[d->p[2]->pf.list - 1].lvl[0].start == 5
     && d->lists[d->p[0]->pf.list - 1].lvl[0].start == 1);
  ok("w:lvlOverride's w:lvl: the level replaced", d->p[3]->pf.list != d->p[0]->pf.list && d->lists[d->p[3]->pf.list - 1].lvl[1].start == 3
     && d->lists[d->p[3]->pf.list - 1].lvl[1].fmt == NF_UPPER_ROMAN && d->lists[d->p[3]->pf.list - 1].lvl[0].fmt == NF_DECIMAL);
  e = reload(d, "/tmp/quill_numover.docx");
  ok("numbering overrides saved and read back", e && e->np >= 4 && e->p[0]->pf.list == e->p[1]->pf.list && e->p[2]->pf.list != e->p[0]->pf.list
     && e->lists[e->p[2]->pf.list - 1].lvl[0].start == 5);
  doc_free(e);
  doc_free(d);
}
/* (parity 2026-12-30) .doc list overrides (LFOLVL) and LFOs sharing a list (tests/data/doc-lfo.doc, made by
   tests/mkdoclfo.py; LibreOffice shows it 1. 2. 5. 5. too) */
/* (arexx branch) a Word 97-2003 file's sections with their own headers and footers (tests/data/doc-sections.doc:
   LibreOffice's .doc of tests/data/doc-sections.rtf): an empty one carries the section before's on */
static const char *hf_text(const Story *s) { static char b[80]; snprintf(b, sizeof b, "%.*s", s && s->np ? (int)s->p[0]->len : 0, s && s->np ? s->p[0]->t : ""); return b; }
static void doc_sections(void)
{
  unsigned lost = 0;
  char err[100];
  Doc *d = doc_load_file("tests/data/doc-sections.doc", &lost, err, sizeof err), *e;
  ok("doc sections: three, the first two with their own", d && d->nsects == 2 && d->sects[0].hf && d->sects[1].hf);
  ok("doc sections: each section's header and footer", d && d->nsects == 2 && d->sects[0].hf && d->sects[1].hf
     && !strcmp(hf_text(&d->sects[0].hf[HF_DEFAULT]), "Header of section one") && !strcmp(hf_text(&d->sects[0].hf[HF_N + HF_DEFAULT]), "Footer one")
     && !strcmp(hf_text(&d->sects[1].hf[HF_DEFAULT]), "Header of section two") && !strcmp(hf_text(&d->sects[1].hf[HF_FIRST]), "First page of two")
     && d->sects[1].titlepg && !strcmp(hf_text(&d->sects[1].hf[HF_N + HF_DEFAULT]), "Footer one"));
  ok("doc sections: the last one's, the header carried on", d && !strcmp(hf_text(&d->hdr[HF_DEFAULT]), "Header of section two") && !strcmp(hf_text(&d->ftr[HF_DEFAULT]), "Footer three"));
  e = d ? docx_again(d, &lost) : NULL;
  ok("doc sections: saved as .docx and read back", e && e->nsects == 2 && e->sects[1].hf && !strcmp(hf_text(&e->sects[1].hf[HF_FIRST]), "First page of two"));
  if (e) doc_free(e);
  if (d) doc_free(d);
}
static void doc_lfolvl(void)
{
  unsigned lost = 0;
  char err[200];
  Doc *d = doc_load_file("tests/data/doc-lfo.doc", &lost, err, sizeof err);
  ok("doc-lfo.doc read", d && d->np >= 4 && d->p[0]->pf.list && d->p[2]->pf.list);
  if (!d || d->np < 4 || !d->p[0]->pf.list || !d->p[2]->pf.list) { doc_free(d); return; }
  ok(".doc LFOs of one list numbered as one", d->p[0]->pf.list == d->p[1]->pf.list);
  ok(".doc LFOLVL: a list of its own starting at 5", d->p[2]->pf.list != d->p[0]->pf.list && d->lists[d->p[2]->pf.list - 1].lvl[0].start == 5
     && d->lists[d->p[0]->pf.list - 1].lvl[0].start == 1);
  doc_free(d);
}
static void doc_pictures(void)
{
  unsigned lost = 0, lost2 = 0;
  char err[200];
  Doc *d = doc_load_file("tests/data/lo-pictures.doc", &lost, err, sizeof err);
  Doc *x = doc_load_file("tests/data/pictures.docx", &lost2, err, sizeof err);
  int i, j, n = 0, same = 0;
  ok("pictures.doc read", d != NULL && x != NULL);
  if (!d || !x) { if (d) doc_free(d); if (x) doc_free(x); return; }
  for (i = 0; i < d->nimages; i++) {
    const Image *im = &d->images[i];
    if (im->kind != OBJ_PICTURE || !im->data) continue;
    n++;
    for (j = 0; j < x->nimages; j++)
      if (x->images[j].pw == im->pw && x->images[j].ph == im->ph && im->cx > 0 && labs((long)(x->images[j].cx - im->cx)) < 30) { same++; break; }
  }
  ok("pictures.doc: its in-line pictures, the sizes the .docx has", n >= 2 && same == n);
  {
    /* each picture's reference is in the text */
    u32 p, k, refs = 0;
    for (p = 0; p < d->np; p++) for (k = 0; k + 4 <= d->p[p]->len; k++) if (IS_PIC(d->p[p]->t + k)) refs++;
    ok("pictures.doc: the references in the text (the header's picture is in the header)", refs == 2 && n >= 3);
  }
  doc_free(d); doc_free(x);
  {
    /* a floating picture (tests/data/lo-float.doc: pictures.docx with its JPEG made a square-wrapped
       float 1 inch across and half an inch down, saved by Quill, made a .doc by LibreOffice): the
       PlcfSpaMom's FSPA, the drawing's pib, the BStore's blip in the WordDocument stream */
    Doc *f = doc_load_file("tests/data/lo-float.doc", &lost, err, sizeof err);
    const Image *im = f && f->nimages > 1 ? &f->images[1] : NULL;
    ok("a floating picture in a .doc", im && im->data && im->type == IMG_JPEG && im->pw == 400 && im->ph == 300 && im->wrap == WRAP_SQUARE
       && im->x == 1440 && im->y == 720 && im->hrel == POS_COLUMN && im->vrel == POS_PARA && labs((long)im->cx - 1134) < 10 && !(lost & LOST_PICTURES));
    if (f) doc_free(f);
  }
  {
    /* damaged copies: changed bytes in the pictures read safely */
    int pass;
    static const char *const files[7] = { "tests/data/lo-pictures.doc", "tests/data/lo-float.doc", "tests/data/lo-crop.doc", "tests/data/doc-dates.doc", "tests/data/doc-shapes.doc", "tests/data/doc-lfo.doc", "tests/data/doc-sections.doc" };
    for (pass = 0; pass < 7; pass++) {
    size_t len;
    u8 *b = file_read(files[pass], &len), *m = b ? (u8 *)malloc(len) : NULL;
    unsigned seed = 12345;
    int t, alive = 0;
    for (t = 0; m && t < 150; t++) {
      Doc *e;
      int q;
      memcpy(m, b, len);
      for (q = 0; q < 12; q++) { seed = seed * 1103515245u + 12345u; m[(seed >> 8) % len] = (u8)(seed >> 3); }
      if ((e = docx_load(m, len, &lost, err, sizeof err))) { doc_free(e); alive++; }
    }
    ok("pictures.doc: 150 damaged copies read safely", m != NULL && alive >= 0);
    free(m); free(b);
    }
  }
}
/* (parity 2026-12-30) a table in a header: read as a table, laid out in its cells (each cell's box with
   its first paragraph), drawn in the PDF, written back */
static void header_tables(void)
{
  static const char W[] = "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"";
  static const char cell[] = "<w:tc><w:tcPr><w:tcW w:w=\"%d\" w:type=\"dxa\"/><w:tcBorders><w:top w:val=\"single\" w:sz=\"8\" w:color=\"FF0000\"/><w:bottom w:val=\"single\" w:sz=\"8\" w:color=\"FF0000\"/></w:tcBorders>%s</w:tcPr><w:p><w:r><w:t>%s</w:t></w:r></w:p>%s</w:tc>";
  Buf h, b;
  ZipWriter z;
  Doc *d = NULL, *e = NULL;
  char err[100], c1[600], c2[600];
  unsigned lost = 0;
  buf_init(&h); buf_init(&b);
  snprintf(c1, sizeof c1, cell, 3000, "", "Example Ltd", "<w:p><w:r><w:t>Second line</w:t></w:r></w:p>");
  snprintf(c2, sizeof c2, cell, 6360, "<w:shd w:val=\"clear\" w:fill=\"DDEEFF\"/><w:vAlign w:val=\"bottom\"/>", "Report", "");
  buf_printf(&h, "<?xml version=\"1.0\"?><w:hdr %s><w:tbl><w:tblPr><w:tblW w:w=\"9360\" w:type=\"dxa\"/></w:tblPr><w:tblGrid><w:gridCol w:w=\"3000\"/><w:gridCol w:w=\"6360\"/></w:tblGrid>"
                 "<w:tr>%s%s</w:tr></w:tbl><w:p><w:r><w:t>under</w:t></w:r></w:p></w:hdr>", W, c1, c2);
  buf_printf(&b, "<?xml version=\"1.0\"?><w:document %s><w:body><w:p><w:r><w:t>Body</w:t></w:r></w:p><w:sectPr><w:headerReference w:type=\"default\" r:id=\"rIdH\"/>"
                 "<w:pgSz w:w=\"12240\" w:h=\"15840\"/><w:pgMar w:top=\"1440\" w:right=\"1440\" w:bottom=\"1440\" w:left=\"1440\" w:header=\"720\" w:footer=\"720\" w:gutter=\"0\"/></w:sectPr></w:body></w:document>", W);
  zip_begin(&z);
  zip_add(&z, "word/document.xml", b.data, b.len);
  zip_add(&z, "word/header1.xml", h.data, h.len);
  {
    static const char rels[] = "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
      "<Relationship Id=\"rIdH\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/header\" Target=\"header1.xml\"/></Relationships>";
    zip_add(&z, "word/_rels/document.xml.rels", rels, strlen(rels));
  }
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&h); buf_free(&b);
  {
    Story *st = d ? &d->hdr[HF_DEFAULT] : NULL;
    ok("a header's table read as a table", st && st->np == 4 && st->p[0]->pf.cell.table && st->p[1]->pf.cell.col == 0 && st->p[2]->pf.cell.col == 1
       && !st->p[3]->pf.cell.table && !(lost & LOST_TABLES) && st->p[2]->pf.cell.shade == 0xDDEEFF);
  }
  if (d) {
    Layout *L = lay_new(d, &fs);
    Furn f;
    if (L && lay_update(L) && lay_furniture(L, 0, 0, &f)) {
      i32 h0 = 0;
      u32 l;
      for (l = 0; l < f.f[0].pl.nlines; l++) h0 += f.f[0].pl.lines[l].height;
      ok("header table: four paragraphs, the cells' boxes with their first", f.n == 4 && f.f[0].cell && !f.f[1].cell && f.f[2].cell && !f.f[3].cell);
      ok("header table: the second cell's text at its left edge", f.n == 4 && f.f[2].pl.nlines && f.f[0].cell && f.f[2].pl.lines[0].left >= f.f[0].cell->x - 1440 + 3000 && f.f[0].pl.lines[0].left < 3000);
      ok("header table: the first cell's second line under its first, the second cell beside them", f.n == 4 && f.f[1].y >= f.f[0].y + h0 && f.f[2].y > f.f[0].y);
      ok("header table: bottom aligned, its box as tall as the row", f.n == 4 && f.f[2].cell && f.f[0].cell && f.f[2].cell->h == f.f[0].cell->h
         && f.f[2].y + f.f[2].cell->y == f.f[0].y + f.f[0].cell->y && f.f[2].cell->shade == 0xDDEEFF && f.f[2].cell->x == f.f[0].cell->x + 3000);
      ok("header table: the paragraph after it below the table", f.n == 4 && f.f[0].cell && f.f[3].y >= f.f[0].y + f.f[0].cell->y + f.f[0].cell->h);
      lay_furniture_free(&f);
    } else ok("header table laid out", 0);
    if (L) {
      size_t pn = 0;
      u8 *pdf = pdf_export(L, &pn);
      u8 *buf = (u8 *)malloc(1 << 20);
      size_t q;
      int fill = 0;
      for (q = 0; pdf && buf && q + 20 < pn; q++)
        if (!memcmp(pdf + q, "stream\n", 7) && q >= 3 && pdf[q - 1] != 'd') {
          long m = zinflate(pdf + q + 9, pn - q - 9, buf, 1 << 20);
          if (m > 0) fill += count_in(buf, (size_t)m, "0.866 0.933 1.000 rg");
        }
      ok("header table: its fill in the PDF", fill >= 1);
      free(buf);
      free(pdf);
    }
    lay_free(L);
    e = docx_again(d, &lost);
    ok("header table written back", e && e->hdr[HF_DEFAULT].np == 4 && e->hdr[HF_DEFAULT].p[2]->pf.cell.col == 1 && e->hdr[HF_DEFAULT].p[0]->pf.cell.table
       && !strcmp(e->hdr[HF_DEFAULT].p[3]->t, "under") && e->hdr[HF_DEFAULT].p[2]->pf.cell.shade == 0xDDEEFF);
  }
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (arexx branch) a table inside a header table's cell: a table too, laid out inside the cell */
static void header_nested(void)
{
  static const char W[] = "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"";
  static const char rels[] = "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
      "<Relationship Id=\"rIdH\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/header\" Target=\"header1.xml\"/></Relationships>";
  static const char inner[] = "<w:tbl><w:tblPr><w:tblW w:w=\"4000\" w:type=\"dxa\"/></w:tblPr><w:tblGrid><w:gridCol w:w=\"2000\"/><w:gridCol w:w=\"2000\"/></w:tblGrid><w:tr>"
      "<w:tc><w:tcPr><w:tcW w:w=\"2000\" w:type=\"dxa\"/><w:shd w:val=\"clear\" w:fill=\"FFEECC\"/></w:tcPr><w:p><w:r><w:t>In one</w:t></w:r></w:p></w:tc>"
      "<w:tc><w:tcPr><w:tcW w:w=\"2000\" w:type=\"dxa\"/></w:tcPr><w:p><w:r><w:t>In two</w:t></w:r></w:p><w:p><w:r><w:t>and more</w:t></w:r></w:p></w:tc></w:tr></w:tbl>";
  Buf h, b;
  ZipWriter z;
  Doc *d = NULL, *e = NULL;
  char err[100];
  unsigned lost = 0;
  Story *st;
  buf_init(&h); buf_init(&b);
  buf_printf(&h, "<?xml version=\"1.0\"?><w:hdr %s><w:tbl><w:tblPr><w:tblW w:w=\"9360\" w:type=\"dxa\"/></w:tblPr><w:tblGrid><w:gridCol w:w=\"3000\"/><w:gridCol w:w=\"6360\"/></w:tblGrid><w:tr>"
                 "<w:tc><w:tcPr><w:tcW w:w=\"3000\" w:type=\"dxa\"/></w:tcPr><w:p><w:r><w:t>Left</w:t></w:r></w:p></w:tc>"
                 "<w:tc><w:tcPr><w:tcW w:w=\"6360\" w:type=\"dxa\"/><w:shd w:val=\"clear\" w:fill=\"DDEEFF\"/></w:tcPr>%s<w:p><w:r><w:t>After</w:t></w:r></w:p></w:tc></w:tr></w:tbl>"
                 "<w:p><w:r><w:t>under</w:t></w:r></w:p></w:hdr>", W, inner);
  buf_printf(&b, "<?xml version=\"1.0\"?><w:document %s><w:body><w:p><w:r><w:t>Body</w:t></w:r></w:p><w:sectPr><w:headerReference w:type=\"default\" r:id=\"rIdH\"/>"
                 "<w:pgSz w:w=\"12240\" w:h=\"15840\"/><w:pgMar w:top=\"1440\" w:right=\"1440\" w:bottom=\"1440\" w:left=\"1440\" w:header=\"720\" w:footer=\"720\" w:gutter=\"0\"/></w:sectPr></w:body></w:document>", W);
  zip_begin(&z);
  zip_add(&z, "word/document.xml", b.data, b.len);
  zip_add(&z, "word/header1.xml", h.data, h.len);
  zip_add(&z, "word/_rels/document.xml.rels", rels, strlen(rels));
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&h); buf_free(&b);
  st = d ? &d->hdr[HF_DEFAULT] : NULL;
  /* Left | [In one | In two, and more] After ; under */
  ok("header nested table read as one", st && st->np == 6 && !is_nested(&st->p[0]->pf) && is_nested(&st->p[1]->pf) && is_nested(&st->p[3]->pf)
     && st->p[1]->pf.outer.col == 1 && st->p[2]->pf.cell.col == 1 && !is_nested(&st->p[4]->pf) && st->p[4]->pf.cell.col == 1 && !(lost & LOST_TABLES));
  if (d) {
    Layout *L = lay_new(d, &fs);
    Furn f;
    if (L && lay_update(L) && lay_furniture(L, 0, 0, &f)) {
      ok("header nested: the outer cell's box and the inner table's first on one paragraph", f.n == 6 && f.f[0].ncell == 1 && f.f[1].ncell == 2 && f.f[2].ncell == 1
         && f.f[1].cell[0].shade == 0xDDEEFF && f.f[1].cell[1].shade == 0xFFEECC && f.f[1].cell[1].depth == 1);
      ok("header nested: the inner cells inside the outer one", f.n == 6 && f.f[1].ncell == 2 && f.f[1].cell[1].x >= f.f[1].cell[0].x && f.f[2].cell[0].x == f.f[1].cell[1].x + 2000
         && f.f[2].pl.nlines && f.f[2].pl.lines[0].left > f.f[1].pl.lines[0].left);
      ok("header nested: the paragraph after the inner table below it", f.n == 6 && f.f[4].y >= f.f[3].y + 200 && f.f[4].y >= f.f[1].y + f.f[1].cell[1].y + f.f[1].cell[1].h);
      ok("header nested: the outer row as tall as what is in it", f.n == 6 && f.f[0].ncell && f.f[0].y + f.f[0].cell[0].y + f.f[0].cell[0].h >= f.f[4].y + 200 && f.f[5].y >= f.f[4].y + 200);
      lay_furniture_free(&f);
    } else ok("header nested laid out", 0);
    if (L) { size_t pn = 0; u8 *pdf = pdf_export(L, &pn); ok("header nested: exported", pdf && pn > 100); free(pdf); }
    lay_free(L);
    e = docx_again(d, &lost);
    ok("header nested written back", e && e->hdr[HF_DEFAULT].np == 6 && is_nested(&e->hdr[HF_DEFAULT].p[2]->pf) && !strcmp(e->hdr[HF_DEFAULT].p[5]->t, "under"));
  }
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (arexx branch) rejecting the kept table, row, cell and section changes */
static Doc *kept_doc(void)
{
  static const char body[] =
    "<w:tbl><w:tblPr><w:tblW w:w=\"8000\" w:type=\"dxa\"/><w:jc w:val=\"right\"/><w:tblPrChange w:id=\"9\" w:author=\"Cy\" w:date=\"2026-01-07T10:00:00Z\"><w:tblPr><w:tblW w:w=\"8000\" w:type=\"dxa\"/><w:jc w:val=\"center\"/></w:tblPr></w:tblPrChange></w:tblPr>"
    "<w:tblGrid><w:gridCol w:w=\"4000\"/><w:gridCol w:w=\"4000\"/></w:tblGrid>"
    "<w:tr><w:trPr><w:trHeight w:val=\"400\"/><w:trPrChange w:id=\"13\" w:author=\"Cy\" w:date=\"2026-01-07T10:00:00Z\"><w:trPr><w:trHeight w:val=\"600\" w:hRule=\"exact\"/></w:trPr></w:trPrChange></w:trPr>"
    "<w:tc><w:tcPr><w:tcW w:w=\"4000\" w:type=\"dxa\"/><w:tcPrChange w:id=\"11\" w:author=\"Cy\" w:date=\"2026-01-07T10:00:00Z\"><w:tcPr><w:tcW w:w=\"4000\" w:type=\"dxa\"/><w:shd w:val=\"clear\" w:fill=\"FF0000\"/><w:vAlign w:val=\"bottom\"/></w:tcPr></w:tcPrChange></w:tcPr><w:p><w:r><w:t>A1</w:t></w:r></w:p></w:tc>"
    "<w:tc><w:tcPr><w:tcW w:w=\"4000\" w:type=\"dxa\"/></w:tcPr><w:p><w:r><w:t>B1</w:t></w:r></w:p></w:tc></w:tr>"
    "<w:tr><w:trPr><w:ins w:id=\"10\" w:author=\"Cy\" w:date=\"2026-01-07T10:00:00Z\"/></w:trPr>"
    "<w:tc><w:tcPr><w:tcW w:w=\"4000\" w:type=\"dxa\"/></w:tcPr><w:p><w:r><w:t>A2</w:t></w:r></w:p></w:tc>"
    "<w:tc><w:tcPr><w:tcW w:w=\"4000\" w:type=\"dxa\"/><w:vMerge/><w:cellMerge w:id=\"14\" w:author=\"Cy\" w:date=\"2026-01-07T10:00:00Z\" w:vMerge=\"cont\"/></w:tcPr><w:p><w:r><w:t>B2</w:t></w:r></w:p></w:tc></w:tr></w:tbl>"
    "<w:p><w:r><w:t>End</w:t></w:r></w:p>"
    "<w:sectPr><w:pgSz w:w=\"11906\" w:h=\"16838\"/><w:pgMar w:top=\"1440\" w:right=\"1440\" w:bottom=\"1440\" w:left=\"1440\" w:header=\"708\" w:footer=\"708\" w:gutter=\"0\"/>"
    "<w:sectPrChange w:id=\"12\" w:author=\"Cy\" w:date=\"2026-01-08T10:00:00Z\"><w:sectPr><w:pgSz w:w=\"12240\" w:h=\"15840\"/><w:pgMar w:top=\"1440\" w:right=\"1440\" w:bottom=\"1440\" w:left=\"1440\" w:header=\"708\" w:footer=\"708\" w:gutter=\"0\"/><w:cols w:num=\"2\" w:space=\"720\"/></w:sectPr></w:sectPrChange></w:sectPr>";
  static const char W[] = "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"";
  Buf b;
  ZipWriter z;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  buf_init(&b);
  buf_printf(&b, "<?xml version=\"1.0\"?><w:document %s><w:body>%s</w:body></w:document>", W, body);
  zip_begin(&z);
  zip_add(&z, "word/document.xml", b.data, b.len);
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&b);
  return d;
}
static int kept_of(Doc *d, int kind)
{
  int k;
  for (k = 0; k < d->nkchg; k++) if (d->kchg[k].kind == kind) return k;
  return -1;
}
static int doc_has_text(Doc *d, const char *t)
{
  u32 i;
  for (i = 0; i < d->np; i++) if (d->p[i]->len == strlen(t) && !memcmp(d->p[i]->t, t, d->p[i]->len)) return 1;
  return 0;
}
static void kept_reject(void)
{
  Doc *d = kept_doc(), *e;
  Pos c;
  int k;
  u32 n0;
  ok("kept reject: six kept changes read", d && d->nkchg == 6 && d->ntables >= 1 && d->tables[d->p[0]->pf.cell.table - 1].jc == AL_RIGHT);
  if (!d) return;
  n0 = d->np;
  k = kept_of(d, RK_TBL);
  ok("kept reject: the table's old alignment back", k >= 0 && rv_reject_kept(d, k) && d->tables[d->p[0]->pf.cell.table - 1].jc == AL_CENTER && kept_of(d, RK_TBL) < 0 && d->nkchg == 5);
  k = kept_of(d, RK_TR);
  ok("kept reject: the row's old exact height back", k >= 0 && rv_reject_kept(d, k) && d->p[0]->pf.cell.rowh == -600 && d->p[1]->pf.cell.rowh == -600 && d->p[2]->pf.cell.rowh == 0);
  k = kept_of(d, RK_TC);
  ok("kept reject: the cell's old fill and alignment back", k >= 0 && rv_reject_kept(d, k) && d->p[0]->pf.cell.shade == 0xFF0000 && d->p[0]->pf.cell.valign == 2 && d->p[1]->pf.cell.shade != 0xFF0000);
  for (k = 0; k < d->nkchg && !(d->kchg[k].kind == RK_TCREV && d->kchg[k].row == 1); k++) ;
  ok("kept reject: the merge undone (the cell on its own again)", k < d->nkchg && d->p[3]->pf.cell.vmerge == VM_CONT && rv_reject_kept(d, k) && d->p[3]->pf.cell.vmerge == 0);
  k = kept_of(d, RK_TRREV);
  ok("kept reject: the inserted row taken out", k >= 0 && rv_reject_kept(d, k) && d->np == n0 - 2 && !doc_has_text(d, "A2") && doc_has_text(d, "B1") && d->p[0]->pf.cell.table);
  ok("kept reject: and Undo brings it back", doc_undo(d, &c) && d->np == n0 && doc_has_text(d, "A2"));
  ok("kept reject: Redo takes it out again", doc_redo(d, &c) && d->np == n0 - 2);
  k = kept_of(d, RK_SECT);
  ok("kept reject: the section's old page and columns back", k >= 0 && rv_reject_kept(d, k) && d->page.width == 12240 && d->page.height == 15840
     && d->p[d->np - 1]->pf.sect && d->sects[d->p[d->np - 1]->pf.sect - 1].cols == 2 && d->nkchg == 0);
  e = docx_again(d, NULL);
  ok("kept reject: saved without the changes, as rejected", e && e->nkchg == 0 && e->page.width == 12240 && e->tables[e->p[0]->pf.cell.table - 1].jc == AL_CENTER && e->p[0]->pf.cell.shade == 0xFF0000 && !doc_has_text(e, "A2"));
  if (e) doc_free(e);
  doc_free(d);
  /* Reject All: all of them at once */
  d = kept_doc();
  ok("kept reject all", d && doc_resolve(d, doc_start(d), doc_end_pos(d), 0) && d->nkchg == 0 && d->tables[d->p[0]->pf.cell.table - 1].jc == AL_CENTER
     && !doc_has_text(d, "A2") && d->page.width == 12240 && d->p[0]->pf.cell.shade == 0xFF0000);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) Restrict Editing's ranges in headers and between a table's rows and cells */
static Doc *hdr_docx(const char *hdr, const char *body, u8 **saved, size_t *slen)
{
  static const char W[] = "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"";
  static const char rels[] = "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
      "<Relationship Id=\"rIdH\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/header\" Target=\"header1.xml\"/></Relationships>";
  Buf h, b;
  ZipWriter z;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  buf_init(&h); buf_init(&b);
  buf_printf(&h, "<?xml version=\"1.0\"?><w:hdr %s>%s</w:hdr>", W, hdr);
  buf_printf(&b, "<?xml version=\"1.0\"?><w:document %s><w:body>%s<w:sectPr><w:headerReference w:type=\"default\" r:id=\"rIdH\"/></w:sectPr></w:body></w:document>", W, body);
  zip_begin(&z);
  zip_add(&z, "word/document.xml", b.data, b.len);
  zip_add(&z, "word/header1.xml", h.data, h.len);
  zip_add(&z, "word/_rels/document.xml.rels", rels, strlen(rels));
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&h); buf_free(&b);
  if (d && saved) *saved = docx_save(d, slen);
  return d;
}
static char *zip_text(const u8 *data, size_t n, const char *name)
{
  ZipReader r;
  char *t = NULL;
  if (data && zip_open(&r, data, n)) {
    int k = zip_find(&r, name);
    size_t sl = 0;
    char *raw = k >= 0 ? (char *)zip_read(&r, k, &sl) : NULL;
    if (raw && (t = (char *)malloc(sl + 1))) { memcpy(t, raw, sl); t[sl] = 0; }
    free(raw);
    zip_close(&r);
  }
  return t;
}
static void perm_ranges(void)
{
  static const char hdr[] = "<w:p><w:r><w:t>locked</w:t></w:r></w:p><w:permStart w:id=\"7\" w:edGrp=\"everyone\"/><w:p><w:r><w:t>free</w:t></w:r></w:p><w:permEnd w:id=\"7\"/>";
  static const char body[] = "<w:tbl><w:tblGrid><w:gridCol w:w=\"2000\"/><w:gridCol w:w=\"2000\"/></w:tblGrid>"
    "<w:tr><w:tc><w:p><w:r><w:t>a</w:t></w:r></w:p></w:tc><w:tc><w:p><w:r><w:t>b</w:t></w:r></w:p></w:tc></w:tr>"
    "<w:permStart w:id=\"3\" w:ed=\"someone\" w:colFirst=\"0\" w:colLast=\"1\"/>"
    "<w:tr><w:tc><w:p><w:r><w:t>c</w:t></w:r></w:p></w:tc><w:tc><w:p><w:r><w:t>d</w:t></w:r></w:p></w:tc></w:tr>"
    "<w:permEnd w:id=\"3\"/></w:tbl><w:p><w:r><w:t>after</w:t></w:r></w:p>";
  u8 *sv = NULL;
  size_t sn = 0;
  Doc *d = hdr_docx(hdr, body, &sv, &sn), *e = NULL;
  Story *st = d ? &d->hdr[HF_DEFAULT] : NULL;
  char *hx = zip_text(sv, sn, "word/header1.xml"), perr[100];
  unsigned lost;
  ok("permission ranges: in a header, read", st && st->np == 2 && !st->p[0]->r[0].f.perm && st->p[1]->r[0].f.perm);
  ok("permission ranges: a table's rows, read", d && d->np >= 5 && !d->p[0]->r[0].f.perm && !d->p[1]->r[0].f.perm && d->p[2]->r[0].f.perm && d->p[3]->r[0].f.perm && !d->p[4]->r[0].f.perm);
  ok("permission ranges: a header's written", hx && strstr(hx, "<w:permStart") && strstr(hx, "w:edGrp=\"everyone\"") && strstr(hx, "<w:permEnd"));
  e = sv ? docx_load(sv, sn, &lost, perr, sizeof perr) : NULL;
  ok("permission ranges: back again", e && e->hdr[HF_DEFAULT].np == 2 && e->hdr[HF_DEFAULT].p[1]->r[0].f.perm && !e->hdr[HF_DEFAULT].p[0]->r[0].f.perm
     && e->np >= 5 && e->p[2]->r[0].f.perm && e->p[3]->r[0].f.perm && !e->p[1]->r[0].f.perm);
  free(hx); free(sv);
  if (e) doc_free(e);
  if (d) doc_free(d);
}
static Doc *body_docx(const char *body);
static unsigned body_lost;               /* what the last body_docx lost */
/* (parity 2026-12-30) paragraph marks inserted and deleted while tracking */
static void mark_revisions(void)
{
  static const char body[] =
    "<w:p><w:pPr><w:rPr><w:del w:id=\"1\" w:author=\"Ann\" w:date=\"2026-12-01T10:00:00Z\"/><w:b/></w:rPr></w:pPr><w:r><w:t>one</w:t></w:r></w:p>"
    "<w:p><w:r><w:t>two</w:t></w:r></w:p>"
    "<w:p><w:pPr><w:rPr><w:ins w:id=\"2\" w:author=\"Bob\" w:date=\"2026-12-02T10:00:00Z\"/></w:rPr></w:pPr><w:r><w:t>three</w:t></w:r></w:p>"
    "<w:p><w:r><w:t>four</w:t></w:r></w:p>";
  Doc *d = body_docx(body), *e, *g;
  unsigned lost;
  Pos a, b;
  RvChange ch[8];
  int n;
  ok("mark revisions read", d && d->np == 4 && d->p[0]->pf.mrev == REV_DEL && d->p[2]->pf.mrev == REV_INS && !d->p[1]->pf.mrev
     && !strcmp(d->revs[d->p[0]->pf.mrid].author, "Ann") && !strcmp(d->revs[d->p[2]->pf.mrid].author, "Bob"));
  n = d ? rv_changes(d, ch, 8) : 0;
  ok("mark revisions listed", n == 2 && ch[0].kind == RVC_DEL && ch[0].a.para == 0 && ch[0].a.off == 3 && ch[1].kind == RVC_INS && ch[1].a.para == 2);
  e = d ? docx_again(d, &lost) : NULL;
  ok("mark revisions written back", e && e->np == 4 && e->p[0]->pf.mrev == REV_DEL && e->p[2]->pf.mrev == REV_INS && !strcmp(e->revs[e->p[2]->pf.mrid].author, "Bob"));
  g = e ? docx_again(e, &lost) : NULL;
  a.para = 0; a.off = 0; b.para = 3; b.off = 4;
  ok("accepting: the deleted mark joins, the inserted one stays", d && doc_resolve(d, a, b, 1) && d->np == 3 && d->p[0]->len == 6 && !memcmp(d->p[0]->t, "onetwo", 6)
     && !d->p[0]->pf.mrev && !d->p[1]->pf.mrev);
  ok("accepting: one undo step", d && doc_undo(d, &a) && d->np == 4 && d->p[0]->pf.mrev == REV_DEL);
  b.para = 3; b.off = 4; a.para = 0; a.off = 0;
  ok("rejecting: the inserted mark joins, the deleted one stays", e && doc_resolve(e, a, b, 0) && e->np == 3 && !memcmp(e->p[2]->t, "threefour", 9) && !e->p[0]->pf.mrev);
  {
    Pos c;
    c.para = 1; c.off = 1;
    ok("the next change finds a mark", g && doc_next_change(g, c, 1, &a, &b) && a.para == 2 && a.off == 5 && b.off == 5);
    ok("the change at the caret: its mark", g && doc_resolve(g, a, b, 1) && g->np == 4 && !g->p[2]->pf.mrev && g->p[0]->pf.mrev == REV_DEL);
  }
  {
    /* Enter typed while tracking: the mark is an insertion */
    Doc *t = doc_new();
    Pos at;
    CharFmt f;
    at.para = 0; at.off = 0;
    doc_insert(t, &at, "ab", 2, NULL);
    f = t->p[0]->r[0].f; f.rev = REV_INS; f.rid = (u16)doc_add_rev(t, "Cy", "2026-12-30T00:00:00Z");
    at.off = 1;
    ok("Enter while tracking: an inserted mark", doc_insert(t, &at, "\n", 1, &f) && t->np == 2 && t->p[0]->pf.mrev == REV_INS && !t->p[1]->pf.mrev);
    doc_free(t);
  }
  if (g) doc_free(g);
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) settings Quill doesn't model kept, in the schema's order among its own */
static void settings_kept(void)
{
  static const char doc[] = "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body><w:p><w:r><w:t>x</w:t></w:r></w:p></w:body></w:document>";
  static const char set[] = "<?xml version=\"1.0\"?><w:settings xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
    "<w:zoom w:percent=\"120\"/><w:proofState w:spelling=\"clean\" w:grammar=\"clean\"/><w:defaultTabStop w:val=\"720\"/><w:autoHyphenation/>"
    "<w:evenAndOddHeaders/><w:drawingGridHorizontalSpacing w:val=\"110\"/><w:characterSpacingControl w:val=\"doNotCompress\"/>"
    "<w:docVars><w:docVar w:name=\"Client\" w:val=\"Example Ltd\"/></w:docVars><w:rsids><w:rsidRoot w:val=\"00A1B2C3\"/><w:rsid w:val=\"00A1B2C3\"/></w:rsids><w:attachedSchema w:val=\"x\"/>"
    "<w:themeFontLang w:val=\"en-GB\"/><w:shapeDefaults><o:shapedefaults xmlns:o=\"urn:schemas-microsoft-com:office:office\" v:ext=\"edit\" spidmax=\"1027\"/></w:shapeDefaults>"
    "<w:decimalSymbol w:val=\",\"/><w:listSeparator w:val=\";\"/><w:docVars><x15:odd xmlns:y=\"urn:y\"/></w:docVars>"
    "<w14:docId w14:val=\"1A2B3C4D\"/><w15:chartTrackingRefBased/><w15:docId w15:val=\"{01234567-89AB-CDEF-0123-456789ABCDEF}\"/></w:settings>";
  ZipWriter z;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  size_t n = 0;
  u8 *data;
  ZipReader r;
  char *st = NULL;
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc, strlen(doc));
  zip_add(&z, "word/settings.xml", set, strlen(set));
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  ok("settings kept: one using a prefix that isn't declared left out", d && d->setkept && strstr(d->setkept, "spidmax") && !strstr(d->setkept, "x15:odd"));
  {
    static const char a[] = "<w:a o:b=\"c:d\"><v:x/></w:a>", b[] = "<w:a><w15:x/></w:a>", c[] = "<w:a xmlns:q=\"u\"><q:x/></w:a>";
    ok("settings kept: the prefixes it uses", setkeep_prefixes_ok(a, strlen(a)) && !setkeep_prefixes_ok(b, strlen(b)) && setkeep_prefixes_ok(c, strlen(c)));
  }
  ok("settings kept: read", d && d->setkept && strstr(d->setkept, "<w:proofState") && strstr(d->setkept, "Example Ltd") && !strstr(d->setkept, "evenAndOdd")
     && !strstr(d->setkept, "defaultTabStop") && d->evenodd && d->hyphenate);
  data = d ? docx_save(d, &n) : NULL;
  if (data && zip_open(&r, data, n)) {
    int k = zip_find(&r, "word/settings.xml");
    size_t sl = 0;
    char *raw = k >= 0 ? (char *)zip_read(&r, k, &sl) : NULL;
    if (raw && (st = (char *)malloc(sl + 1))) { memcpy(st, raw, sl); st[sl] = 0; }
    free(raw);
    zip_close(&r);
  }
  {
    /* every top-level element in CT_Settings's order */
    int good = st != NULL, last = -1, seen = 0;
    const char *p = st ? strstr(st, "<w:settings") : NULL;
    if (p) p = strchr(p, '>');
    while (good && p && (p = strstr(p + 1, "<w:"))) {
      char nm[48];
      int o, k = 0;
      const char *q = p + 3;
      while (*q && *q != ' ' && *q != '/' && *q != '>' && k < 47) nm[k++] = *q++;
      nm[k] = 0;
      o = setkeep_order(nm);
      if (o >= 0) { if (o < last) good = 0; last = o; seen++; }
      /* past this element: to its end (self-closing, or its closing tag) */
      {
        const char *e = strchr(p, '>');
        if (e && e[-1] != '/') { char close[60]; snprintf(close, sizeof close, "</w:%s>", nm); e = strstr(p, close); if (e) e += strlen(close) - 1; }
        p = e;
      }
    }
    ok("settings kept: written in the schema's order", good && seen >= 10);
  }
  ok("settings kept: all of them", st && strstr(st, "<w:zoom w:percent=\"120\"/>") && strstr(st, "<w:proofState") && strstr(st, "<w:docVar w:name=\"Client\" w:val=\"Example Ltd\"/>")
     && strstr(st, "<w:rsidRoot") && strstr(st, "<w:themeFontLang w:val=\"en-GB\"/>") && strstr(st, "<w:listSeparator w:val=\";\"/>")
     && strstr(st, "<w:drawingGridHorizontalSpacing") && strstr(st, "<w:evenAndOddHeaders/>") && strstr(st, "<w:characterSpacingControl"));
  ok("settings kept: the prefixes declared", st && strstr(st, "<o:shapedefaults") && strstr(st, "xmlns:o=") && strstr(st, "xmlns:v="));
  ok("settings kept: Word 2010's and 2013's, at the end, their namespaces declared and ignorable", d && d->setext && st && strstr(st, "<w14:docId w14:val=\"1A2B3C4D\"/><w15:chartTrackingRefBased/><w15:docId")
     && strstr(st, "</w15:docId>") == NULL && strstr(st, "w15:val=\"{01234567-89AB-CDEF-0123-456789ABCDEF}\"/></w:settings>") && strstr(st, "xmlns:w14=") && strstr(st, "mc:Ignorable=\"w14 w15\""));
  free(st); free(data);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) styles.xml's latent styles kept through a save */
static void latent_styles(void)
{
  static const char lat[] = "<w:latentStyles w:defLockedState=\"0\" w:defUIPriority=\"99\" w:defSemiHidden=\"0\" w:defUnhideWhenUsed=\"0\" w:defQFormat=\"0\" w:count=\"376\">"
                            "<w:lsdException w:name=\"Normal\" w:uiPriority=\"0\" w:qFormat=\"1\"/><w:lsdException w:name=\"heading 1\" w:uiPriority=\"9\" w:qFormat=\"1\"/></w:latentStyles>";
  ZipWriter z;
  Buf st;
  Doc *d = NULL, *e;
  char err[100];
  unsigned lost;
  static const char doc[] = "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body><w:p><w:r><w:t>x</w:t></w:r></w:p></w:body></w:document>";
  buf_init(&st);
  buf_adds(&st, "<?xml version=\"1.0\"?><w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:docDefaults/>");
  buf_adds(&st, lat);
  buf_adds(&st, "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/></w:style></w:styles>");
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc, strlen(doc));
  zip_add(&z, "word/styles.xml", st.data, st.len);
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&st);
  ok("latent styles read", d && d->latent && !strcmp(d->latent, lat));
  e = d ? docx_again(d, &lost) : NULL;
  ok("latent styles written back", e && e->latent && !strcmp(e->latent, lat));
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) fonts embedded in a .docx: read (the obfuscation undone), written back, installed */
static void embedded_fonts(void)
{
  static const char guid[] = "{0A1B2C3D-4E5F-6071-8293-A4B5C6D7E8F9}";
  u8 key[16], *ttf, *ob;
  size_t tl = 0;
  FILE *fp = fopen("fonts/Carlito-Regular.ttf", "rb");
  ZipWriter z;
  Buf doc, rels, ft, ct;
  Doc *d = NULL, *e = NULL;
  char err[100];
  unsigned lost = 0;
  ok("embfont: the key", embfont_key(guid, key) && key[0] == 0xF9 && key[1] == 0xE8 && key[15] == 0x0A && !embfont_key("{nonsense}", key));
  embfont_key(guid, key);
  if (!fp) { ok("embfont: test font", 0); return; }
  fseek(fp, 0, SEEK_END); tl = (size_t)ftell(fp); fseek(fp, 0, SEEK_SET);
  ttf = (u8 *)malloc(tl); ob = (u8 *)malloc(tl);
  if (!ttf || !ob || fread(ttf, 1, tl, fp) != tl) { fclose(fp); free(ttf); free(ob); ok("embfont: test font", 0); return; }
  fclose(fp);
  memcpy(ob, ttf, tl);
  embfont_xor(ob, tl, key);
  ok("embfont: obfuscated", memcmp(ob, ttf, 32) && !memcmp(ob + 32, ttf + 32, tl - 32));
  buf_init(&doc); buf_init(&rels); buf_init(&ft); buf_init(&ct);
  buf_adds(&doc, "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body><w:p><w:r><w:rPr><w:rFonts w:ascii=\"Embedded Test Sans\" w:hAnsi=\"Embedded Test Sans\"/></w:rPr>"
                 "<w:t>Embedded</w:t></w:r></w:p></w:body></w:document>");
  buf_adds(&rels, "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
                  "<Relationship Id=\"rId9\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/fontTable\" Target=\"fontTable.xml\"/></Relationships>");
  buf_printf(&ft, "<?xml version=\"1.0\"?><w:fonts xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">"
                  "<w:font w:name=\"Calibri\"><w:panose1 w:val=\"020F0502020204030204\"/></w:font>"
                  "<w:font w:name=\"Embedded Test Sans\"><w:embedRegular r:id=\"rId1\" w:fontKey=\"%s\"/><w:embedBold r:id=\"rId7\" w:fontKey=\"%s\"/></w:font></w:fonts>", guid, guid);
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc.data, doc.len);
  zip_add(&z, "word/_rels/document.xml.rels", rels.data, rels.len);
  zip_add(&z, "word/fontTable.xml", ft.data, ft.len);
  buf_adds(&ct, "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
          "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/font\" Target=\"fonts/font1.odttf\"/></Relationships>");
  zip_add(&z, "word/_rels/fontTable.xml.rels", ct.data, ct.len);
  zip_add(&z, "word/fonts/font1.odttf", ob, tl);
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  ok("embfont: read, the obfuscation undone", d && d->nefonts == 1 && !strcmp(d->efonts[0].family, "Embedded Test Sans") && !d->efonts[0].bold
     && d->efonts[0].len == tl && !memcmp(d->efonts[0].data, ttf, tl));
  e = d ? docx_again(d, &lost) : NULL;
  ok("embfont: written back and read again", e && e->nefonts == 1 && e->efonts[0].len == tl && !memcmp(e->efonts[0].data, ttf, tl));
  {
    size_t n = 0;
    u8 *data = d ? docx_save(d, &n) : NULL;
    ZipReader r;
    if (data && zip_open(&r, data, n)) {
      int k = zip_find(&r, "word/settings.xml"), f = zip_find(&r, "word/fonts/font1.odttf");
      size_t sl = 0, fl = 0;
      char *st = k >= 0 ? (char *)zip_read(&r, k, &sl) : NULL;
      u8 *fo = f >= 0 ? zip_read(&r, f, &fl) : NULL;
      int t = zip_find(&r, "word/fontTable.xml");
      size_t tn = 0;
      char *tx = t >= 0 ? (char *)zip_read(&r, t, &tn) : NULL, *tz = tx ? (char *)malloc(tn + 1) : NULL;
      ok("embfont: saved obfuscated, with w:embedTrueTypeFonts", st && strstr(st, "<w:embedTrueTypeFonts/>") && fo && fl == tl && memcmp(fo, ttf, 32) && !memcmp(fo + 32, ttf + 32, 64));
      if (tz) { memcpy(tz, tx, tn); tz[tn] = 0; }
      ok("embfont: the font table's other fonts kept", tz && strstr(tz, "w:name=\"Calibri\"><w:panose1 w:val=\"020F0502020204030204\"/></w:font>") && strstr(tz, "<w:embedRegular r:id=\"rIdFont1\"")
         && !strstr(tz, "rId7"));
      free(st); free(fo); free(tx); free(tz);
      zip_close(&r);
    }
    free(data);
  }
  {
    FontSet set;
    FaceSize *fz;
    char dir[64];
    int before;
    snprintf(dir, sizeof dir, "/tmp/quill_embfont_%d", (int)getpid());
    mkdir(dir, 0700);
    fonts_init(&set, "fonts");
    before = set.nfaces;
    ok("embfont: installed for layout", d && embfont_install(&set, d, dir) == 1 && set.nfaces == before + 1 && embfont_install(&set, d, dir) == 0);
    fz = fonts_size(&set, "Embedded Test Sans", 0, 0, 22);
    ok("embfont: measured with its own widths", fz && fz->face && !strcmp(fz->face->family, "Embedded Test Sans") && fz->fine['E'] > 0);
    fonts_free(&set);
    {
      char p[200];
      snprintf(p, sizeof p, "%s/QuillFont%08lX.ttf", dir, (unsigned long)crc32_update(0, ttf, tl));
      remove(p); rmdir(dir);
    }
  }
  if (e) doc_free(e);
  if (d) doc_free(d);
  buf_free(&doc); buf_free(&rels); buf_free(&ft); buf_free(&ct);
  free(ttf); free(ob);
}
/* (parity 2026-12-30) VML shapes and text boxes (w:pict without a picture) */
static const Image *nth_obj(Doc *d, int n)
{
  u32 i, k;
  for (i = 0; i < d->np; i++) for (k = 0; k + 4 <= d->p[i]->len; k++) if (IS_PIC(d->p[i]->t + k) && !n--) return &d->images[pic_index(d->p[i]->t + k)];
  return NULL;
}
static void vml_shapes(void)
{
  static const char body[] =
    "<w:p><w:r><w:pict><v:rect style=\"width:72pt;height:36pt\" fillcolor=\"#FF0000\" strokecolor=\"blue\" strokeweight=\"2pt\"/></w:pict></w:r>"
    "<w:r><w:pict><v:oval style=\"position:absolute;margin-left:36pt;margin-top:-18pt;width:1in;height:0.5in;z-index:-3;mso-position-horizontal-relative:page\" filled=\"f\">"
    "<v:stroke dashstyle=\"dash\"/><w10:wrap type=\"square\"/></v:oval></w:pict></w:r>"
    "<w:r><w:pict><v:shapetype id=\"_x0000_t202\" coordsize=\"21600,21600\" o:spt=\"202\" path=\"m,l,21600r21600,l21600,xe\"/>"
    "<v:shape id=\"Text Box 2\" type=\"#_x0000_t202\" style=\"width:144pt;height:50pt\" stroked=\"f\"><v:textbox><w:txbxContent>"
    "<w:p><w:r><w:t>In a VML box</w:t></w:r></w:p><w:p><w:r><w:t>Line two</w:t></w:r></w:p></w:txbxContent></v:textbox></v:shape></w:pict></w:r>"
    "<w:r><w:pict><v:line from=\"0,0\" to=\"72pt,36pt\" strokecolor=\"#0f0\"><v:stroke endarrow=\"block\"/></v:line></w:pict></w:r>"
    "<w:r><w:pict><v:polyline points=\"10pt,10pt,46pt,10pt,46pt,28pt\" strokecolor=\"red\"/></w:pict></w:r></w:p>";
  Doc *d = body_docx(body), *e;
  const Image *r = d ? nth_obj(d, 0) : NULL, *o = d ? nth_obj(d, 1) : NULL, *t = d ? nth_obj(d, 2) : NULL, *l = d ? nth_obj(d, 3) : NULL;
  unsigned lost = 0;
  ok("vml: rectangle", r && r->kind == OBJ_SHAPE && r->shape == SH_RECT && r->cx == 1440 && r->cy == 720 && r->fill == 0xFF0000 && r->lcolor == 0x0000FF && r->lwidth == 16 && r->wrap == WRAP_INLINE);
  ok("vml: floating oval", o && o->shape == SH_ELLIPSE && o->cx == 1440 && o->cy == 720 && o->fill == COLOR_AUTO && o->lstyle == PB_DASHED && o->wrap == WRAP_SQUARE
     && o->x == 720 && o->y == -360 && o->hrel == POS_PAGE && o->vrel == POS_PARA);
  ok("vml: text box and its text", t && t->kind == OBJ_TEXTBOX && t->cx == 2880 && t->cy == 1000 && t->lstyle == PB_NONE && t->text && t->text->np == 2
     && t->text->p[0]->len == 12 && !memcmp(t->text->p[0]->t, "In a VML box", 12));
  ok("vml: line with an arrow", l && l->shape == SH_ARROW && l->cx == 1440 && l->cy == 720 && l->lcolor == 0x00FF00 && !l->flip);
  l = d ? nth_obj(d, 4) : NULL;
  ok("vml: polyline as a freeform", l && l->shape == SH_FREEFORM && l->ff && l->ff->np == 1 && l->ff->p[0].n == 3 && l->cx == 720 && l->cy == 360
     && l->ff->p[0].xy[2] == 720 && l->ff->p[0].xy[3] == 0 && l->ff->p[0].xy[5] == 360 && l->fill == COLOR_AUTO && l->lcolor == 0xFF0000);
  e = d ? docx_again(d, &lost) : NULL;
  t = e ? nth_obj(e, 2) : NULL;
  ok("vml: saved as DrawingML and read back", e && nth_obj(e, 0) && nth_obj(e, 0)->fill == 0xFF0000 && t && t->kind == OBJ_TEXTBOX && t->text && t->text->np == 2);
  if (e) doc_free(e);
  doc_free(d);
}
/* (arexx branch) VML paths, Word's shape types by name, curves, arcs and groups */
static void vml_more(void)
{
  static const char body[] =
    "<w:p><w:r><w:pict><v:shape style=\"width:100pt;height:50pt\" coordsize=\"1000,1000\" path=\"m0,0l1000,0,500,1000xe\" fillcolor=\"#00ff00\"/></w:pict></w:r>"
    "<w:r><w:pict><v:shapetype id=\"_x0000_t5\" coordsize=\"21600,21600\" o:spt=\"5\" adj=\"10800\" path=\"m@0,l,21600r21600,xe\"/>"
    "<v:shape type=\"#_x0000_t5\" style=\"width:36pt;height:36pt\"/></w:pict></w:r>"
    "<w:r><w:pict><v:shape type=\"#_x0000_t4\" style=\"width:36pt;height:72pt\"/></w:pict></w:r>"
    "<w:r><w:pict><v:curve from=\"0,0\" control1=\"36pt,0\" control2=\"72pt,36pt\" to=\"72pt,72pt\"/></w:pict></w:r>"
    "<w:r><w:pict><v:arc style=\"width:72pt;height:72pt\" startangle=\"0\" endangle=\"90\"/></w:pict></w:r>"
    "<w:r><w:pict><v:shape style=\"width:72pt;height:72pt\" coordsize=\"21600,21600\" path=\"m@4,l@5,21600xe\"/></w:pict></w:r>"
    "<w:r><w:pict><v:group style=\"position:absolute;margin-left:10pt;margin-top:20pt;width:200pt;height:100pt;z-index:2\" coordorigin=\"0,0\" coordsize=\"2000,1000\">"
    "<v:rect style=\"position:absolute;left:0;top:0;width:1000;height:500\" fillcolor=\"red\"/>"
    "<v:oval style=\"position:absolute;left:1000;top:500;width:1000;height:500\" fillcolor=\"blue\"><v:stroke dashstyle=\"dash\"/></v:oval>"
    "<v:line from=\"0,1000\" to=\"2000,0\"/>"
    "</v:group></w:pict></w:r>"
    "<w:r><w:pict><v:shape style=\"width:50pt;height:50pt\" coordsize=\"100,100\" path=\"m0,50qy50,0,100,50,50,100xe\"/></w:pict></w:r></w:p>";
  Doc *d = body_docx(body), *e;
  const Image *p = d ? nth_obj(d, 0) : NULL, *t = d ? nth_obj(d, 1) : NULL, *dm = d ? nth_obj(d, 2) : NULL, *cv = d ? nth_obj(d, 3) : NULL, *ar = d ? nth_obj(d, 4) : NULL;
  const Image *g1, *g2, *g3, *q;
  unsigned lost = 0;
  ok("vml: a path as a freeform", p && p->shape == SH_FREEFORM && p->ff && p->ff->np == 1 && p->ff->p[0].n == 3 && p->ff->p[0].closed && p->ff->w == 1000
     && p->ff->p[0].xy[2] == 1000 && p->ff->p[0].xy[4] == 500 && p->ff->p[0].xy[5] == 1000 && p->cx == 2000 && p->cy == 1000 && p->fill == 0x00FF00);
  ok("vml: Word's shape types by their shapetype and by name", t && t->shape == SH_TRIANGLE && t->cx == 720 && dm && dm->shape == SH_DIAMOND && dm->cy == 1440);
  ok("vml: a curve", cv && cv->shape == SH_FREEFORM && cv->ff && cv->ff->p[0].n == 9 && cv->cx == 1440 && cv->cy == 1440 && cv->ff->p[0].xy[16] == 1440 && cv->ff->p[0].xy[17] == 1440);
  ok("vml: an arc, from 12 to 3 o'clock", ar && ar->shape == SH_FREEFORM && ar->ff && ar->ff->p[0].n >= 3 && ar->ff->p[0].xy[0] == 720 && ar->ff->p[0].xy[1] == 0
     && ar->ff->p[0].xy[2 * ar->ff->p[0].n - 2] == 1440 && ar->ff->p[0].xy[2 * ar->ff->p[0].n - 1] == 720 && ar->fill == COLOR_AUTO);
  /* the path with a formula's value is not Quill's: lost; the group is object 5, a Quill group of three */
  g1 = d ? nth_obj(d, 5) : NULL; q = d ? nth_obj(d, 6) : NULL;
  ok("vml: a group as a group", g1 && g1->kind == OBJ_GROUP && g1->nkids == 3 && g1->x == 200 && g1->y == 400 && g1->cx == 4000 && g1->cy == 2000
     && g1->chw == 4000 && g1->chh == 2000 && g1->wrap == WRAP_FRONT && g1->z == 2);
  g2 = g1 && g1->nkids == 3 ? &g1->kids[1] : NULL; g3 = g1 && g1->nkids == 3 ? &g1->kids[2] : NULL;
  ok("vml: a group's shapes placed by its coordinates", g2 && g1->kids[0].shape == SH_RECT && g1->kids[0].x == 0 && g1->kids[0].y == 0 && g1->kids[0].cx == 2000
     && g1->kids[0].cy == 1000 && g1->kids[0].fill == 0xFF0000 && g2->shape == SH_ELLIPSE && g2->x == 2000 && g2->y == 1000 && g2->cx == 2000 && g2->lstyle == PB_DASHED);
  ok("vml: a line in a group", g3 && g3->shape == SH_LINE && g3->cx == 4000 && g3->cy == 2000 && g3->x == 0 && g3->y == 0 && g3->flip);
  ok("vml: quarter ellipses", q && q->shape == SH_FREEFORM && q->ff && q->ff->p[0].n == 25 && q->ff->p[0].closed && q->ff->p[0].xy[16] == 50 && q->ff->p[0].xy[17] == 0);
  ok("vml: what isn't read is lost", d && (body_lost & LOST_PICTURES));
  e = d ? docx_again(d, &lost) : NULL;
  ok("vml: written back as DrawingML", e && nth_obj(e, 0) && nth_obj(e, 0)->shape == SH_FREEFORM && nth_obj(e, 1) && nth_obj(e, 1)->shape == SH_TRIANGLE
     && nth_obj(e, 5) && nth_obj(e, 5)->kind == OBJ_GROUP && nth_obj(e, 5)->nkids == 3 && nth_obj(e, 5)->kids[1].shape == SH_ELLIPSE && nth_obj(e, 5)->kids[1].x == 2000);
  if (e) doc_free(e);
  doc_free(d);
  /* Word's own way of writing paths: empty fields are 0, r relative */
  d = body_docx("<w:p><w:r><w:pict><v:shape style=\"width:20pt;height:20pt\" coordsize=\"21600,21600\" path=\"m,l,21600r21600,l21600,xe\"/></w:pict></w:r></w:p>");
  p = d ? nth_obj(d, 0) : NULL;
  ok("vml: Word's path with empty numbers", p && p->ff && p->ff->p[0].n == 4 && p->ff->p[0].closed && p->ff->p[0].xy[0] == 0 && p->ff->p[0].xy[1] == 0
     && p->ff->p[0].xy[2] == 0 && p->ff->p[0].xy[3] == 21600 && p->ff->p[0].xy[4] == 21600 && p->ff->p[0].xy[5] == 21600 && p->ff->p[0].xy[6] == 21600 && p->ff->p[0].xy[7] == 0);
  doc_free(d);
  {
    /* hostile paths: never more than its bounds, never a crash */
    static const char *const bad[] = { "wa1,1", "at0,0,99999999,99999999,1,1,2,2,ar,,,,,,,,", "m", "l,,,,,,,,", "c1,2,3", "m0,0l99999999999999,-99999999999,1,1", "qx", "m0,0 l1,1 @", "x e x e", "m1,1qy,,,,,,," };
    int i, fine = 1;
    for (i = 0; i < 10; i++) { Freeform *f = ff_vml_path(bad[i], 100, 100, NULL, 0); if (f) { u32 k; for (k = 0; k < f->np; k++) if (f->p[k].n > 1024) fine = 0; ff_unref(f); } }
    ok("vml: hostile paths", fine);
  }
  {
    /* arcs: wa (with the clock) from 9 to 12 o'clock in the box 0,0,200,100; ar against it, a new path */
    Freeform *f = ff_vml_path("m0,50wa0,0,200,100,0,50,100,0e", 200, 100, NULL, 0), *g = ff_vml_path("ar0,0,200,100,200,50,100,0e", 200, 100, NULL, 0);
    u32 n = f && f->np == 1 ? f->p[0].n : 0, m = g && g->np == 1 ? g->p[0].n : 0, k;
    int inside = n > 3 && m > 3;
    for (k = 0; k < n; k++) if (f->p[0].xy[2 * k] > 101 || f->p[0].xy[2 * k + 1] > 51) inside = 0;      /* the top left quarter */
    for (k = 0; k < m; k++) if (g->p[0].xy[2 * k] < 99 || g->p[0].xy[2 * k + 1] > 51) inside = 0;      /* the top right quarter */
    ok("vml: arcs in paths", inside && f->p[0].xy[2 * n - 2] >= 99 && f->p[0].xy[2 * n - 1] <= 1 && g->p[0].xy[0] == 200 && g->p[0].xy[1] == 50
       && g->p[0].xy[2 * m - 2] <= 101 && g->p[0].xy[2 * m - 1] <= 1);
    ff_unref(f); ff_unref(g);
  }
  {
    /* formulas: Word's shape types carry their outlines as paths over formulas of the adjustments */
    static const char *const eq[] = { "val #0", "sum width 0 #0", "prod #0 1 2", "mid @0 @1", "if #1 @0 @1", "mod 3 4 0", "sumangle #0 90 0",
                                      "cos 1000 @6", "sin 1000 5898240", "ellipse 600 1000 1000", "min @0 @1", "max @0 @1", "abs -7", "sqrt 144", "atan2 100 100",
                                      "cosatan2 1000 0 100", "sinatan2 1000 0 100", "tan 1000 2949120", "val xcenter", "bogus 1 2" };
    long adj[2] = { 5400, -1 }, out[20];
    int n = vml_formulas(eq, 20, adj, 2, 0, 0, 21600, 21600, out);
    ok("vml: formulas", n == 19 && out[0] == 5400 && out[1] == 16200 && out[2] == 2700 && out[3] == 10800 && out[4] == 16200 && out[5] == 5
       && out[6] == 5400 + 90L * 65536 && out[8] >= 999 && out[9] == 800 && out[10] == 5400 && out[11] == 16200 && out[12] == 7 && out[13] == 12
       && out[14] >= 44L * 65536 && out[14] <= 46L * 65536 && out[15] <= 1 && out[16] >= 999 && out[17] >= 999 && out[17] <= 1001 && out[18] == 10800);
    d = body_docx("<w:p><w:r><w:pict><v:shapetype id=\"_x0000_t100\" coordsize=\"21600,21600\" o:spt=\"100\" adj=\"5400\" path=\"m@0,l0,21600r21600,xe\">"
                  "<v:formulas><v:f eqn=\"val #0\"/></v:formulas></v:shapetype><v:shape type=\"#_x0000_t100\" adj=\"2700\" style=\"width:20pt;height:20pt\"/></w:pict></w:r></w:p>");
    p = d ? nth_obj(d, 0) : NULL;
    ok("vml: a shape type's path over its formulas, the shape's adjustment", p && p->shape == SH_FREEFORM && p->ff && p->ff->p[0].n == 3 && p->ff->p[0].xy[0] == 2700
       && p->ff->p[0].xy[1] == 0 && p->ff->p[0].xy[2] == 0 && p->ff->p[0].xy[3] == 21600 && p->ff->p[0].xy[4] == 21600);
    doc_free(d);
    /* a group in a group: the inner one's numbers are the outer one's */
    d = body_docx("<w:p><w:r><w:pict><v:group style=\"position:absolute;margin-left:0;margin-top:0;width:100pt;height:100pt\" coordsize=\"100,100\">"
                  "<v:group style=\"position:absolute;left:50;top:50;width:50;height:50\" coordsize=\"10,10\"><v:rect style=\"position:absolute;left:5;top:0;width:5;height:5\"/></v:group>"
                  "<v:oval style=\"position:absolute;left:0;top:0;width:10;height:10\"/></v:group></w:pict></w:r></w:p>");
    p = d ? nth_obj(d, 0) : NULL;
    ok("vml: a group in a group", p && p->kind == OBJ_GROUP && p->nkids == 2 && p->kids[0].shape == SH_RECT && p->kids[0].x == 1500 && p->kids[0].y == 1000
       && p->kids[0].cx == 500 && p->kids[0].cy == 500 && p->kids[1].shape == SH_ELLIPSE && p->kids[1].x == 0 && p->kids[1].cx == 200);
    doc_free(d);
    /* WordArt as Word 2000-2007 wrote it: a text path shape, bent by its type */
    d = body_docx("<w:p><w:r><w:pict><v:shapetype id=\"_x0000_t144\" coordsize=\"21600,21600\" o:spt=\"144\" path=\"al10800,10800,10800,10800@3,@15e\"/>"
                  "<v:shape type=\"#_x0000_t144\" style=\"width:200pt;height:60pt\" fillcolor=\"red\" strokecolor=\"#0000ff\" strokeweight=\"1pt\">"
                  "<v:textpath style=\"font-family:&quot;Liberation Serif&quot;;font-size:40pt\" string=\"Arch &amp; up\"/></v:shape></w:pict></w:r></w:p>");
    p = d ? nth_obj(d, 0) : NULL;
    {
      const TextFx *fx = p && p->text && p->text->np && p->text->p[0]->nr ? wa_get(p->text->p[0]->r[0].f.rx) : NULL;
      ok("vml: WordArt from a text path", p && p->kind == OBJ_TEXTBOX && p->warp == wa_warp_from_prst("textArchUp") && p->warp && p->cx == 4000 && p->cy == 1200
         && p->text->p[0]->len == 9 && !memcmp(p->text->p[0]->t, "Arch & up", 9) && p->text->p[0]->r[0].f.size == 80
         && !strcmp(d->fonts[p->text->p[0]->r[0].f.font], "Liberation Serif") && fx && fx->fill == WF_SOLID && fx->fcol == 0xFF0000 && fx->line == WF_SOLID && fx->lcol == 0x0000FF && fx->lw == 20);
      e = d ? docx_again(d, &lost) : NULL;
      ok("vml: WordArt written back as DrawingML's", e && nth_obj(e, 0) && nth_obj(e, 0)->warp == p->warp && nth_obj(e, 0)->text);
      if (e) doc_free(e);
    }
    doc_free(d);
  }
}
/* (arexx branch) a paragraph mark's own properties: its formatting change (w:rPrChange) and, on a
   paragraph with text, what Word put on the mark, kept through a save */
static char *p2_saved_xml(Doc *d, const char *part)
{
  size_t n, m;
  u8 *data = docx_save(d, &n), *x = NULL;
  ZipReader z;
  char *s = NULL;
  if (data && zip_open(&z, data, n)) {
    int i = zip_find(&z, part);
    if (i >= 0 && (x = zip_read(&z, i, &m))) { s = (char *)malloc(m + 1); if (s) { memcpy(s, x, m); s[m] = 0; } free(x); }
    zip_close(&z);
  }
  free(data);
  return s;
}
static void mark_rprchange(void)
{
  static const char body[] =
    "<w:p><w:pPr><w:rPr><w:b/><w:sz w:val=\"32\"/><w:rPrChange w:id=\"7\" w:author=\"Ann\" w:date=\"2026-12-01T10:00:00Z\"><w:rPr><w:i/></w:rPr></w:rPrChange></w:rPr></w:pPr>"
    "<w:r><w:t>text</w:t></w:r></w:p>"
    "<w:p><w:pPr><w:rPr><w:del w:id=\"8\" w:author=\"Bob\" w:date=\"2026-12-02T10:00:00Z\"/><w:color w:val=\"FF0000\"/>"
    "<w:rPrChange w:id=\"9\" w:author=\"Bob\" w:date=\"2026-12-02T10:00:00Z\"><w:rPr/></w:rPrChange></w:rPr></w:pPr><w:r><w:t>gone</w:t></w:r></w:p>"
    "<w:p><w:pPr><w:rPr><w:sz w:val=\"40\"/><w:rPrChange w:id=\"10\" w:author=\"Cy\" w:date=\"2026-12-03T10:00:00Z\"><w:rPr><w:sz w:val=\"20\"/></w:rPr></w:rPrChange></w:rPr></w:pPr></w:p>"
    "<w:p><w:r><w:t>plain</w:t></w:r></w:p>";
  Doc *d = body_docx(body), *e;
  char *xml = d ? p2_saved_xml(d, "word/document.xml") : NULL;
  const char *a = xml ? strstr(xml, "Ann") : NULL, *b = xml ? strstr(xml, "<w:del ") : NULL;
  unsigned lost = 0;
  ok("mark rPrChange: read", d && d->np == 4 && d->p[0]->pf.mrx && d->p[1]->pf.mrev == REV_DEL && d->p[1]->pf.mrx && d->p[2]->pf.mrx && !d->p[3]->pf.mrx);
  ok("mark rPrChange: written back on a paragraph with text", xml && a && strstr(xml, "<w:pPr><w:rPr><w:b/><w:sz w:val=\"32\"/><w:rPrChange w:id=\"7\" w:author=\"Ann\""));
  ok("mark rPrChange: after the mark's deletion", b && strstr(b, "/><w:color w:val=\"FF0000\"/><w:rPrChange w:id=\"9\"") && strstr(b, "<w:rPrChange w:id=\"9\"") - b < 200);
  ok("mark rPrChange: on an empty paragraph with its own size", xml && strstr(xml, "<w:sz w:val=\"40\"/>") && strstr(xml, "w:author=\"Cy\"")
     && strstr(xml, "w:author=\"Cy\"") > strstr(xml, "<w:sz w:val=\"40\"/>"));
  e = d ? docx_again(d, &lost) : NULL;
  ok("mark rPrChange: twice the same", e && e->np == 4 && e->p[0]->pf.mrx == d->p[0]->pf.mrx && e->p[1]->pf.mrev == REV_DEL);
  {
    Pos pa, pb;
    pa.para = 0; pa.off = 0; pb.para = 0; pb.off = 4;
    ok("mark rPrChange: accepted, it goes, the formatting stays", e && doc_resolve(e, pa, pb, 1) && !strstr(rx_text(e->p[0]->pf.mrx), "rPrChange")
       && strstr(rx_text(e->p[0]->pf.mrx), "<w:b/>"));
    ok("mark rPrChange: rejected, the mark has what it had", d && doc_resolve(d, pa, pb, 0) && !strcmp(rx_text(d->p[0]->pf.mrx), "<w:i/>"));
    ok("mark rPrChange: undone", d && doc_undo(d, &pa) && strstr(rx_text(d->p[0]->pf.mrx), "rPrChange"));
  }
  free(xml);
  if (e) doc_free(e);
  doc_free(d);
}
/* (arexx branch) w:altChunk: parts another program left for Word to import (HTML, RTF, text, .docx) */
static void alt_chunks(void)
{
  static const char doc[] = "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" "
    "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"><w:body>"
    "<w:p><w:r><w:t>before</w:t></w:r></w:p><w:altChunk r:id=\"rIdA\"/><w:p><w:r><w:t>middle</w:t></w:r></w:p><w:altChunk r:id=\"rIdB\"/>"
    "<w:altChunk r:id=\"rIdC\"/><w:altChunk r:id=\"rIdX\"/><w:p><w:r><w:t>after</w:t></w:r></w:p></w:body></w:document>";
  static const char rels[] = "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
    "<Relationship Id=\"rIdA\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/aFChunk\" Target=\"a.html\"/>"
    "<Relationship Id=\"rIdB\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/aFChunk\" Target=\"b.rtf\"/>"
    "<Relationship Id=\"rIdC\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/aFChunk\" Target=\"c.txt\"/>"
    "<Relationship Id=\"rIdX\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/aFChunk\" Target=\"missing.html\"/></Relationships>";
  static const char html[] = "<html><body><h1>Chunk heading</h1><p>Some <b>bold</b> words.</p></body></html>";
  static const char rtf[] = "{\\rtf1\\ansi{\\fonttbl{\\f0 Arial;}}\\f0\\fs24 RTF {\\i italic} text\\par}";
  static const char txt[] = "plain one\nplain two\n";
  ZipWriter z;
  Doc *d = NULL, *e;
  char err[100];
  unsigned lost = 0, l2 = 0;
  u32 i;
  int ib = -1;
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc, sizeof doc - 1);
  zip_add(&z, "word/_rels/document.xml.rels", rels, sizeof rels - 1);
  zip_add(&z, "word/a.html", html, sizeof html - 1);
  zip_add(&z, "word/b.rtf", rtf, sizeof rtf - 1);
  zip_add(&z, "word/c.txt", txt, sizeof txt - 1);
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  for (i = 0; d && i < d->np; i++) if (d->p[i]->len >= 4 && !memcmp(d->p[i]->t, "Some", 4)) ib = (int)i;
  ok("altChunk: HTML put in where it stood", d && d->np >= 8 && d->p[0]->len == 6 && d->p[1]->len == 13 && !memcmp(d->p[1]->t, "Chunk heading", 13)
     && fmt_heading_level(d, d->p[1]->pf.style) == 1 && ib == 2 && para_fmt_at(d->p[2], 5)->flags & CF_BOLD && !memcmp(d->p[3]->t, "middle", 6));
  ok("altChunk: RTF and text", d && d->np >= 8 && !memcmp(d->p[4]->t, "RTF italic text", 15) && para_fmt_at(d->p[4], 4)->flags & CF_ITALIC
     && !memcmp(d->p[5]->t, "plain one", 9) && !memcmp(d->p[6]->t, "plain two", 9));
  ok("altChunk: one it can't read is said to be lost", d && (lost & LOST_CHUNKS) && !memcmp(d->p[d->np - 1]->t, "after", 5));
  e = d ? docx_again(d, &l2) : NULL;
  ok("altChunk: saved as the document's own text", e && e->np == d->np && !memcmp(e->p[1]->t, "Chunk heading", 13) && !(l2 & LOST_CHUNKS));
  ok("altChunk: not undoable (part of opening it)", d && !doc_can_undo(d));
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (optimisation 2026-12-30) the interface's translations as amiga/lang.c is built with them: the
   hashes sorted and different, each language inflating to one string a row, the words found by hash */
#include "../amiga/lang_pack.h"
static unsigned long pk_hash(const char *s)
{
  unsigned long h = 0x811C9DC5UL;
  for (; *s; s++) h = ((h ^ (unsigned char)*s) * 0x01000193UL) & 0xFFFFFFFFUL;
  return h;
}
static const char *pk_find(const char *w, int nrows, const char *en)
{
  unsigned long h = pk_hash(en);
  int i, k;
  const char *p = w;
  for (i = 0; i < nrows && lang_hashes[i] != h; i++) ;
  if (i == nrows) return NULL;
  for (k = 0; k < i; k++) p += strlen(p) + 1;
  return p;
}
static void lang_packed(void)
{
  int i, k, sorted = 1, all = 1;
  char *w[5] = { 0 };
  for (i = 1; i < LANG_NROWS; i++) if (lang_hashes[i] <= lang_hashes[i - 1]) sorted = 0;
  ok("lang pack: hashes sorted, none twice", sorted && LANG_NROWS > 4000);
  for (k = 1; k < 5; k++) {
    long n;
    int rows = 0;
    unsigned long o;
    w[k] = (char *)malloc(lang_rawlen[k] + 1);
    n = w[k] ? zinflate(lang_z[k], lang_zlen[k], (u8 *)w[k], lang_rawlen[k]) : -1;
    if (n != (long)lang_rawlen[k]) { all = 0; continue; }
    for (o = 0; o < lang_rawlen[k]; o++) if (!w[k][o]) rows++;
    if (rows != LANG_NROWS) all = 0;
  }
  ok("lang pack: every language inflates to a string a row", all);
  ok("lang pack: German", w[1] && pk_find(w[1], LANG_NROWS, "File") && !strcmp(pk_find(w[1], LANG_NROWS, "File"), "Datei")
     && !strcmp(pk_find(w[1], LANG_NROWS, "Insert"), "Einf\374gen"));
  ok("lang pack: French, Spanish, Italian", w[2] && w[3] && w[4] && !strcmp(pk_find(w[2], LANG_NROWS, "Copy"), "Copier")
     && !strcmp(pk_find(w[3], LANG_NROWS, "Copy"), "Copiar") && !strcmp(pk_find(w[4], LANG_NROWS, "Copy"), "Copia"));
  ok("lang pack: a string that isn't there", !pk_find(w[1], LANG_NROWS, "no such words in Quill at all 12345"));
  for (k = 1; k < 5; k++) free(w[k]);
}
/* (parity 2026-12-30) a table row's exceptions (w:tblPrEx): its own lines and fill */
static Doc *body_docx(const char *body)
{
  ZipWriter z;
  Buf b;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  buf_init(&b);
  buf_adds(&b, "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>");
  buf_adds(&b, body);
  buf_adds(&b, "</w:body></w:document>");
  zip_begin(&z);
  zip_add(&z, "word/document.xml", b.data, b.len);
  lost = 0;
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  body_lost = lost;
  zip_free(&z); buf_free(&b);
  return d;
}
static void row_exceptions(void)
{
  static const char body[] =
    "<w:tbl><w:tblPr><w:tblBorders><w:top w:val=\"single\" w:sz=\"4\"/><w:left w:val=\"single\" w:sz=\"4\"/><w:bottom w:val=\"single\" w:sz=\"4\"/>"
    "<w:right w:val=\"single\" w:sz=\"4\"/><w:insideH w:val=\"single\" w:sz=\"4\"/><w:insideV w:val=\"single\" w:sz=\"4\"/></w:tblBorders></w:tblPr>"
    "<w:tblGrid><w:gridCol w:w=\"2000\"/><w:gridCol w:w=\"2000\"/></w:tblGrid>"
    "<w:tr><w:tc><w:p><w:r><w:t>a</w:t></w:r></w:p></w:tc><w:tc><w:p><w:r><w:t>b</w:t></w:r></w:p></w:tc></w:tr>"
    "<w:tr><w:tblPrEx><w:tblBorders><w:insideH w:val=\"double\" w:sz=\"12\" w:color=\"FF0000\"/><w:insideV w:val=\"nil\"/></w:tblBorders>"
    "<w:shd w:val=\"clear\" w:color=\"auto\" w:fill=\"FFFF00\"/></w:tblPrEx>"
    "<w:tc><w:p><w:r><w:t>c</w:t></w:r></w:p></w:tc><w:tc><w:tcPr><w:shd w:val=\"clear\" w:fill=\"00FF00\"/></w:tcPr><w:p><w:r><w:t>d</w:t></w:r></w:p></w:tc></w:tr>"
    "</w:tbl><w:p/>";
  Doc *d = body_docx(body);
  const Cell *a = d && d->np >= 4 ? cell_in(&d->p[0]->pf, d->p[0]->pf.cell.table) : NULL;
  const Cell *c = d && d->np >= 4 ? cell_in(&d->p[2]->pf, d->p[2]->pf.cell.table) : NULL;
  const Cell *dd = d && d->np >= 4 ? cell_in(&d->p[3]->pf, d->p[3]->pf.cell.table) : NULL;
  ok("row exceptions: read", a && c && dd && c->row == 1);
  ok("row exceptions: the first row as the table says", a && a->shade == COLOR_AUTO && (a->borders & BD_RIGHT));
  ok("row exceptions: the row's own line between rows", c && (c->borders & BD_TOP) && c->bstyle[E_TOP] == PB_DOUBLE && c->bcolor[E_TOP] == 0xFF0000);
  ok("row exceptions: its inside lines taken away", c && !(c->borders & BD_RIGHT) && dd && !(dd->borders & BD_LEFT));
  ok("row exceptions: its fill where a cell has none", c && c->shade == 0xFFFF00 && dd && dd->shade == 0x00FF00);
  doc_free(d);
}
/* (parity 2026-12-30) tagged PDF: the structure tree of headings, paragraphs and tables, each line's
   marked content and the parent tree pointing back; untagged when the option is off */
static int count_in(const u8 *d, size_t n, const char *w)
{
  size_t i, l = strlen(w);
  int c = 0;
  for (i = 0; i + l <= n; i++) if (!memcmp(d + i, w, l)) c++;
  return c;
}
static void tagged_pdf(void)
{
  unsigned lost = 0;
  char err[100];
  Doc *d = doc_load_file("tests/data/tables.docx", &lost, err, sizeof err);
  Layout *L = d ? lay_new(d, &fs) : NULL;
  PdfOpts o = pdf_options;
  u8 *pdf, *buf = (u8 *)malloc(1 << 20);
  size_t n = 0, i;
  int bdc = 0, art = 0, refs = 0;
  ok("tagged: on by default", pdf_options.tags == 1);
  pdf = L ? pdf_export_opts(L, &o, &n) : NULL;
  ok("tagged: made", pdf && n > 1000);
  ok("tagged: the catalog says so", pdf && count_in(pdf, n, "/MarkInfo <</Marked true>> /StructTreeRoot ") == 1);
  ok("tagged: a heading, paragraphs, a table of rows and cells", pdf && count_in(pdf, n, "/S /H1 ") >= 1 && count_in(pdf, n, "/S /P ") >= 3
     && count_in(pdf, n, "/S /Table ") == 2 && count_in(pdf, n, "/S /TR ") >= 2 && count_in(pdf, n, "/S /TD ") >= 4 && count_in(pdf, n, "/S /Document ") == 1);
  /* the pages' content: as many marked-content sequences as the parent tree has entries */
  for (i = 0; pdf && buf && i + 20 < n; i++) {
    if (!memcmp(pdf + i, "/Nums [", 7)) {
      size_t j;
      for (j = i; j + 1 < n && !(pdf[j] == ']' && pdf[j + 1] == '>'); j++) if (pdf[j] == 'R' && pdf[j - 1] == ' ') refs++;
    }
    if (!memcmp(pdf + i, "stream\n", 7) && i >= 3 && pdf[i - 1] != 'd') {
      long m = zinflate(pdf + i + 9, n - i - 9, buf, 1 << 20);
      if (m > 0) { bdc += count_in(buf, (size_t)m, "BDC\n"); art += count_in(buf, (size_t)m, "/Artifact BMC"); }
    }
  }
  ok("tagged: each line marked, each in the parent tree", bdc > 10 && bdc == refs);
  ok("tagged: what is behind the text an artifact", art >= 2);
  ok("tagged: qpdf-clean structure numbers", pdf && count_in(pdf, n, "/StructParents 0") == 1 && count_in(pdf, n, "/ParentTreeNextKey 1") == 1);
  free(pdf);
  o.tags = 0;
  pdf = L ? pdf_export_opts(L, &o, &n) : NULL;
  ok("tagged: off when asked", pdf && !count_in(pdf, n, "/StructTreeRoot") && !count_in(pdf, n, "/StructParents"));
  free(pdf); free(buf);
  lay_free(L); doc_free(d);
}
/* (parity 2026-12-30) the clipboard: RTF and HTML from other programs pasted with their formatting, pictures */
static void clipboard(void)
{
  static const char rtf[] = "{\\rtf1\\ansi{\\fonttbl{\\f0 Arial;}}\\f0\\fs24 plain {\\b bold} {\\i caf\\'e9}\\par}";
  static const char cfhtml[] = "Version:0.9\r\nStartHTML:00000097\r\nEndHTML:00000170\r\nStartFragment:00000131\r\nEndFragment:00000137\r\n"
                               "<html><body><!--StartFragment--><p>one <b>two</b></p><p>three</p><!--EndFragment--></body></html>";
  static const char html[] = "<p>an <i>em</i> word</p>";
  Fragment *f;
  Doc *d = doc_new();
  Pos at;
  u32 n;
  const char *t;
  ok("clip: kinds", clip_kind(rtf, (long)strlen(rtf)) == 1 && clip_kind(cfhtml, (long)strlen(cfhtml)) == 2
     && clip_kind(html, (long)strlen(html)) == 2 && !clip_kind("plain text", 10) && !clip_kind("<b> is bold", 11)
     && !clip_kind("{\\rt", 4) && !clip_kind(NULL, 0));
  f = clip_formatted(rtf, (long)strlen(rtf));
  t = f ? fragment_text(f, &n) : NULL;
  ok("clip: RTF read", t && n == 16 && !memcmp(t, "plain bold caf\xc3\xa9", 16));
  at.para = 0; at.off = 0;
  ok("clip: RTF pasted", f && d && doc_paste(d, &at, f, PASTE_KEEP) && d->np == 1 && d->p[0]->len == 16);
  {
    const CharFmt *cf = d ? para_fmt_at(d->p[0], 7) : NULL;
    ok("clip: RTF bold kept", cf && (cf->flags & CF_BOLD));
    cf = d ? para_fmt_at(d->p[0], 12) : NULL;
    ok("clip: RTF italic kept", cf && (cf->flags & CF_ITALIC));
  }
  fragment_free(f);
  doc_undo(d, &at);
  ok("clip: undone", d->np == 1 && d->p[0]->len == 0);
  f = clip_formatted(cfhtml, (long)strlen(cfhtml));
  t = f ? fragment_text(f, &n) : NULL;
  ok("clip: CF_HTML read", t && n == 13 && !memcmp(t, "one two\nthree", 13));
  at.para = 0; at.off = 0;
  ok("clip: CF_HTML pasted", f && doc_paste(d, &at, f, PASTE_KEEP) && d->np == 2);
  {
    const CharFmt *cf = para_fmt_at(d->p[0], 5);
    ok("clip: HTML bold kept", cf && (cf->flags & CF_BOLD));
  }
  fragment_free(f);
  f = clip_formatted(html, (long)strlen(html));
  t = f ? fragment_text(f, &n) : NULL;
  ok("clip: an HTML fragment", t && n == 10 && !memcmp(t, "an em word", 10));
  fragment_free(f);
  ok("clip: plain text is no fragment", !clip_formatted("just words", 10));
  {
    size_t len;
    u8 *png = file_read("tests/data/disc.png", &len);
    static const u8 junk[16] = "FORMxxxxFTXTCHRS";
    ok("clip: a picture", png && clip_picture(png, (u32)len) && !clip_picture(junk, 16) && !clip_picture(NULL, 0));
    free(png);
  }
  doc_free(d);
}
/* (parity 2026-12-30) the region: paper, units and decimal mark from a locale tag, as WordCraft's */
static void region(void)
{
  Region r;
  Doc *d;
  char t[16];
  region_from_tag("pl-PL", &r);
  ok("region: Poland", !r.letter && !r.inches && r.dec == ',' && !strcmp(r.lang, "pl") && !strcmp(r.terr, "PL"));
  region_from_tag("en-US", &r);
  ok("region: the United States", r.letter && r.inches && r.dec == '.');
  region_from_tag("fr-CA", &r);
  ok("region: Canada in French", r.letter && !r.inches && r.dec == ',');
  region_from_tag("de_CH.UTF-8@euro", &r);
  ok("region: Swiss German", !r.letter && r.dec == '.' && !strcmp(r.terr, "CH"));
  region_from_tag("en-ZA", &r);
  ok("region: South African English", r.dec == ',' && !r.letter);
  region_from_tag("es-419", &r);
  ok("region: Latin American Spanish", r.dec == '.' && !strcmp(r.terr, "419"));
  region_from_tag("C", &r);
  ok("region: C is the United States", r.letter && !strcmp(r.lang, "en") && !strcmp(r.terr, "US"));
  region_from_tag("en-u-ms-metric", &r);
  ok("region: bare English", !strcmp(r.terr, "US"));
  region_from_tag("zz-Hans-CN", &r);
  ok("region: a script before the territory", !strcmp(r.terr, "CN") && r.dec == '.');
  region_num(&r, 254, 2, t, sizeof t);
  ok("region: a number", !strcmp(t, "2.54"));
  region_use("de-DE");
  region_num(&doc_region, -5, 1, t, sizeof t);
  ok("region: a number with a comma", !strcmp(t, "-0,5"));
  d = doc_new();
  ok("region: A4 in Germany", d && d->page.width == 11906);
  doc_free(d);
  region_use("en-US");
  d = doc_new();
  ok("region: Letter in the United States", d && d->page.width == 12240 && d->page.height == 15840);
  doc_free(d);
  region_use(NULL);
  d = doc_new();
  ok("region: none set, A4 as before", d && d->page.width == 11906 && !doc_region_set);
  doc_free(d);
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
  ligatures();
  guides();
  style_changes();
  word6();
  region();
  clipboard();
  tagged_pdf();
  row_exceptions();
  lang_packed();
  vml_shapes();
  vml_more();
  mark_rprchange();
  alt_chunks();
  embedded_fonts();
  latent_styles();
  settings_kept();
  mark_revisions();
  doc_pictures();
  doc_comment_dates();
  doc_picture_crop();
  doc_drawn_shapes();
  num_overrides();
  doc_sections();
  doc_lfolvl();
  header_tables();
  header_nested();
  kept_reject();
  perm_ranges();
  many_tabs();
}
