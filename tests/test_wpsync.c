/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_wpsync.c - the WordCraft sync of 2026-12 (docs/wordcraft-gap.md against WordCraft e862c6a):
 * the layout, format and editing behaviour taken in from WordCraft's changes since 22a73d9, each
 * check naming the WordCraft issue it follows.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testutil.h"
#include "../core/zip.h"
#include "../core/layout.h"
#include "../core/table.h"
#include "../core/proflang.h"
#include "../core/toc.h"
#include "../core/refs.h"
#include "../core/field.h"
#include "../core/pdf.h"
#include "../core/review.h"
#include "../core/compare.h"
#include "../core/tblquick.h"
#include "../core/merge.h"
#include "../core/edcmd.h"
#include "../core/intl.h"
#include "../core/bidi.h"

/* a .docx made of a document.xml body (the w: namespace only), read with docx_load */
static Doc *mini(const char *body)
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
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  buf_free(&doc);
  return d;
}
static u32 para_page(Layout *L, u32 p) { return L->placed[L->pl[p].placed0].page; }
#define PLAIN "<w:p><w:pPr><w:spacing w:after=\"0\"/></w:pPr><w:r><w:t>Line</w:t></w:r></w:p>"

/* the most plain lines before a closing paragraph (with extra pPr) that keep it on the first page */
static int fill_to_foot(const char *close, const char *after)
{
  int n;
  for (n = 20; n < 80; n++) {
    Buf b;
    Doc *d;
    Layout *L;
    int i, p0;
    buf_init(&b);
    for (i = 0; i < n; i++) buf_adds(&b, PLAIN);
    buf_adds(&b, close);
    buf_adds(&b, after);
    d = mini(b.data);
    L = lay_new(d, &fs); lay_update(L);
    p0 = para_page(L, (u32)n) == 0;
    lay_free(L); doc_free(d); buf_free(&b);
    if (!p0) return n - 1;
  }
  return -1;
}

/* WordCraft #6835: keep with next on a section's last paragraph, the next section on a new page */
static void keepnext_sections(void)
{
  const char *closing = "<w:p><w:pPr><w:keepNext/><w:spacing w:after=\"0\"/><w:sectPr><w:type w:val=\"nextPage\"/></w:sectPr></w:pPr><w:r><w:t>Closing</w:t></w:r></w:p>";
  const char *plainclose = "<w:p><w:pPr><w:spacing w:after=\"0\"/><w:sectPr><w:type w:val=\"nextPage\"/></w:sectPr></w:pPr><w:r><w:t>Closing</w:t></w:r></w:p>";
  const char *next = "<w:p><w:r><w:t>Next section</w:t></w:r></w:p>";
  int a = fill_to_foot(plainclose, next), b = fill_to_foot(closing, next);
  ok("sync keepnext: a section's last paragraph kept with a new page's first stays at the foot", a > 0 && a == b);
}

/* WordCraft #6434: spaces hanging past the margin stop at it */
static void hanging_spaces(void)
{
  Buf b;
  Doc *d;
  Layout *L;
  int i;
  buf_init(&b);
  buf_adds(&b, "<w:p><w:r><w:t xml:space=\"preserve\">");
  for (i = 0; i < 9; i++) buf_adds(&b, "word ");
  for (i = 0; i < 120; i++) buf_adds(&b, " ");
  buf_adds(&b, "next</w:t></w:r></w:p>");
  d = mini(b.data);
  L = lay_new(d, &fs); lay_update(L);
  {
    ParaLay *pl = &L->pl[0];
    Line *ln = &pl->lines[0];
    u32 k;
    i32 x = 0;
    for (k = ln->box0; k < ln->box0 + ln->nbox; k++) if (pl->boxes[k].x + pl->boxes[k].w > x) x = pl->boxes[k].x + pl->boxes[k].w;
    ok("sync hanging spaces: the line's spaces end at the margin", pl->nlines == 2 && x <= pl->avail && x > pl->avail - 200);
  }
  lay_free(L); doc_free(d); buf_free(&b);
}

/* WordCraft #8020: Read Mode's column holds a negatively indented table */
static void reading_tables(void)
{
  Doc *d = mini("<w:tbl><w:tblPr><w:tblInd w:w=\"-1440\" w:type=\"dxa\"/></w:tblPr><w:tblGrid><w:gridCol w:w=\"3000\"/></w:tblGrid>"
                "<w:tr><w:tc><w:p><w:r><w:t>Cell</w:t></w:r></w:p></w:tc></w:tr></w:tbl><w:p/>");
  Layout *L = lay_new(d, &fs);
  i32 x0, x1;
  L->webw = 5040;
  lay_update(L);
  x0 = L->ncells ? L->cells[0].x : 0;
  L->reading = 1;
  { u32 i; for (i = 0; i < L->npl; i++) L->pl[i].laid = 0; }
  lay_update(L);
  x1 = L->ncells ? L->cells[0].x : 0;
  ok("sync read mode: a negatively indented table moved into the column", L->ncells && d->ntables && d->tables[0].indent < 0 && x1 == x0 - d->tables[0].indent);
  lay_free(L); doc_free(d);
}

/* WordCraft #6326, #6013: new cells take the row's font (not its link) and the text's language */
static void table_cells(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0), c;
  CharFmt *f;
  doc_insert(d, &a, "Bonjour", 7, NULL);
  doc_set_lang(d, P(0, 0), P(0, 7), 1234, 0);
  a = P(0, 7);
  ok("sync table: inserted", tbl_insert(d, &a, 1, 2, 8000));
  f = para_fmt_at(d->p[1], 0);
  ok("sync table: the new cells in the text's language (WordCraft #6013)", in_table(&d->p[1]->pf) && f->lang == 1234);
  /* a bold, linked first cell: a row below it takes bold, not the link */
  c = P(1, 0);
  doc_insert(d, &c, "x", 1, NULL);
  d->p[1]->r[0].f.flags |= CF_BOLD; d->p[1]->r[0].f.size = 32; d->p[1]->r[0].f.link = 1;
  c = P(1, 0);
  ok("sync table: a row inserted", tbl_row_insert(d, &c, 1));
  f = &d->p[c.para]->r[0].f;
  ok("sync table: the new row's cells keep the row's font, not its link (WordCraft #6326)", (f->flags & CF_BOLD) && f->size == 32 && !f->link);
  doc_free(d);
}

/* WordCraft #5859: a text box pasted in its own document is a box of its own */
static void textbox_paste(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0);
  int k = doc_add_shape(d, -1, 2000, 1000), k2;
  char ref[8];
  Fragment *fr;
  pic_utf8(ref, k);
  doc_insert(d, &a, ref, 4, NULL);
  fr = doc_fragment(d, P(0, 0), P(0, 4));
  a = P(0, 4);
  ok("sync paste: a text box pasted", fr && doc_paste(d, &a, fr, PASTE_KEEP));
  k2 = d->p[0]->len >= 8 ? pic_index(d->p[0]->t + 4) : -1;
  ok("sync paste: the copy is an object of its own (WordCraft #5859)", k2 >= 0 && k2 != k && d->images[k2].kind == OBJ_TEXTBOX && d->images[k2].text != d->images[k].text);
  fragment_free(fr);
  doc_free(d);
}

/* WordCraft a552c4bd, 1a86fd08: after a new table of contents the caret is past it */
static void toc_caret(void)
{
  Doc *d = doc_new();
  Layout *L = lay_new(d, &fs);
  Pos at = P(0, 0), st, en;
  int again;
  lay_update(L);
  ok("sync toc: inserted in an empty document", !toc_exists(d) && doc_toc(d, L, &at, &again) && toc_exists(d));
  ok("sync toc: the caret on a paragraph after it (WordCraft a552c4bd)", refs_block_find(d, BK_TOC, 0, &st, &en) >= 0 && at.para > en.para && at.para < d->np && !in_table(&d->p[at.para]->pf));
  doc_undo(d, &at);
  ok("sync toc: one undo step", d->np == 1 && d->p[0]->len == 0 && !toc_exists(d));
  lay_free(L); doc_free(d);
}

/* WordCraft #3670: an index in a text box is found, so a second one isn't put in */
static void index_elsewhere(void)
{
  Doc *d = doc_new();
  int k = doc_add_shape(d, -1, 3000, 2000), f;
  char m[8];
  Story *s = d->images[k].text;
  ok("sync index: none anywhere", !refs_block_elsewhere(d, BK_INDEX));
  if (s && !s->np && (s->p = (Para **)malloc(sizeof(Para *)))) { s->p[0] = para_new(&d->styles[0].pf, &d->styles[0].cf); s->np = 1; }   /* (a new box's story is empty) */
  if (!s || !s->np) { ok("sync index: the text box has a story", 0); doc_free(d); return; }
  f = field_new(d, " INDEX \\c \"2\" ", 0);
  fmark_utf8(m, f, 0); para_append(s->p[0], m, 4, &s->p[0]->r[0].f);
  fmark_utf8(m, f, 1); para_append(s->p[0], m, 4, &s->p[0]->r[0].f);
  ok("sync index: one in a text box is found (WordCraft #3670)", f >= 0 && refs_block_elsewhere(d, BK_INDEX) && !refs_block_elsewhere(d, BK_TOA));
  doc_free(d);
}

/* WordCraft 4c913ffd, 7fa77df5: hidden proofing marks and the zoom kept through a save */
static void settings_kept(void)
{
  Doc *d = doc_new(), *e;
  unsigned lost;
  d->hidespell = 1; d->hidegram = 1; d->zoompct = 140; d->zoomfit = ZF_BESTFIT;
  e = docx_again(d, &lost);
  ok("sync settings: hideSpellingErrors, hideGrammaticalErrors and w:zoom kept", e && e->hidespell && e->hidegram && e->zoompct == 140 && e->zoomfit == ZF_BESTFIT);
  doc_free(e);
  d->hidespell = d->hidegram = 0; d->zoompct = 0; d->zoomfit = 0;
  e = docx_again(d, &lost);
  ok("sync settings: none written when not set", e && !e->hidespell && !e->hidegram && !e->zoompct && !e->zoomfit);
  doc_free(e); doc_free(d);
}

/* WordCraft 1e1bd7e0: a PAGEREF to a bookmark the document hasn't shows Word's error; a SEQ in a
   tracked deletion doesn't count */
static void field_results(void)
{
  Doc *d = mini("<w:p><w:r><w:t xml:space=\"preserve\">See page </w:t></w:r><w:fldSimple w:instr=\" PAGEREF nosuch \\h \"><w:r><w:t>3</w:t></w:r></w:fldSimple></w:p>");
  Layout *L = d ? lay_new(d, &fs) : NULL;
  char out[LAY_FIELD_TEXT];
  u32 k;
  int found = 0;
  out[0] = 0;
  if (L) {
    lay_update(L);
    for (k = 0; k < L->pl[0].nboxes; k++) if (L->pl[0].boxes[k].kind == BX_FIELD) { lay_field_text(L, d->p[0], &L->pl[0].boxes[k], 0, out); found = 1; }
  }
  ok("sync fields: a PAGEREF to a missing bookmark shows Word's error (WordCraft 1e1bd7e0)", found && !strcmp(out, "Error! Bookmark not defined."));
  if (L) lay_free(L);
  doc_free(d);
  d = mini("<w:p><w:del w:id=\"1\" w:author=\"A\"><w:r><w:fldChar w:fldCharType=\"begin\"/></w:r><w:r><w:delInstrText> SEQ Figure </w:delInstrText></w:r>"
           "<w:r><w:fldChar w:fldCharType=\"separate\"/></w:r><w:r><w:delText>1</w:delText></w:r><w:r><w:fldChar w:fldCharType=\"end\"/></w:r></w:del></w:p>"
           "<w:p><w:fldSimple w:instr=\" SEQ Figure \"><w:r><w:t>2</w:t></w:r></w:fldSimple></w:p>");
  if (d) field_update_all(d, NULL);
  ok("sync fields: a SEQ in a tracked deletion doesn't count", d && d->np == 2 && strstr(d->p[1]->t, "1") && !strstr(d->p[1]->t, "2"));
  doc_free(d);
}

/* WordCraft #5232: PDF pages draw tracked changes in Track Changes Options' colours and marks */
static u32 seen_color;
static int seen_ul = -9, seen_strike = -9;
static int grab_run(void *ctx, const PdfTextRun *r)
{
  (void)ctx;
  if (r->kind == PT_TEXT && r->f && r->f->rev == REV_INS) { seen_color = r->color; seen_ul = r->ul; seen_strike = r->strike; }
  return 0;
}
static void pdf_revisions(void)
{
  Doc *d = mini("<w:p><w:ins w:id=\"1\" w:author=\"Ann\" w:date=\"2026-12-01T10:00:00Z\"><w:r><w:t>new words</w:t></w:r></w:ins></w:p>");
  Layout *L = d ? lay_new(d, &fs) : NULL;
  RvOpts keep = rv_opts;
  u32 w, h;
  u8 *rgb;
  if (!L) { ok("sync pdf revisions: read", 0); doc_free(d); return; }
  rv_opts.inscolor = 0x0000FF; rv_opts.insmark = RVO_DUNDERLINE;
  lay_update(L);
  rgb = pdf_page_rgb_text(L, 0, 20, &w, &h, grab_run, NULL);
  ok("sync pdf revisions: an insertion in the options' colour and mark (WordCraft #5232)", rgb && seen_color == 0x0000FF && seen_ul == UL_DOUBLE && seen_strike == 0);
  free(rgb);
  rv_opts = keep;
  lay_free(L); doc_free(d);
}

/* WordCraft #6767: an arrow's line stops inside its head; a short line's head is no longer than it */
static void arrows(void)
{
  i32 x, y, ah[6];
  shape_arrow_stop(3000, 0, 100, &x, &y);
  ok("sync arrows: a thick line stops where the head is as wide as it", x == 2900 && y == 0);
  shape_arrowhead(60, 0, 20, ah);
  ok("sync arrows: a short line's head is as long as the line, not longer", ah[0] == 60 && ah[2] == 0 && ah[4] == 0);
}

/* WordCraft c6d71b82: a numbered list interrupted by a paragraph goes on counting in HTML and Markdown */
extern const DocFormat fmt_html, fmt_markdown;
static void list_resumed(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0);
  int l;
  size_t n;
  char *h, *m;
  doc_insert(d, &a, "One\nStill one\nTwo", 17, NULL);
  l = doc_new_list(d, 1);
  doc_list_apply(d, 0, 0, l);
  doc_list_apply(d, 2, 2, l);
  h = (char *)fmt_html.save(d, &n);
  m = (char *)fmt_markdown.save(d, &n);
  ok("sync lists: HTML goes on counting after an interruption (WordCraft c6d71b82)", h && strstr(h, "start=\"2\""));
  ok("sync lists: so does Markdown", m && strstr(m, "2. Two"));
  free(h); free(m); doc_free(d);
}

/* WordCraft #6086: Compare finds a picture replaced by another of the same size */
static Doc *pic_doc(int mutate)
{
  Doc *d = doc_new();
  Pos p = P(0, 0);
  FILE *f = fopen("tests/data/disc.png", "rb");
  u8 *b = NULL;
  long n = 0;
  char ref[8];
  int k;
  if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET); b = (u8 *)malloc((size_t)n); if (b && fread(b, 1, (size_t)n, f) != (size_t)n) n = 0; fclose(f); }
  if (!b || n < 100) { free(b); return d; }
  if (mutate) b[n - 40] ^= 0x55;
  doc_insert(d, &p, "pic ", 4, NULL);
  k = doc_add_image(d, b, (u32)n, 0, 0);
  pic_utf8(ref, k);
  doc_insert(d, &p, ref, 4, NULL);
  doc_insert(d, &p, " end", 4, NULL);
  doc_clear_undo(d);
  return d;
}
static void compare_pictures(void)
{
  CompareOpts o;
  Doc *a = pic_doc(0), *b = pic_doc(1), *c = pic_doc(0);
  compare_defaults(&o);
  ok("sync compare: a picture replaced by one of the same size is a change (WordCraft #6086)", a->nimages == 1 && doc_compare(a, b, &o) >= 1);
  ok("sync compare: the same picture is none", doc_compare(a, c, &o) == 0);
  doc_free(a); doc_free(b); doc_free(c);
}

/* WordCraft #4053: lists too big are refused, not cut short */
static void big_lists(void)
{
  Buf b;
  Doc *d = doc_new();
  Pos at = P(0, 0);
  MergeData *m;
  int i;
  buf_init(&b);
  for (i = 0; i < 70; i++) buf_adds(&b, "x,");
  buf_adds(&b, "x\n");
  ok("sync csv: a table of more than 64 columns refused", !tbl_from_csv(d, &at, b.data, b.len, 9000) && tbl_csv_refused == TQ_COLS && d->np == 1);
  b.len = 0;
  for (i = 0; i < 4001; i++) buf_adds(&b, "a,b\n");
  ok("sync csv: a table of more than 4000 rows refused", !tbl_from_csv(d, &at, b.data, b.len, 9000) && tbl_csv_refused == TQ_ROWS && d->np == 1);
  b.len = 0;
  for (i = 0; i < 300; i++) buf_adds(&b, "f,");
  buf_adds(&b, "f\n");
  m = md_load_text((const u8 *)b.data, b.len);
  ok("sync recipients: more than 256 fields refused while read", !m && md_refused == MDR_COLS);
  md_free(m);
  b.len = 0;
  buf_adds(&b, "Name,Town\nAnn,Leeds\n");
  m = md_load_text((const u8 *)b.data, b.len);
  ok("sync recipients: a small list still read", m && m->nrows == 1 && md_refused == MDR_OK);
  md_free(m);
  buf_free(&b); doc_free(d);
}

/* WordCraft #6518: Backspace over one character carries its format to the typing after */
static void backspace_carry(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0);
  CharFmt cf;
  char ref[8];
  doc_insert(d, &a, "ab", 2, NULL);
  d->p[0]->r[0].f.flags |= CF_BOLD; d->p[0]->r[0].f.link = 3;
  ok("sync backspace: a linked character carries nothing", !doc_carry_fmt(d, P(0, 1), P(0, 2), &cf));
  d->p[0]->r[0].f.link = 0;
  ok("sync backspace: one character's format carried (WordCraft #6518)", doc_carry_fmt(d, P(0, 1), P(0, 2), &cf) && (cf.flags & CF_BOLD) && !cf.link && !cf.rev);
  ok("sync backspace: two characters (a word) carry nothing", !doc_carry_fmt(d, P(0, 0), P(0, 2), &cf));
  pic_utf8(ref, 0);
  a = P(0, 2);
  doc_insert(d, &a, ref, 4, NULL);
  ok("sync backspace: an object carries nothing", !doc_carry_fmt(d, P(0, 2), P(0, 6), &cf));
  doc_free(d);
}

/* WordCraft #4126: a selected picture is told apart from a text box (Return leaves it be) */
static void picture_selected(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0);
  char ref[8];
  int k = doc_add_shape(d, SH_RECT, 1000, 1000), t = doc_add_shape(d, -1, 1000, 1000);
  pic_utf8(ref, k); doc_insert(d, &a, ref, 4, NULL);
  pic_utf8(ref, t); doc_insert(d, &a, ref, 4, NULL);
  ok("sync enter: a shape selected (either way round) counts", doc_sel_picture(d, P(0, 0), P(0, 4)) && doc_sel_picture(d, P(0, 4), P(0, 0)));
  ok("sync enter: a text box doesn't, nor a caret", !doc_sel_picture(d, P(0, 4), P(0, 8)) && !doc_sel_picture(d, P(0, 0), P(0, 0)));
  doc_free(d);
}

/* WordCraft #5428: a picture's room is its text column's width */
static void picture_room(void)
{
  Doc *d = doc_new();
  ESel s;
  i32 one, two;
  s.anchor = s.caret = P(0, 0);
  one = ec_text_width(d, 0);
  ok("sync picture room: two columns made", ec_columns(d, &s, 2));
  two = ec_text_width(d, 0);
  ok("sync picture room: in two columns, one column's width (WordCraft #5428)", two < one / 2 + 10 && two > one / 2 - 720);
  doc_free(d);
}

/* WordCraft 3d04c471, fe1cecbb: a caption kept with a table with a heading row: never left at the
   foot of a page without the heading row and the first row's start */
static void keep_with_table(void)
{
  int n, bad = 0, tried = 0;
  for (n = 30; n < 70; n++) {
    Buf b;
    Doc *d;
    Layout *L;
    int i;
    buf_init(&b);
    for (i = 0; i < n; i++) buf_adds(&b, PLAIN);
    buf_adds(&b, "<w:p><w:pPr><w:keepNext/><w:spacing w:after=\"240\"/></w:pPr><w:r><w:t>Caption</w:t></w:r></w:p>"
                 "<w:tbl><w:tblGrid><w:gridCol w:w=\"4000\"/></w:tblGrid>"
                 "<w:tr><w:trPr><w:tblHeader/></w:trPr><w:tc><w:p><w:r><w:t>Head</w:t></w:r></w:p></w:tc></w:tr>"
                 "<w:tr><w:trPr><w:cantSplit/></w:trPr><w:tc><w:p><w:r><w:t>Row one</w:t></w:r></w:p><w:p><w:r><w:t>Row one b</w:t></w:r></w:p></w:tc></w:tr></w:tbl><w:p/>");
    d = mini(b.data);
    L = lay_new(d, &fs); lay_update(L);
    tried++;
    if (para_page(L, (u32)n) != para_page(L, (u32)n + 2)) bad++;      /* the caption apart from the first body row */
    lay_free(L); doc_free(d); buf_free(&b);
  }
  ok("sync keep with table: a caption stays with the heading row and the first row", tried && !bad);
}

/* WordCraft ace8f18c: a picture alone on a line in double spacing: the picture and one mark-height
   of leading, no descent */
static void picture_line(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0);
  char ref[8];
  int k = doc_add_shape(d, SH_RECT, 2000, 2000);
  Layout *L;
  ParaFmt pf;
  i32 h1, h2;
  d->images[k].wrap = WRAP_INLINE;
  pic_utf8(ref, k);
  doc_insert(d, &a, ref, 4, NULL);
  L = lay_new(d, &fs); lay_update(L);
  h1 = L->pl[0].lines[0].height;
  memset(&pf, 0, sizeof pf); pf.linerule = LS_AUTO; pf.line = 480;
  doc_para_format(d, 0, 0, PM_LINE, &pf);
  lay_update(L);
  h2 = L->pl[0].lines[0].height;
  ok("sync picture line: double spacing adds one mark height, no descent (WordCraft ace8f18c)", h1 > 2000 && h2 > h1 && h2 - 2000 < 400);
  lay_free(L); doc_free(d);
}

/* WordCraft #5947: a paragraph style resets direct formatting most of the paragraph has, keeps the rest */
static void style_resets(void)
{
  Doc *d = doc_new();
  Pos a = P(0, 0);
  int h1 = doc_style(d, "Heading1");
  doc_insert(d, &a, "All bold here\nOne bold word", 27, NULL);
  d->p[0]->r[0].f.flags |= CF_STRIKE;                      /* the whole first paragraph, and its mark */
  d->p[0]->r[0].f.hl = HL_ON | 0xFFFF00;                   /* highlight stays whatever it covers */
  {
    CharFmt b = d->p[1]->r[0].f;
    b.flags |= CF_STRIKE;
    doc_format(d, P(1, 4), P(1, 8), CM_STRIKE, &b);
  }
  if (h1 < 0) h1 = doc_style(d, "heading 1");
  ok("sync style reset: Heading 1 found", h1 > 0);
  doc_apply_style(d, 0, 0, h1);
  ok("sync style reset: strike on the whole paragraph goes (WordCraft #5947), highlight stays", !(d->p[0]->r[0].f.flags & CF_STRIKE) && d->p[0]->r[0].f.hl == (HL_ON | 0xFFFF00));
  doc_apply_style(d, 1, 1, h1);
  ok("sync style reset: one struck word in a paragraph stays struck", (para_fmt_at(d->p[1], 5)->flags & CF_STRIKE) && !(para_fmt_at(d->p[1], 1)->flags & CF_STRIKE));
  doc_free(d);
}

/* WordCraft 5bf3ffb9: percentage cell widths size the columns, whichever rows give them */
static void pct_widths(void)
{
  Doc *d = mini("<w:tbl><w:tblPr><w:tblW w:w=\"9000\" w:type=\"dxa\"/></w:tblPr><w:tblGrid><w:gridCol w:w=\"4500\"/><w:gridCol w:w=\"4500\"/></w:tblGrid>"
                "<w:tr><w:tc><w:tcPr><w:tcW w:w=\"1250\" w:type=\"pct\"/></w:tcPr><w:p/></w:tc><w:tc><w:p/></w:tc></w:tr>"
                "<w:tr><w:tc><w:p/></w:tc><w:tc><w:tcPr><w:tcW w:w=\"75%\" w:type=\"pct\"/></w:tcPr><w:p/></w:tc></w:tr></w:tbl><w:p/>");
  ok("sync pct widths: 25% and 75% of a 9000-twip table (WordCraft 5bf3ffb9)", d && d->ntables == 1 && d->tables[0].grid[0] == 2250 && d->tables[0].grid[1] == 6750);
  doc_free(d);
  d = mini("<w:tbl><w:tblGrid><w:gridCol w:w=\"4500\"/><w:gridCol w:w=\"4500\"/></w:tblGrid>"
           "<w:tr><w:tc><w:tcPr><w:tcW w:w=\"1000\" w:type=\"pct\"/></w:tcPr><w:p/></w:tc><w:tc><w:tcPr><w:tcW w:w=\"4500\" w:type=\"dxa\"/></w:tcPr><w:p/></w:tc></w:tr></w:tbl><w:p/>");
  ok("sync pct widths: a cell in twips keeps the grid", d && d->tables[0].grid[0] == 4500 && d->tables[0].grid[1] == 4500);
  doc_free(d);
}

/* WordCraft #7941: Word Count can take in text boxes, footnotes and endnotes */
static void word_count_extra(void)
{
  Doc *d = mini("<w:p><w:r><w:t>One two</w:t></w:r></w:p>");
  int k = doc_add_shape(d, -1, 2000, 1000);
  Story *s = d->images[k].text;
  char ref[8];
  Pos a = P(0, 7), b;
  DocCount c0, c1;
  if (s && !s->np && (s->p = (Para **)malloc(sizeof(Para *)))) { s->p[0] = para_new(&d->styles[0].pf, &d->styles[0].cf); s->np = 1; }
  b = P(0, 0);
  if (s && s->np) para_append(s->p[0], "three four five", 15, &s->p[0]->r[0].f);
  pic_utf8(ref, k);
  doc_insert(d, &a, ref, 4, NULL);
  (void)b;
  doc_count(d, 0, &c0);
  doc_count(d, 1, &c1);
  ok("sync word count: the body alone, and with its text box (WordCraft #7941)", c0.words == 2 && c1.words == 5 && c0.chars == 7 && c1.chars == 7 + 15);
  doc_free(d);
}

/* WordCraft #4852: a run marked w:cs is bold and italic only by w:bCs and w:iCs */
static void cs_bold(void)
{
  Doc *d = mini("<w:p><w:r><w:rPr><w:b/><w:i/><w:cs/></w:rPr><w:t>plain</w:t></w:r><w:r><w:rPr><w:b/><w:bCs/><w:cs/></w:rPr><w:t>bold</w:t></w:r>"
                "<w:r><w:rPr><w:b/><w:rtl/></w:rPr><w:t>rtl</w:t></w:r></w:p>");
  CharFmt a, b, c;
  unsigned lost;
  Doc *e;
  if (!d) { ok("sync cs: read", 0); return; }
  a = *para_fmt_at(d->p[0], 0); b = *para_fmt_at(d->p[0], 5); c = *para_fmt_at(d->p[0], 9);
  intl_look(d, &a, SCR_CS); intl_look(d, &b, SCR_CS); intl_look(d, &c, SCR_CS);
  ok("sync cs: w:b and w:i alone don't make w:cs text bold or italic (WordCraft #4852)", !(a.flags & (CF_BOLD | CF_ITALIC)));
  ok("sync cs: w:bCs does, doubled or not", (b.flags & CF_BOLD) != 0);
  ok("sync cs: right-to-left text without w:cs still borrows w:b", (c.flags & CF_BOLD) != 0);
  e = docx_again(d, &lost);
  if (e) { a = *para_fmt_at(e->p[0], 0); b = *para_fmt_at(e->p[0], 5); intl_look(e, &a, SCR_CS); intl_look(e, &b, SCR_CS); }
  ok("sync cs: the same after a save", e && !(a.flags & CF_BOLD) && (b.flags & CF_BOLD));
  doc_free(e); doc_free(d);
}

/* WordCraft #2702: a font that isn't here is drawn in its font table's w:altName */
static void font_alt(void)
{
  ZipWriter z;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  const char *doc = "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>"
                    "<w:p><w:r><w:rPr><w:rFonts w:ascii=\"NoSuchFace\" w:hAnsi=\"NoSuchFace\"/></w:rPr><w:t>alt</w:t></w:r></w:p></w:body></w:document>";
  const char *ft = "<?xml version=\"1.0\"?><w:fonts xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
                   "<w:font w:name=\"NoSuchFace\"><w:altName w:val=\"Courier New\"/><w:family w:val=\"modern\"/></w:font></w:fonts>";
  Layout *L;
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc, strlen(doc));
  zip_add(&z, "word/fontTable.xml", ft, strlen(ft));
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  if (!d) { ok("sync font alt: read", 0); return; }
  L = lay_new(d, &fs);
  {
    FaceSize *got = lay_face(L, &d->p[0]->r[0].f), *mono;
    CharFmt m = d->p[0]->r[0].f;
    m.font = (u8)doc_font(d, "Liberation Mono");
    mono = lay_face(L, &m);
    ok("sync font alt: drawn in its altName's stand-in (WordCraft #2702)", d->nfalts == 1 && got && mono && got->face == mono->face);
  }
  lay_free(L); doc_free(d);
}

void test_wpsync(void)
{
  font_alt();
  cs_bold();
  word_count_extra();
  pct_widths();
  style_resets();
  picture_line();
  keep_with_table();
  picture_room();
  picture_selected();
  backspace_carry();
  big_lists();
  compare_pictures();
  list_resumed();
  arrows();
  pdf_revisions();
  field_results();
  settings_kept();
  index_elsewhere();
  toc_caret();
  table_cells();
  textbox_paste();
  reading_tables();
  keepnext_sections();
  hanging_spaces();
}
