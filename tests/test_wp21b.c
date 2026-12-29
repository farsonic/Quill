/* test_wp21b.c - the native tests of WP21b Table drawing and cell options (docs/wordcraft-gap.md); this file belongs
   to that package. Checks with ok() (tests/testutil.h); coretest.c's main() calls test_wp21b() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/table.h"
#include "../core/tstyle.h"
#include "../core/layout.h"
#include "../core/tbldraw.h"
#include "../core/pdf.h"
#include "../core/zip.h"

/* bytes found in a buffer */
static int has_bytes(const u8 *h, size_t n, const char *needle)
{
  size_t k = strlen(needle), i;
  for (i = 0; i + k <= n; i++) if (!memcmp(h + i, needle, k)) return 1;
  return 0;
}
/* text in one of a PDF's (deflated) streams */
static int pdf_has(const u8 *pdf, size_t n, const char *needle)
{
  size_t i;
  u8 *out = (u8 *)malloc(1 << 20);
  int found = 0;
  if (!out) return 0;
  for (i = 0; i + 9 < n && !found; i++)
    if (!memcmp(pdf + i, "stream\n", 7)) {
      long m = zinflate(pdf + i + 9, n - i - 9, out, 1 << 20);
      if (m > 0 && has_bytes(out, (size_t)m, needle)) found = 1;
    }
  free(out);
  return found;
}

/* a document "Before", a rows x cols table whose cells read A, B, C..., then "After" */
static Doc *grid_doc(int rows, int cols, i32 width)
{
  Doc *d = doc_new();
  Pos c = doc_start(d);
  int r, k;
  doc_insert(d, &c, "Before\nAfter", 12, NULL);
  c = P(1, 0);
  tbl_insert(d, &c, rows, cols, width);
  for (r = rows - 1; r >= 0; r--)
    for (k = cols - 1; k >= 0; k--) {
      char s[2];
      Pos p = P(1 + (u32)(r * cols + k), 0);
      s[0] = (char)('A' + r * cols + k); s[1] = 0;
      doc_insert(d, &p, s, 1, NULL);
    }
  doc_clear_undo(d);
  return d;
}
/* the text of the cell at row, col of the table at paragraph 1 ("?" if there is none) */
static const char *cell_at(Doc *d, int row, int col)
{
  u32 k = tbl_cell_para(d, P(1, 0), row, col);
  return k == (u32)-1 ? "?" : d->p[k]->t;
}
static int row_cells(Doc *d, int row)
{
  u32 i;
  int n = 0, col = -1;
  for (i = 0; i < d->np; i++) if (d->p[i]->pf.cell.table && d->p[i]->pf.cell.row == row && d->p[i]->pf.cell.col != col) { n++; col = d->p[i]->pf.cell.col; }
  return n;
}
static const CellBox *box_of(Layout *L, int row, int col)
{
  u32 i;
  for (i = 0; i < L->ncells; i++) if (L->cells[i].row == row && L->cells[i].col == col && !L->cells[i].depth) return &L->cells[i];
  return NULL;
}

static void cells_options(void)
{
  Doc *d = grid_doc(2, 2, 6000), *e;
  Pos c;
  unsigned lost = 0;
  ok("cell align: bottom right", tbl_cell_align(d, P(2, 0), P(2, 0), 2, AL_RIGHT) && d->p[2]->pf.cell.valign == 2 && d->p[2]->pf.align == AL_RIGHT &&
     d->p[1]->pf.cell.valign == 0 && d->p[1]->pf.align == AL_LEFT);
  ok("cell align: a block, middle centre", tbl_cell_align(d, P(1, 0), P(4, 0), 1, AL_CENTER) && d->p[1]->pf.cell.valign == 1 && d->p[4]->pf.align == AL_CENTER);
  ok("cell align: undone in one step", doc_undo(d, &c) && d->p[4]->pf.cell.valign == 0 && d->p[2]->pf.cell.valign == 2);
  ok("text direction: turned down", tbl_cell_dir(d, P(1, 0), P(1, 0), TD_DOWN) && d->p[1]->pf.cell.tdir == TD_DOWN && d->p[2]->pf.cell.tdir == TD_HORZ);
  {
    i16 m[4] = { 100, 400, 50, 200 };
    ok("cell margins: own left and top", tbl_cell_mar(d, P(3, 0), P(3, 0), (1 << E_LEFT) | (1 << E_TOP), m) && d->p[3]->pf.cell.marset == ((1 << E_LEFT) | (1 << E_TOP)) &&
       d->p[3]->pf.cell.mar[E_LEFT] == 400 && d->p[3]->pf.cell.mar[E_RIGHT] == 0);
  }
  {
    Table *t = doc_table(d, &d->p[1]->pf), nt = *t;
    strcpy(nt.caption, "Prices"); strcpy(nt.descr, "What things cost & when");
    nt.floating = 1; nt.hanchor = TA_MARGIN; nt.vanchor = TA_TEXT; nt.xspec = PA_END; nt.ty = 240; nt.dl = 180; nt.dr = 180; nt.db = 120; nt.nooverlap = 1;
    c = P(1, 0);
    ok("alt text and floating: set on the table", tbl_set_table(d, &c, &nt) && doc_table(d, &d->p[2]->pf)->floating);
  }
  e = docx_again(d, &lost);
  ok("cell options: saved and read back", e && e->np == d->np && e->p[1]->pf.cell.tdir == TD_DOWN && e->p[2]->pf.cell.valign == 2 && e->p[2]->pf.align == AL_RIGHT &&
     e->p[3]->pf.cell.marset == ((1 << E_LEFT) | (1 << E_TOP)) && e->p[3]->pf.cell.mar[E_LEFT] == 400 && e->p[3]->pf.cell.mar[E_TOP] == 100);
  if (e) {
    Table *t = doc_table(e, &e->p[1]->pf);
    ok("alt text and floating: saved and read back", t && !strcmp(t->caption, "Prices") && !strcmp(t->descr, "What things cost & when") && t->floating &&
       t->hanchor == TA_MARGIN && t->vanchor == TA_TEXT && t->xspec == PA_END && t->ty == 240 && t->dl == 180 && t->db == 120 && t->nooverlap);
    doc_free(e);
  }
  doc_free(d);
}

static void delete_cells(void)
{
  Doc *d = grid_doc(3, 3, 6000);
  Pos c = P(2, 0);
  ok("delete cells: shift left", tbl_delete_cells(d, P(2, 0), P(2, 0), DC_LEFT, &c) && row_cells(d, 0) == 2 && !strcmp(cell_at(d, 0, 0), "A") &&
     !strcmp(cell_at(d, 0, 1), "C") && row_cells(d, 1) == 3 && !strcmp(cell_at(d, 1, 1), "E"));
  {
    Doc *e = docx_again(d, NULL);
    ok("delete cells: a short row saved (w:gridAfter) and read back", e && same_doc(d, e) && row_cells(e, 0) == 2);
    doc_free(e);
  }
  doc_undo(d, &c);
  c = P(5, 0);
  ok("delete cells: shift up", tbl_delete_cells(d, P(5, 0), P(5, 0), DC_UP, &c) && !strcmp(cell_at(d, 1, 1), "H") && !strcmp(cell_at(d, 2, 1), "") &&
     !strcmp(cell_at(d, 0, 1), "B") && !strcmp(cell_at(d, 1, 0), "D"));
  doc_undo(d, &c);
  c = P(5, 0);
  ok("delete cells: the whole row", tbl_delete_cells(d, P(5, 0), P(5, 0), DC_ROW, &c) && !strcmp(cell_at(d, 1, 0), "G") && cell_at(d, 2, 0)[0] == '?');
  doc_undo(d, &c);
  c = P(2, 0);
  ok("delete cells: two whole columns", tbl_delete_cells(d, P(2, 0), P(3, 0), DC_COL, &c) && doc_table(d, &d->p[1]->pf)->ncols == 1 &&
     !strcmp(cell_at(d, 1, 0), "D") && row_cells(d, 2) == 1 && runs_sane(d));
  doc_free(d);
}

static void turned_text(void)
{
  Doc *d = grid_doc(1, 3, 6000);
  Layout *L;
  u32 i, page;
  i32 x, y, h, len = 0;
  int turned = 0;
  Pos c = P(2, 1), hit;
  doc_insert(d, &c, "Turned cell text", 16, NULL);
  tbl_cell_dir(d, P(2, 0), P(2, 0), TD_DOWN);
  L = lay_new(d, &fs); lay_update(L);
  for (i = 0; i < L->nplaced; i++) if (L->placed[i].para == 2) { turned = L->placed[i].turn; len = L->placed[i].tlen; x = L->placed[i].x; }
  {
    const CellBox *b = box_of(L, 0, 1);
    ok("turned text: one turned line down the cell, the row as tall as it", turned == TD_DOWN && b && len > 1200 && b->h >= len);
  }
  lay_caret(L, P(2, 0), &page, &x, &y, &h);
  {
    i32 y0 = y;
    lay_caret(L, P(2, 17), &page, &x, &y, &h);
    ok("turned text: the caret lies across and moves down", lay_caret_turn == TD_DOWN && lay_caret_w > 100 && y > y0 + 600);
    hit = lay_hit(L, page, x + lay_caret_w / 2, y0 + (y - y0) * 6 / 10);
    ok("turned text: a click lands along it", hit.para == 2 && hit.off > 4 && hit.off < 17);
  }
  {
    size_t n = 0;
    u8 *pdf = pdf_export(L, &n);
    ok("turned text: a turned frame in the PDF", pdf && n && pdf_has(pdf, n, "0 -1 1 0 "));
    free(pdf);
  }
  lay_free(L);
  tbl_cell_dir(d, P(2, 0), P(2, 0), TD_UP);
  tbl_cell_format(d, P(2, 0), P(2, 0), TF_ROWH, (u32)(i32)-800);
  L = lay_new(d, &fs); lay_update(L);
  for (i = 0, turned = 0; i < L->nplaced; i++) if (L->placed[i].para == 2 && L->placed[i].turn == TD_UP) turned++;
  ok("turned text: up, wrapped in an exact row", turned >= 2 && box_of(L, 0, 1) && box_of(L, 0, 1)->h == 800);
  lay_free(L);
  doc_free(d);
}

static void margins_and_floating(void)
{
  Doc *d = grid_doc(1, 2, 3000);
  Layout *L;
  u32 i;
  i32 x0 = 0, x1 = 0, body;
  i16 m[4] = { 0, 600, 0, 0 };
  Pos c;
  L = lay_new(d, &fs); lay_update(L);
  for (i = 0; i < L->nplaced; i++) if (L->placed[i].para == 1) x0 = L->placed[i].x;
  lay_free(L);
  tbl_cell_mar(d, P(1, 0), P(1, 0), 1 << E_LEFT, m);
  L = lay_new(d, &fs); lay_update(L);
  for (i = 0; i < L->nplaced; i++) if (L->placed[i].para == 1) x1 = L->placed[i].x;
  ok("cell margins: the text further in", x1 - x0 == 600 - 108);
  lay_free(L);
  {
    /* a floating table at the right margin: the text after it runs beside it */
    Table nt = *doc_table(d, &d->p[1]->pf);
    Pos e = P(d->np - 1, 0);
    int k;
    nt.floating = 1; nt.hanchor = TA_MARGIN; nt.vanchor = TA_TEXT; nt.xspec = PA_END; nt.dl = 200;
    c = P(1, 0);
    tbl_set_table(d, &c, &nt);
    e.off = d->p[e.para]->len;
    for (k = 0; k < 30; k++) doc_insert(d, &e, " and some more words", 20, NULL);
    L = lay_new(d, &fs); lay_update(L);
    body = d->page.width - d->page.left - d->page.right;
    {
      ParaLay *pl = &L->pl[d->np - 1];
      const CellBox *b = box_of(L, 0, 0);
      Placed *p0 = &L->placed[pl->placed0];
      ok("floating table: placed at the right margin", L->ntfl == 1 && b && L->tfl[0].x + L->tfl[0].w == d->page.width - d->page.right);
      ok("floating table: the text after it wraps beside it", p0->y < L->tfl[0].y + L->tfl[0].h && pl->lines[0].width < body - 3000 + 200 &&
         L->placed[pl->placed0 + pl->nlines - 1].y >= L->tfl[0].y + L->tfl[0].h);
    }
    lay_free(L);
  }
  doc_free(d);
}

static void drawing(void)
{
  Doc *d = grid_doc(2, 2, 6000);
  Layout *L = lay_new(d, &fs);
  const CellBox *b;
  Pos c = P(1, 0);
  int ncols;
  lay_update(L);
  b = box_of(L, 0, 0);
  ok("draw table: a line down a cell splits it", b && tbl_draw_stroke(d, L, b->page, b->x + b->w / 3, b->y - 40, b->x + b->w / 3 + 10, b->y + b->h + 40, PB_DOUBLE, 8, 0xFF0000, &c) &&
     (ncols = doc_table(d, &d->p[1]->pf)->ncols) == 3 && row_cells(d, 0) == 3 && row_cells(d, 1) == 2 && !strcmp(cell_at(d, 0, 0), "A") &&
     d->p[1]->pf.cell.bstyle[E_RIGHT] == PB_DOUBLE && d->p[1]->pf.cell.bcolor[E_RIGHT] == 0xFF0000 && d->p[tbl_cell_para(d, P(1, 0), 0, 1)]->pf.cell.bstyle[E_LEFT] == PB_DOUBLE);
  lay_update(L);
  b = box_of(L, 1, 0);
  ok("draw table: a line across a row splits it in two", b && tbl_draw_stroke(d, L, b->page, b->x + 50, b->y + b->h / 2, b->x + b->w - 50, b->y + b->h / 2, 0, 0, COLOR_AUTO, &c) &&
     !strcmp(cell_at(d, 1, 0), "C") && !strcmp(cell_at(d, 2, 0), "") && d->p[tbl_cell_para(d, P(1, 0), 1, 2)]->pf.cell.vmerge == VM_START &&
     d->p[tbl_cell_para(d, P(1, 0), 2, 2)]->pf.cell.vmerge == VM_CONT);
  lay_update(L);
  {
    /* the eraser on the edge between A and the cell drawn beside it */
    const CellBox *a = box_of(L, 0, 0);
    ok("eraser: an inside edge goes, the cells merge", a && tbl_erase_stroke(d, L, a->page, a->x + a->w, a->y + a->h / 2, a->x + a->w + 5, a->y + a->h / 2, &c) &&
       d->p[tbl_cell_para(d, P(1, 0), 0, 0)]->pf.cell.span == 2);
  }
  lay_update(L);
  {
    const CellBox *a = box_of(L, 0, 0);
    ok("eraser: the outside edge loses its line", a && tbl_erase_stroke(d, L, a->page, a->x - 10, a->y + a->h / 2, a->x - 10, a->y + a->h / 2, &c) &&
       !(d->p[tbl_cell_para(d, P(1, 0), 0, 0)]->pf.cell.borders & BD_LEFT));
  }
  lay_update(L);
  {
    /* a box drawn below the table: a new table of one cell */
    u32 last = d->np - 1, page = 0;
    i32 x, y, h;
    u16 nt = (u16)d->ntables;
    lay_caret(L, P(last, 0), &page, &x, &y, &h);
    ok("draw table: a box makes a table that size", tbl_draw_stroke(d, L, page, x + 1440, y + 2, x + 1440 + 2880, y + 1000, 0, 0, COLOR_AUTO, &c) && in_table(&d->p[c.para]->pf) &&
       d->p[c.para]->pf.cell.table > nt && doc_table(d, &d->p[c.para]->pf)->grid[0] == 2880 && doc_table(d, &d->p[c.para]->pf)->indent == 1440 &&
       d->p[c.para]->pf.cell.rowh == 998);
    ok("draw table: the box is one undo step", doc_undo(d, &c) && d->ntables >= nt && !in_table(&d->p[d->np - 1]->pf) && runs_sane(d));
  }
  lay_free(L);
  doc_free(d);
}

/* a table as Word writes one: floating from the page, a cell turned upwards with its own margins,
   alternative text; read from a package made here */
static void word_xml(void)
{
  static const char *ct = "<?xml version=\"1.0\"?><Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
    "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
    "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
    "<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/></Types>";
  static const char *rels = "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
    "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/></Relationships>";
  static const char *doc = "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>"
    "<w:tbl><w:tblPr><w:tblpPr w:leftFromText=\"141\" w:rightFromText=\"141\" w:vertAnchor=\"page\" w:horzAnchor=\"page\" w:tblpX=\"2000\" w:tblpY=\"3000\"/>"
    "<w:tblOverlap w:val=\"never\"/><w:tblW w:w=\"4000\" w:type=\"dxa\"/><w:tblLook w:val=\"04A0\"/><w:tblCaption w:val=\"Rates\"/><w:tblDescription w:val=\"Rates by year\"/></w:tblPr>"
    "<w:tblGrid><w:gridCol w:w=\"2000\"/><w:gridCol w:w=\"2000\"/></w:tblGrid>"
    "<w:tr><w:trPr><w:trHeight w:val=\"1400\"/></w:trPr><w:tc><w:tcPr><w:tcW w:w=\"2000\" w:type=\"dxa\"/><w:tcMar><w:left w:w=\"300\" w:type=\"dxa\"/></w:tcMar><w:textDirection w:val=\"btLr\"/><w:vAlign w:val=\"center\"/></w:tcPr>"
    "<w:p><w:r><w:t>Up</w:t></w:r></w:p></w:tc><w:tc><w:tcPr><w:tcW w:w=\"2000\" w:type=\"dxa\"/></w:tcPr><w:p><w:r><w:t>Across</w:t></w:r></w:p></w:tc></w:tr></w:tbl>"
    "<w:p><w:r><w:t>Text</w:t></w:r></w:p></w:body></w:document>";
  ZipWriter w;
  Doc *d;
  unsigned lost = 0;
  char err[100];
  memset(&w, 0, sizeof w);
  zip_begin(&w);
  zip_add(&w, "[Content_Types].xml", ct, strlen(ct));
  zip_add(&w, "_rels/.rels", rels, strlen(rels));
  zip_add(&w, "word/document.xml", doc, strlen(doc));
  zip_finish(&w);
  d = docx_load((const u8 *)w.out.data, w.out.len, &lost, err, sizeof err);
  ok("Word's table XML: read", d && d->np >= 3);
  if (d) {
    Table *t = doc_table(d, &d->p[0]->pf);
    Layout *L;
    ok("Word's table XML: floating from the page, alt text", t && t->floating && t->hanchor == TA_PAGE && t->vanchor == TA_PAGE && t->tx == 2000 && t->ty == 3000 &&
       t->dl == 141 && t->nooverlap && !strcmp(t->caption, "Rates") && !strcmp(t->descr, "Rates by year"));
    ok("Word's table XML: a turned cell with its own margin", d->p[0]->pf.cell.tdir == TD_UP && d->p[0]->pf.cell.marset == (1 << E_LEFT) &&
       d->p[0]->pf.cell.mar[E_LEFT] == 300 && d->p[0]->pf.cell.valign == 1 && d->p[1]->pf.cell.tdir == TD_HORZ);
    L = lay_new(d, &fs); lay_update(L);
    ok("Word's table XML: placed where it says on the page", L->ntfl == 1 && L->tfl[0].x == 2000 && L->tfl[0].y == 3000);
    lay_free(L);
    doc_free(d);
  }
  zip_free(&w);
}

/* (WordCraft sync 2026-12) Paste as Nested Table: whole rows copied, pasted as a table in a cell */
static void paste_nested(void)
{
  Doc *d = grid_doc(2, 2, 8000), *e;
  Fragment *f, *g;
  Pos at, u;
  u32 np, i, a, b0;
  int inner = 0, outer_t;
  /* the whole table copied: its rows are kept; part of a cell's text is not */
  f = doc_fragment(d, P(1, 0), P(4, d->p[4]->len));
  g = doc_fragment(d, P(1, 0), P(1, 1));
  ok("nested paste: whole rows make a table", f && frag_has_table(f));
  ok("nested paste: a cell's text doesn't", (g && !frag_has_table(g)) || !g);
  fragment_free(g);
  /* into cell D (the last), after its text */
  np = d->np;
  outer_t = d->p[4]->pf.cell.table;
  at = P(4, 1);
  ok("nested paste: pasted into a cell", f && doc_paste_nested(d, &at, f) && d->np == np + 5);
  for (i = 0; i < d->np; i++) if (is_nested(&d->p[i]->pf)) inner++;
  a = 5;
  ok("nested paste: four nested paragraphs in the outer cell", inner == 4 && d->p[a]->pf.outer.table == outer_t && d->p[a]->pf.outer.row == 1 && d->p[a]->pf.outer.col == 1 &&
     d->p[a]->pf.cell.table != outer_t && !strcmp(d->p[a]->t, "A") && d->p[a + 3]->pf.cell.row == 1 && d->p[a + 3]->pf.cell.col == 1 && !strcmp(d->p[a + 3]->t, "D"));
  ok("nested paste: the cell's text before and an empty paragraph after", !strcmp(d->p[4]->t, "D") && !is_nested(&d->p[4]->pf) &&
     d->p[a + 4]->len == 0 && !is_nested(&d->p[a + 4]->pf) && d->p[a + 4]->pf.cell.table == outer_t && at.para == a + 4);
  {
    const Table *it = &d->tables[d->p[a]->pf.cell.table - 1];
    const Table *ot = &d->tables[outer_t - 1];
    i32 w = 0; int c;
    for (c = 0; c < it->ncols; c++) w += it->grid[c];
    ok("nested paste: narrowed to its cell", w <= ot->grid[1]);
  }
  {
    Layout *L = lay_new(d, &fs);
    u32 k, deep = 0;
    lay_update(L);
    for (k = 0; k < L->ncells; k++) if (L->cells[k].depth) deep++;
    ok("nested paste: laid out as a nested table", deep == 4);
    lay_free(L);
  }
  e = docx_again(d, NULL);
  inner = 0;
  for (i = 0; e && i < e->np; i++) if (is_nested(&e->p[i]->pf)) inner++;
  ok("nested paste: through .docx", e && inner == 4);
  doc_free(e);
  u = P(0, 0);
  ok("nested paste: one undo step", doc_undo(d, &u) && d->np == np && !is_nested(&d->p[5]->pf));
  /* not inside a nested table; outside tables, a table */
  at = P(0, 0);
  b0 = d->np;
  ok("nested paste: outside a table it pastes a table", doc_paste_nested(d, &at, f) && d->np == b0 + 4 && in_table(&d->p[0]->pf) && !is_nested(&d->p[0]->pf) &&
     !in_table(&d->p[4]->pf));
  fragment_free(f);
  f = doc_fragment(d, P(1, 0), P(1, 1));
  at = P(5, 0);
  ok("nested paste: no table rows, nothing", !doc_paste_nested(d, &at, f));
  fragment_free(f);
  doc_free(d);
}

/* (WordCraft sync 2026-12, #11536) a new table's cells take the font and size set at the caret */
static void table_caret_font(void)
{
  Doc *d = doc_new(), *e;
  Pos c = P(0, 0);
  CharFmt f;
  int cour;
  doc_insert(d, &c, "Text", 4, NULL);
  f = d->p[0]->r[0].f;
  cour = doc_font(d, "Courier New");
  f.font = (u8)cour; f.size = 30;
  doc_format(d, P(0, 0), P(0, 4), CM_FONT | CM_SIZE, &f);
  c = P(0, 4);
  ok("table caret font: inserted", tbl_insert(d, &c, 1, 2, 8000) && d->np >= 3 && in_table(&d->p[1]->pf));
  ok("table caret font: the cells in the caret's font and size", d->p[1]->r[0].f.font == cour && d->p[1]->r[0].f.size == 30 && d->p[2]->r[0].f.size == 30);
  e = docx_again(d, NULL);
  ok("table caret font: kept through .docx", e && e->np >= 3 && !strcmp(e->fonts[e->p[1]->r[0].f.font], "Courier New") && e->p[1]->r[0].f.size == 30);
  doc_free(e); doc_free(d);
  /* the style's own font: nothing of the caret's */
  d = doc_new(); c = P(0, 0);
  doc_insert(d, &c, "Text", 4, NULL);
  tbl_insert(d, &c, 1, 1, 8000);
  ok("table caret font: else the Normal style's", d->np >= 2 && d->p[1]->r[0].f.font == d->styles[0].cf.font && d->p[1]->r[0].f.size == d->styles[0].cf.size);
  doc_free(d);
}

void test_wp21b(void)
{
  paste_nested();
  table_caret_font();
  word_xml();
  cells_options();
  delete_cells();
  turned_text();
  margins_and_floating();
  drawing();
}
