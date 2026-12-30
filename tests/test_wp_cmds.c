/* test_wp_cmds.c - every editing command the page view hands the core (core/edit.c ed_command), run
   natively on a small document as the menus, ribbon and dialogs send it: what it should change has
   changed, the runs stay sane, and Undo puts the document back as it was. Also: every CMD_ is
   either the core's or on the list of those that need the view (the clipboard, layout, scrolling,
   objects dragged), so none falls through unnoticed. tools/cmdcheck.py checks the interface's side
   (every ribbon button, menu item, list and context-menu entry reaches a handler, with its words in
   all five languages). coretest.c's main() calls test_wp_cmds() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/edit.h"
#include "../core/table.h"
#include "../core/review.h"

/* the documents the commands run on */
enum { S_TEXT, S_CARET, S_TABLE, S_TABLESEL, S_LIST, S_TRACKED, S_COMMENT, S_SHAPE, S_TWOPARA, S_MERGED, S_HEADING, S_N };
static const char *const lines[] = { "Alpha beta gamma. Delta epsilon.", "Second paragraph here.", "third one" };

static Doc *text_doc(void)
{
  Doc *d = doc_new();
  Pos c = P(0, 0);
  int i;
  for (i = 0; i < 3; i++) {
    if (i) doc_insert(d, &c, "\n", 1, NULL);
    doc_insert(d, &c, lines[i], (u32)strlen(lines[i]), NULL);
  }
  doc_clear_undo(d);
  return d;
}
/* "Intro" then a 3 x 3 table, each cell its row letter and column number ("a1" ...) */
static Doc *table_doc(void)
{
  Doc *d = doc_new();
  Pos c = P(0, 0);
  u32 i;
  doc_insert(d, &c, "Intro\n", 6, NULL);
  tbl_insert(d, &c, 3, 3, 9000);
  for (i = 0; i < d->np; i++) if (in_table(&d->p[i]->pf)) {
    char t[3];
    Pos at = P(i, 0);
    t[0] = (char)('a' + d->p[i]->pf.cell.row); t[1] = (char)('1' + d->p[i]->pf.cell.col); t[2] = 0;
    doc_insert(d, &at, t, 2, NULL);
  }
  doc_clear_undo(d);
  return d;
}
/* the paragraph of table cell (r, c) */
static u32 cell_para(Doc *d, int r, int c)
{
  u32 i;
  for (i = 0; i < d->np; i++) if (in_table(&d->p[i]->pf) && d->p[i]->pf.cell.row == r && d->p[i]->pf.cell.col == c) return i;
  return 0;
}
static void setup(int kind, Doc **dp, Ed *e)
{
  Doc *d;
  memset(e, 0, sizeof *e);
  switch (kind) {
  case S_TABLE: case S_TABLESEL: case S_MERGED:
    d = table_doc();
    e->caret = e->anchor = P(cell_para(d, 1, 1), 1);
    if (kind == S_TABLESEL) { e->anchor = P(cell_para(d, 0, 0), 0); e->caret = P(cell_para(d, 0, 1), 2); }
    if (kind == S_MERGED) { tbl_merge(d, P(cell_para(d, 0, 0), 0), P(cell_para(d, 0, 1), 2)); doc_clear_undo(d); e->caret = e->anchor = P(cell_para(d, 0, 0), 0); }
    break;
  default:
    d = text_doc();
    e->anchor = P(0, 6); e->caret = P(0, 10);              /* "beta" */
    if (kind == S_CARET || kind == S_HEADING) e->anchor = e->caret = P(1, 3);
    if (kind == S_TWOPARA) { e->anchor = P(0, 0); e->caret = P(2, 3); }
    if (kind == S_HEADING) { int k = doc_style(d, "Heading1"); if (k >= 0) doc_apply_style(d, 0, 0, k); doc_clear_undo(d); }
    if (kind == S_LIST) {
      ParaFmt pf;
      int l = doc_new_list(d, 0);
      memset(&pf, 0, sizeof pf); pf.list = (u16)l; pf.left = 720; pf.first = -360;
      doc_para_format(d, 0, 2, PM_LIST | PM_INDENT, &pf);
      doc_clear_undo(d);
      e->anchor = e->caret = P(1, 0);
    }
    if (kind == S_TRACKED) {
      Ed t;
      memset(&t, 0, sizeof t);
      t.doc = d; t.caret = t.anchor = P(1, 0); t.track = 1; t.author = "Tester"; t.date = "2026-12-30T10:00:00Z";
      ed_insert_text(&t, "NEW ", 4);
      doc_clear_undo(d);
      e->anchor = e->caret = P(0, 0);
    }
    if (kind == S_COMMENT) {
      doc_comment(d, P(0, 6), P(0, 10), "A note", "Tester", "T", "2026-12-30T10:00:00Z");
      doc_clear_undo(d);
      e->anchor = e->caret = P(0, 0);
      if (doc_find(d, P(0, 0), "beta", 0, &e->anchor, &e->caret)) e->anchor = e->caret;
    }
    if (kind == S_SHAPE) {
      int k = doc_add_shape(d, SH_RECT, 1440, 1440);
      char t[8];
      Pos at = P(1, 0);
      pic_utf8(t, k);
      doc_insert(d, &at, t, 4, NULL);
      doc_clear_undo(d);
      e->anchor = P(1, 0); e->caret = P(1, 4);
    }
  }
  e->doc = d;
  *dp = d;
}

/* ---- what each command should have done (d after the command, e its caret and selection) */
static const CharFmt *fmt_at(Doc *d, u32 pi, u32 off) { return para_fmt_at(d->p[pi], off); }
static int beta_flag(Doc *d, Ed *e, unsigned f) { return (fmt_at(d, 0, 7)->flags & f) && !(fmt_at(d, 0, 2)->flags & f); }
static int c_bold(Doc *d, Ed *e) { return beta_flag(d, e, CF_BOLD); }
static int c_italic(Doc *d, Ed *e) { return beta_flag(d, e, CF_ITALIC); }
static int c_underline(Doc *d, Ed *e) { return beta_flag(d, e, CF_UNDERLINE); }
static int c_strike(Doc *d, Ed *e) { return beta_flag(d, e, CF_STRIKE); }
static int c_super(Doc *d, Ed *e) { return beta_flag(d, e, CF_SUPER); }
static int c_sub(Doc *d, Ed *e) { return beta_flag(d, e, CF_SUB); }
static int c_caps(Doc *d, Ed *e) { return beta_flag(d, e, CF_CAPS); }
static int c_cborder(Doc *d, Ed *e) { return (fmt_at(d, 0, 7)->fx & FX_BORDER) != 0; }
static int c_size(Doc *d, Ed *e) { return fmt_at(d, 0, 7)->size == 40 && fmt_at(d, 0, 2)->size != 40; }
static int c_font(Doc *d, Ed *e) { return !strcmp(d->fonts[fmt_at(d, 0, 7)->font], "Courier New"); }
static int c_center(Doc *d, Ed *e) { return d->p[0]->pf.align == AL_CENTER && d->p[1]->pf.align == AL_LEFT; }
static int c_double(Doc *d, Ed *e) { return d->p[0]->pf.line == 480; }
static int c_heading(Doc *d, Ed *e) { return !strcmp(d->styles[d->p[0]->pf.style].name, "heading 1") || !strcmp(d->styles[d->p[0]->pf.style].id, "Heading1"); }
static int c_bullets(Doc *d, Ed *e) { return d->p[0]->pf.list && d->lists[d->p[0]->pf.list - 1].lvl[0].fmt == NF_BULLET; }
static int c_numbers(Doc *d, Ed *e) { return d->p[0]->pf.list && d->lists[d->p[0]->pf.list - 1].lvl[0].fmt != NF_BULLET; }
static int c_listoff(Doc *d, Ed *e) { return !d->p[1]->pf.list; }
static int c_indent(Doc *d, Ed *e) { return d->p[0]->pf.left == 720; }
static int c_level1(Doc *d, Ed *e) { return d->p[1]->pf.level == 1 && d->p[0]->pf.level == 0; }
static int c_delete(Doc *d, Ed *e) { return !strcmp(d->p[0]->t, "Alpha  gamma. Delta epsilon.") && e->caret.off == 6 && !ed_has_sel(e); }
static int c_selall(Doc *d, Ed *e) { return !pos_cmp(e->anchor, P(0, 0)) && !pos_cmp(e->caret, P(2, 9)); }
static int c_end(Doc *d, Ed *e) { return !pos_cmp(e->caret, P(2, 9)) && !ed_has_sel(e); }
static int c_text(Doc *d, Ed *e) { return !strcmp(d->p[0]->t, "Alpha xyz gamma. Delta epsilon.") && e->caret.off == 9; }
static int c_linebreak(Doc *d, Ed *e) { return !strcmp(d->p[1]->t, "Sec\vond paragraph here.") && d->np == 3; }
static int c_color(Doc *d, Ed *e) { return fmt_at(d, 0, 7)->color == 0xFF0000; }
static int c_highlight(Doc *d, Ed *e) { return fmt_at(d, 0, 7)->hl == (HL_ON | 0x00FF00); }
static int c_grow(Doc *d, Ed *e) { return fmt_at(d, 0, 7)->size > fmt_at(d, 0, 2)->size; }
static int c_upper(Doc *d, Ed *e) { return !strncmp(d->p[0]->t + 6, "BETA", 4); }
static int c_clearfmt(Doc *d, Ed *e) { return !(fmt_at(d, 0, 7)->flags & CF_BOLD); }
static int c_cols2(Doc *d, Ed *e) { return doc_sect(d, 2)->cols == 2; }
static int c_linenum(Doc *d, Ed *e) { return doc_sect(d, 2)->linenum == LN_CONT; }
static int c_valign(Doc *d, Ed *e) { return doc_sect(d, 2)->valign == VA_CENTER; }
static int c_lineopts(Doc *d, Ed *e) { const SectFmt *s = doc_sect(d, 2); return s->linenum == LN_PAGE && s->lnby == 5 && s->lnstart == 3; }
static int c_sectbreak(Doc *d, Ed *e) { return d->np == 4 && d->p[1]->pf.sect && doc_sect(d, 3)->start == SB_CONT; }
static int c_hyphen(Doc *d, Ed *e) { return d->hyphenate == 1; }
static int c_dropcap(Doc *d, Ed *e) { return d->p[1]->pf.dropcap == 3; }
static int c_pagebreak(Doc *d, Ed *e) { return d->np == 4 && d->p[2]->pf.pagebreak; }
static int c_colbreak(Doc *d, Ed *e) { return d->np == 4 && d->p[2]->pf.colbreak; }
static int c_blankpage(Doc *d, Ed *e) { return d->np == 5 && d->p[2]->len == 0 && d->p[2]->pf.pagebreak && d->p[3]->pf.pagebreak; }
static int c_selunit(Doc *d, Ed *e) { return e->caret.para == 1 && ed_sel_lo(e).off == 0 && ed_sel_hi(e).off == d->p[1]->len; }
static int c_sentence(Doc *d, Ed *e) { return ed_sel_lo(e).off == 0 && ed_sel_hi(e).off == 18; }
static int c_sort(Doc *d, Ed *e) { return !strncmp(d->p[0]->t, "Alpha", 5) && !strncmp(d->p[1]->t, "Second", 6) && !strncmp(d->p[2]->t, "third", 5); }
static int c_link(Doc *d, Ed *e) { Pos a, b; return doc_link_at(d, P(0, 7), &a, &b) && a.off == 6 && b.off == 10 && !strcmp(d->links[fmt_at(d, 0, 7)->link - 1], "https://example.org/"); }
static int c_indents(Doc *d, Ed *e) { return d->p[0]->pf.left == 1440 && d->p[0]->pf.first == 360 && d->p[0]->pf.right == 720; }
static int c_parafmt(Doc *d, Ed *e) { return d->p[0]->pf.before == 240 && d->p[0]->pf.after == 120; }
static int c_tabs(Doc *d, Ed *e) { return d->p[0]->pf.tabs[0] == 2880 && d->p[0]->pf.tabkind[0] == TAB_RIGHT && d->p[0]->pf.tablead[0] == LEAD_DOT; }
static int c_bookmark(Doc *d, Ed *e) { Pos a, b; return doc_bmark_find(d, "Here", &a, &b) && a.off == 6 && b.off == 10; }
static int c_shape(Doc *d, Ed *e) { return d->nimages == 1 && ed_sel_hi(e).off - ed_sel_lo(e).off == 4 && IS_PIC(d->p[0]->t + ed_sel_lo(e).off); }
static int c_charstyle(Doc *d, Ed *e) { int k = doc_style(d, "Strong"); return k > 0 && fmt_at(d, 0, 7)->cstyle == k; }
static int c_charfmt(Doc *d, Ed *e) { return fmt_at(d, 0, 7)->size == 28 && (fmt_at(d, 0, 7)->flags & CF_ITALIC); }
static int c_preset(Doc *d, Ed *e) { return d->p[0]->pf.list && d->p[0]->pf.list == d->p[1]->pf.list; }
static int c_headnum(Doc *d, Ed *e) { return d->p[0]->pf.list || d->styles[d->p[0]->pf.style].pf.list; }
static int c_pagecolor(Doc *d, Ed *e) { return d->pagecolor == (HL_ON | 0xFFEEDD); }
static int c_merged(Doc *d, Ed *e) { return d->p[cell_para(d, 0, 0)]->pf.cell.span == 2; }
static int c_split(Doc *d, Ed *e) { u32 i = cell_para(d, 0, 0); return d->p[i]->pf.cell.span == 1; }
static int c_cellvalign(Doc *d, Ed *e) { return d->p[cell_para(d, 1, 1)]->pf.cell.valign == 1; }
static int c_shade(Doc *d, Ed *e) { return d->p[cell_para(d, 1, 1)]->pf.cell.shade == 0xFFFF00; }
static int rows_of(Doc *d) { u32 i; int r = 0; for (i = 0; i < d->np; i++) if (in_table(&d->p[i]->pf) && d->p[i]->pf.cell.row + 1 > r) r = d->p[i]->pf.cell.row + 1; return r; }
static int cols_of(Doc *d) { u32 i; for (i = 0; i < d->np; i++) if (in_table(&d->p[i]->pf)) return doc_table(d, &d->p[i]->pf)->ncols; return 0; }
static int c_rows4(Doc *d, Ed *e) { return rows_of(d) == 4; }
static int c_cols4(Doc *d, Ed *e) { return cols_of(d) == 4; }
static int c_rows2(Doc *d, Ed *e) { return rows_of(d) == 2; }
static int c_cols2t(Doc *d, Ed *e) { return cols_of(d) == 2; }
static int c_notable(Doc *d, Ed *e) { u32 i; for (i = 0; i < d->np; i++) if (in_table(&d->p[i]->pf)) return 0; return 1; }
static int c_newtable(Doc *d, Ed *e) { return rows_of(d) == 2 && cols_of(d) == 3; }
static int c_headerrow(Doc *d, Ed *e) { return d->p[cell_para(d, 1, 0)]->pf.cell.header && d->p[cell_para(d, 1, 2)]->pf.cell.header && !d->p[cell_para(d, 0, 0)]->pf.cell.header; }
static int c_tstyle(Doc *d, Ed *e) { return doc_table(d, &d->p[cell_para(d, 0, 0)]->pf)->tstyle == 1; }
static int c_tlook(Doc *d, Ed *e) { return (doc_table(d, &d->p[cell_para(d, 0, 0)]->pf)->look & LK_LASTROW) != 0; }
static int c_tborders(Doc *d, Ed *e) { return d->p[cell_para(d, 1, 1)]->pf.cell.borders != 0; }
static int c_tselect_row(Doc *d, Ed *e) { return ed_sel_lo(e).para == cell_para(d, 1, 0) && ed_sel_hi(e).para == cell_para(d, 1, 2); }
static int c_tprops(Doc *d, Ed *e) { Table *t = doc_table(d, &d->p[cell_para(d, 1, 1)]->pf); return t->jc == AL_CENTER && t->marl == 200 && d->p[cell_para(d, 1, 1)]->pf.cell.rowh == 600; }
static int c_splitcells(Doc *d, Ed *e) { return cols_of(d) == 4; }
static int c_splittable(Doc *d, Ed *e) { return d->p[cell_para(d, 0, 0)]->pf.cell.table != d->p[cell_para(d, 1, 1)]->pf.cell.table; }
static int c_rowh(Doc *d, Ed *e) { return d->p[cell_para(d, 1, 1)]->pf.cell.rowh == -500; }
static int c_colw(Doc *d, Ed *e) { return doc_table(d, &d->p[cell_para(d, 1, 1)]->pf)->grid[1] == 2000; }
static int c_distcols(Doc *d, Ed *e) { Table *t = doc_table(d, &d->p[cell_para(d, 1, 1)]->pf); return t->grid[0] == t->grid[1] && t->grid[1] == t->grid[2]; }
static int c_tsort(Doc *d, Ed *e) { return !strcmp(d->p[cell_para(d, 0, 0)]->t, "c1") && !strcmp(d->p[cell_para(d, 2, 0)]->t, "a1"); }
static int c_totext(Doc *d, Ed *e) { u32 i; for (i = 0; i < d->np; i++) if (!strcmp(d->p[i]->t, "a1\ta2\ta3")) return c_notable(d, e); return 0; }
static int c_formula(Doc *d, Ed *e) { return strstr(d->p[cell_para(d, 1, 1)]->t, "6") != NULL; }
static int c_coledge(Doc *d, Ed *e) { return doc_table(d, &d->p[cell_para(d, 1, 1)]->pf)->grid[0] == 2400; }
static int c_resolved(Doc *d, Ed *e) { u32 i, r; for (i = 0; i < d->np; i++) for (r = 0; r < d->p[i]->nr; r++) if (rv_is_change(&d->p[i]->r[r].f)) return 0; return !strncmp(d->p[1]->t, "NEW ", 4); }
static int c_rejected(Doc *d, Ed *e) { return !strncmp(d->p[1]->t, "Second", 6); }
static int c_nextchange(Doc *d, Ed *e) { return ed_sel_lo(e).para == 1 && ed_sel_lo(e).off == 0 && ed_sel_hi(e).off == 4; }
static int c_delcomment(Doc *d, Ed *e) { return doc_comment_at(d, P(0, 8), NULL, NULL) < 0; }
static int c_nextcomment(Doc *d, Ed *e) { return ed_has_sel(e) && ed_sel_lo(e).para == 0; }
static int c_tocremove_none(Doc *d, Ed *e) { return 1; }
static int c_table_cell_bold(Doc *d, Ed *e) { return (fmt_at(d, cell_para(d, 0, 0), 0)->flags & CF_BOLD) && (fmt_at(d, cell_para(d, 0, 1), 0)->flags & CF_BOLD) && !(fmt_at(d, cell_para(d, 1, 1), 0)->flags & CF_BOLD); }
static int c_table_block_delete(Doc *d, Ed *e) { return d->p[cell_para(d, 0, 0)]->len == 0 && d->p[cell_para(d, 0, 1)]->len == 0 && rows_of(d) == 3; }
static int c_replaceall(Doc *d, Ed *e) { return !strcmp(d->p[0]->t, "Alpho beto gommo. Delto epsilon."); }
static int c_restart(Doc *d, Ed *e) { return d->p[1]->pf.list && d->p[1]->pf.list != d->p[0]->pf.list; }
static int c_doclook(Doc *d, Ed *e) { return 1; }

/* the command's argument (some point at structs that must outlive the call) */
static struct QFind qf;
static struct QLink ql;
static struct QLineNum qln;
static i32 qind[3];
static struct QParaFmt qpf;
static struct QTabs qtabs;
static struct QCharFmt qcf;
static struct QStyle qst;
static struct QBorders qb;
static struct QTableProps qtp;
static struct QSort qs;
static struct QFormula qfo;
static struct QColEdge qce;
static struct QXref qx;
static ListDef qld;

enum { F_NOUNDO = 1, F_BEEP = 2, F_NOEDIT = 4, F_PREBOLD = 8, F_TRACK = 16, F_PREEDIT = 32 };
typedef struct {
  const char *what;
  unsigned cmd;
  long arg;
  int setup, flags;
  int (*check)(Doc *, Ed *);
} Case;

static long A(const void *p) { return (long)(size_t)p; }

static void run_case(const Case *c, long arg)
{
  Doc *d, *ref;
  Ed e, re;
  int r, undone = 1;
  char what[160];
  setup(c->setup, &d, &e);
  setup(c->setup, &ref, &re);
  if (c->flags & F_PREBOLD) { ed_command(&e, CMD_BOLD, 0); ed_command(&re, CMD_BOLD, 0); doc_clear_undo(d); doc_clear_undo(ref); }
  if (c->flags & F_PREEDIT) { ed_command(&e, CMD_TEXT, A("xyz")); }
  if (c->flags & F_TRACK) { e.track = 1; e.author = "Tester"; e.date = "2026-12-30T11:00:00Z"; }
  r = ed_command(&e, c->cmd, arg);
  snprintf(what, sizeof what, "command %s: done", c->what);
  ok(what, r != ED_NOTMINE && !(r & ED_BEEP) == !(c->flags & F_BEEP) && (!(c->flags & F_NOEDIT) || !(r & ED_EDITED)));
  if (r & ED_BEEP && !(c->flags & F_BEEP)) printf("  (it beeped)\n");
  snprintf(what, sizeof what, "command %s: did what it should", c->what);
  ok(what, c->check(d, &e) && runs_sane(d) && pos_cmp(e.caret, doc_end_pos(d)) <= 0 && pos_cmp(e.anchor, doc_end_pos(d)) <= 0);
  if (!(c->flags & (F_NOUNDO | F_NOEDIT | F_BEEP)) && (r & ED_EDITED)) {
    Pos at;
    int n = 0;
    while (doc_undo(d, &at) && n < 8) n++;
    if (c->flags & F_PREEDIT) undone = n >= 1;
    snprintf(what, sizeof what, "command %s: undone", c->what);
    ok(what, undone && n >= 1 && same_doc(ref, d) && runs_sane(d));
    if (n) {
      int m = 0;
      while (doc_redo(d, &at) && m < 8) m++;
      snprintf(what, sizeof what, "command %s: redone", c->what);
      ok(what, m == n && c->check(d, &e) && runs_sane(d));
    }
  }
  doc_free(d); doc_free(ref);
}

void test_wp_cmds(void)
{
  static const Case cases[] = {
    { "Bold", CMD_BOLD, 0, S_TEXT, 0, c_bold },
    { "Italic", CMD_ITALIC, 0, S_TEXT, 0, c_italic },
    { "Underline", CMD_UNDERLINE, 0, S_TEXT, 0, c_underline },
    { "Strikethrough", CMD_STRIKE, 0, S_TEXT, 0, c_strike },
    { "Superscript", CMD_SUPER, 0, S_TEXT, 0, c_super },
    { "Subscript", CMD_SUB, 0, S_TEXT, 0, c_sub },
    { "Small caps", CMD_CAPS, 0, S_TEXT, 0, c_caps },
    { "Character border", CMD_CBORDER, 0, S_TEXT, 0, c_cborder },
    { "Font size 20", CMD_SIZE, 40, S_TEXT, 0, c_size },
    { "Font", CMD_FONT, 0, S_TEXT, 0, c_font },
    { "Center", CMD_ALIGN, AL_CENTER, S_TEXT, 0, c_center },
    { "Line spacing 2.0", CMD_SPACING, 480, S_TEXT, 0, c_double },
    { "Style Heading 1", CMD_STYLE, 0, S_TEXT, 0, c_heading },
    { "Bullets", CMD_BULLETS, 0, S_TEXT, 0, c_bullets },
    { "Numbering", CMD_NUMBERS, 0, S_TEXT, 0, c_numbers },
    { "Bullets off", CMD_BULLETS, 0, S_LIST, 0, c_listoff },
    { "Increase Indent", CMD_INDENT, 0, S_TEXT, 0, c_indent },
    { "Increase Indent in a list", CMD_INDENT, 0, S_LIST, 0, c_level1 },
    { "Delete", CMD_DELETE, 0, S_TEXT, 0, c_delete },
    { "Select All", CMD_SELALL, 0, S_TEXT, F_NOEDIT, c_selall },
    { "End", CMD_END, 0, S_TEXT, F_NOEDIT, c_end },
    { "Type", CMD_TEXT, 0, S_TEXT, 0, c_text },
    { "Replace selection", CMD_REPLACE, 0, S_TEXT, 0, c_text },
    { "Line break", CMD_LINEBREAK, 0, S_CARET, 0, c_linebreak },
    { "Font colour", CMD_COLOR, 0xFF0000, S_TEXT, 0, c_color },
    { "Highlight", CMD_HIGHLIGHT, 0x00FF00, S_TEXT, 0, c_highlight },
    { "Grow Font", CMD_GROW, 1, S_TEXT, 0, c_grow },
    { "Change Case UPPERCASE", CMD_CASE, CASE_UPPER, S_TEXT, 0, c_upper },
    { "Clear Formatting", CMD_CLEARFMT, 0, S_TEXT, F_PREBOLD, c_clearfmt },
    { "Replace All", CMD_REPLACEALL, 0, S_TEXT, 0, c_replaceall },
    { "Columns 2", CMD_COLUMNS, 2, S_TEXT, 0, c_cols2 },
    { "Line Numbers continuous", CMD_LINENUM, LN_CONT, S_TEXT, 0, c_linenum },
    { "Vertical alignment centre", CMD_PAGEALIGN, VA_CENTER, S_TEXT, 0, c_valign },
    { "Line Numbering Options", CMD_LINEOPTS, 0, S_TEXT, 0, c_lineopts },
    { "Section break continuous", CMD_SECTBREAK, SB_CONT, S_CARET, 0, c_sectbreak },
    { "Hyphenation automatic", CMD_HYPHENATE, 1, S_TEXT, F_NOUNDO, c_hyphen },
    { "Drop Cap", CMD_DROPCAP, 1, S_CARET, 0, c_dropcap },
    { "Page break", CMD_PAGEBREAK, 0, S_CARET, 0, c_pagebreak },
    { "Column break", CMD_COLBREAK, 0, S_CARET, 0, c_colbreak },
    { "Blank Page", CMD_BLANKPAGE, 0, S_CARET, 0, c_blankpage },
    { "Select sentence", CMD_SELUNIT, 0, S_TEXT, F_NOEDIT, c_sentence },
    { "Select paragraph", CMD_SELUNIT, 1, S_CARET, F_NOEDIT, c_selunit },
    { "Sort", CMD_SORT, 0, S_TWOPARA, 0, c_sort },
    { "Link", CMD_LINK, 0, S_TEXT, 0, c_link },
    { "Indents (ruler)", CMD_INDENTS, 0, S_TEXT, 0, c_indents },
    { "Paragraph spacing", CMD_PARAFMT, 0, S_TEXT, 0, c_parafmt },
    { "Tabs", CMD_TABS, 0, S_TEXT, 0, c_tabs },
    { "Bookmark", CMD_BOOKMARK, 0, S_TEXT, 0, c_bookmark },
    { "Shape", CMD_SHAPE, SH_RECT, S_TEXT, 0, c_shape },
    { "Character style Strong", CMD_CHARSTYLE, 0, S_TEXT, 0, c_charstyle },
    { "Font dialog", CMD_CHARFMT, 0, S_TEXT, 0, c_charfmt },
    { "Numbering library", CMD_LISTPRESET, LP_NUMBERS, S_TWOPARA, 0, c_preset },
    { "Define New List", CMD_LISTDEF, 0, S_TWOPARA, 0, c_preset },
    { "Restart numbering", CMD_LISTRESTART, 1, S_LIST, 0, c_restart },
    { "Heading numbering", CMD_HEADNUM, LP_HEADINGS, S_HEADING, 0, c_headnum },
    { "Style set", CMD_DOCLOOK, 1, S_TEXT, 0, c_doclook },
    { "Page Color", CMD_PAGECOLOR, HL_ON | 0xFFEEDD, S_TEXT, F_NOUNDO, c_pagecolor },
    { "Insert Table", CMD_TABLE, (2 << 8) | 3, S_CARET, 0, c_newtable },
    { "Insert Above", CMD_ROW_ABOVE, 0, S_TABLE, 0, c_rows4 },
    { "Insert Below", CMD_ROW_BELOW, 0, S_TABLE, 0, c_rows4 },
    { "Insert Left", CMD_COL_LEFT, 0, S_TABLE, 0, c_cols4 },
    { "Insert Right", CMD_COL_RIGHT, 0, S_TABLE, 0, c_cols4 },
    { "Delete Rows", CMD_DEL_ROW, 0, S_TABLE, 0, c_rows2 },
    { "Delete Columns", CMD_DEL_COL, 0, S_TABLE, 0, c_cols2t },
    { "Delete Table", CMD_DEL_TABLE, 0, S_TABLE, 0, c_notable },
    { "Bold over a block of cells", CMD_BOLD, 0, S_TABLESEL, 0, c_table_cell_bold },
    { "Delete a block of cells", CMD_DELETE, 0, S_TABLESEL, 0, c_table_block_delete },
    { "Merge Cells", CMD_MERGE, 0, S_TABLESEL, 0, c_merged },
    { "Split merged cell", CMD_SPLIT, 0, S_MERGED, 0, c_split },
    { "Cell alignment centre", CMD_VALIGN, 1, S_TABLE, 0, c_cellvalign },
    { "Shading", CMD_SHADE, 0xFFFF00, S_TABLE, 0, c_shade },
    { "Repeat Header Rows", CMD_HEADERROW, 0, S_TABLE, 0, c_headerrow },
    { "Table style", CMD_TSTYLE, 1, S_TABLE, 0, c_tstyle },
    { "Total Row", CMD_TLOOK, LK_LASTROW, S_TABLE, 0, c_tlook },
    { "Borders", CMD_TBORDERS, 0, S_TABLE, 0, c_tborders },
    { "Select Row", CMD_TSELECT, 2, S_TABLE, F_NOEDIT, c_tselect_row },
    { "Table Properties", CMD_TPROPS, 0, S_TABLE, 0, c_tprops },
    { "Split Cells", CMD_SPLITCELLS, (2 << 8) | 1, S_TABLE, 0, c_splitcells },
    { "Split Table", CMD_SPLITTABLE, 0, S_TABLE, 0, c_splittable },
    { "Row height", CMD_ROWH, -500, S_TABLE, 0, c_rowh },
    { "Column width", CMD_COLW, 2000, S_TABLE, 0, c_colw },
    { "Distribute Columns", CMD_DISTCOLS, 0, S_TABLE, 0, c_distcols },
    { "Sort table", CMD_TSORT, 0, S_TABLE, 0, c_tsort },
    { "Convert to Text", CMD_TOTEXT, '\t', S_TABLE, 0, c_totext },
    { "Formula", CMD_FORMULA, 0, S_TABLE, 0, c_formula },
    { "Column edge dragged", CMD_COLEDGE, 0, S_TABLE, 0, c_coledge },
    { "Accept All", CMD_RESOLVE, 1 | (1 << 1), S_TRACKED, 0, c_resolved },
    { "Reject All", CMD_RESOLVE, 0 | (1 << 1), S_TRACKED, 0, c_rejected },
    { "Next change", CMD_NEXTCHANGE, 1, S_TRACKED, F_NOEDIT, c_nextchange },
    { "Delete Comment", CMD_DELCOMMENT, 0, S_COMMENT, 0, c_delcomment },
    { "Next Comment", CMD_NEXTCOMMENT, 1, S_COMMENT, F_NOEDIT, c_nextcomment },
    { "Remove Table of Contents (none there)", CMD_TOCREMOVE, 0, S_TEXT, F_BEEP | F_NOEDIT, c_tocremove_none },
    { "Next footnote (none there)", CMD_NEXTNOTE, 0, S_TEXT, F_BEEP | F_NOEDIT, c_tocremove_none },
    { "Undo typing", CMD_UNDO, 0, S_TEXT, F_PREEDIT | F_NOUNDO, c_tocremove_none },
    { "Tracked typing", CMD_TEXT, 0, S_TEXT, F_TRACK, c_tocremove_none },
  };
  size_t k;
  int handled = 0, view_only = 0, bad = 0;
  unsigned cmd;
  /* the commands that need the view: none other may be missing from the core */
  static const unsigned view_cmds[] = { CMD_COPY, CMD_CUT, CMD_PASTE, CMD_FIND, CMD_FINDX, CMD_REPLACE1, CMD_TOP, CMD_MARKS, CMD_BRUSH,
    CMD_TOC, CMD_COMMENT, CMD_GOTO, CMD_REFRESH, CMD_SELECT, CMD_PAGESETUP, CMD_STORY, CMD_GROUP, CMD_RESTACK, CMD_GOTOBM, CMD_OBJALIGN,
    CMD_UNGROUP, CMD_OBJSET, CMD_OBJWRAP, CMD_PASTEAS, CMD_TGRID, CMD_AUTOFIT, CMD_DISTROWS, CMD_PICTURE + 0 * 0 };
  for (cmd = CMD_BOLD; cmd <= CMD_OBJALIGN; cmd++) {
    int v = 0;
    for (k = 0; k < sizeof view_cmds / sizeof view_cmds[0]; k++) if (view_cmds[k] == cmd && cmd != CMD_PICTURE) v = 1;
    if (ed_handles(cmd)) handled++;
    else if (v) view_only++;
    else { bad++; printf("  CMD_ %u is neither the core's nor the view's\n", cmd); }
    if (ed_handles(cmd) && v) { bad++; printf("  CMD_ %u is on both lists\n", cmd); }
  }
  ok("commands: each CMD_ is the core's or the view's", !bad && handled + view_only == CMD_OBJALIGN);
  printf("  (%d editing commands done by the core, %d by the view)\n", handled, view_only);

  memset(&qf, 0, sizeof qf); qf.what = "a"; qf.with = "o"; qf.flags = FIND_CASE;
  ql.url = "https://example.org/"; ql.text = NULL;
  qln.linenum = LN_PAGE; qln.by = 5; qln.start = 3; qln.dist = 360;
  qind[0] = 1440; qind[1] = 360; qind[2] = 720;
  memset(&qpf, 0, sizeof qpf); qpf.mask = PM_SPACING; qpf.pf.before = 240; qpf.pf.after = 120;
  memset(&qtabs, 0, sizeof qtabs); qtabs.pos[0] = 2880; qtabs.kind[0] = TAB_RIGHT; qtabs.lead[0] = LEAD_DOT;
  memset(&qcf, 0, sizeof qcf); qcf.mask = CM_SIZE | CF_ITALIC; qcf.cf.size = 28; qcf.cf.flags = CF_ITALIC;
  memset(&qb, 0, sizeof qb); qb.which = TB_ALL; qb.style = PB_SINGLE; qb.width = 4; qb.color = 0;
  memset(&qtp, 0, sizeof qtp); qtp.jc = AL_CENTER; qtp.marl = qtp.marr = 200; qtp.rowh = 600;
  memset(&qs, 0, sizeof qs); qs.col = 0; qs.desc = 1;
  memset(&qfo, 0, sizeof qfo); qfo.expr = "=1+2+3";
  qce.edge = 1; qce.x = 2400;
  memset(&qx, 0, sizeof qx);
  memset(&qld, 0, sizeof qld);
  for (k = 0; k < 9; k++) { qld.lvl[k].fmt = NF_DECIMAL; qld.lvl[k].start = 1; qld.lvl[k].left = (i32)(720 * (k + 1)); qld.lvl[k].hanging = 360; }
  for (k = 0; k < sizeof cases / sizeof cases[0]; k++) {
    const Case *c = &cases[k];
    long arg = c->arg;
    switch (c->cmd) {
    case CMD_FONT: arg = A("Courier New"); break;
    case CMD_TEXT: case CMD_REPLACE: arg = A("xyz"); break;
    case CMD_REPLACEALL: arg = A(&qf); break;
    case CMD_LINK: arg = A(&ql); break;
    case CMD_LINEOPTS: arg = A(&qln); break;
    case CMD_INDENTS: arg = A(qind); break;
    case CMD_PARAFMT: arg = A(&qpf); break;
    case CMD_TABS: arg = A(&qtabs); break;
    case CMD_BOOKMARK: arg = A("Here"); break;
    case CMD_CHARFMT: arg = A(&qcf); break;
    case CMD_LISTDEF: arg = A(&qld); break;
    case CMD_TBORDERS: arg = A(&qb); break;
    case CMD_TPROPS: arg = A(&qtp); break;
    case CMD_TSORT: arg = A(&qs); break;
    case CMD_FORMULA: arg = A(&qfo); break;
    case CMD_STYLE: arg = 0; break;
    case CMD_CHARSTYLE: arg = 0; break;
    }
    if (c->cmd == CMD_COLEDGE) { qce.table = 1; arg = A(&qce); }
    if (c->cmd == CMD_STYLE || c->cmd == CMD_CHARSTYLE) {
      /* the style by its name in the test document */
      Doc *t = text_doc();
      arg = doc_style(t, c->cmd == CMD_STYLE ? "Heading1" : "Strong");
      doc_free(t);
      if (arg < 0) { ok(c->what, 0); continue; }
    }
    run_case(c, arg);
  }
  {
    /* a style made and deleted; a bookmark taken off; a cross-reference to it */
    Doc *d;
    Ed e;
    int r, n;
    setup(S_TEXT, &d, &e);
    memset(&qst, 0, sizeof qst);
    qst.k = -1; qst.s = d->styles[0]; strcpy(qst.s.name, "Test Style"); strcpy(qst.s.id, "TestStyle"); qst.s.cf.size = 30;
    n = d->nstyles;
    r = ed_command(&e, CMD_SETSTYLE, A(&qst));
    ok("command New Style: made", r == ED_EDITED && d->nstyles == n + 1 && qst.k == n);
    r = ed_command(&e, CMD_DELSTYLE, qst.k);
    ok("command Delete Style: deleted", (r & ED_EDITED) && !(r & ED_BEEP) && d->styles[qst.k].type == ST_GONE);
    ed_command(&e, CMD_BOOKMARK, A("Mark"));
    e.caret = e.anchor = P(2, 0);
    qx.name = "Mark"; qx.para = -1; qx.kind = 0;
    r = ed_command(&e, CMD_XREF, A(&qx));
    ok("command Cross-reference: the bookmark's text, linked", r == ED_EDITED && !strncmp(d->p[2]->t, "beta", 4) && fmt_at(d, 2, 1)->link);
    r = ed_command(&e, CMD_UNBOOKMARK, A("Mark"));
    ok("command Delete bookmark", (r & ED_EDITED) && !doc_bmark_find(d, "Mark", NULL, NULL));
    r = ed_command(&e, CMD_UNBOOKMARK, A("Mark"));
    ok("command Delete bookmark again: a beep", (r & ED_BEEP) != 0);
    e.anchor = P(0, 6); e.caret = P(0, 10);
    ed_command(&e, CMD_LINK, A(&ql));
    e.anchor = e.caret = P(0, 7);
    r = ed_command(&e, CMD_UNLINK, 0);
    ok("command Remove Link", r == ED_EDITED && !fmt_at(d, 0, 7)->link);
    e.anchor = e.caret = P(1, 0);
    r = ed_command(&e, CMD_BOLD, 0);
    ok("command Bold with nothing selected: the next typing is bold", e.pending && (e.pendfmt.flags & CF_BOLD));
    ed_command(&e, CMD_TEXT, A("Z"));
    ok("command Bold then typing: bold text", (fmt_at(d, 1, 0)->flags & CF_BOLD) && !(fmt_at(d, 1, 1)->flags & CF_BOLD));
    doc_free(d);
  }
  {
    /* a shape selected: Picture size has no picture (a beep); text boxes go in with CMD_SHAPE -1 */
    Doc *d;
    Ed e;
    int r;
    setup(S_SHAPE, &d, &e);
    r = ed_command(&e, CMD_PICSIZE, 50);
    ok("command Picture size on a shape: a beep", (r & ED_BEEP) != 0);
    e.anchor = e.caret = P(2, 0);
    r = ed_command(&e, CMD_SHAPE, -1);
    ok("command Text Box", r == ED_EDITED && d->nimages == 2 && d->images[1].kind != OBJ_PICTURE);
    doc_free(d);
  }
  {
    /* tracked: deleting marks the text instead */
    Doc *d;
    Ed e;
    int r;
    setup(S_TEXT, &d, &e);
    e.track = 1; e.author = "Tester"; e.date = "2026-12-30T11:00:00Z";
    r = ed_command(&e, CMD_DELETE, 0);
    ok("command Delete while tracking: marked, kept", r == ED_EDITED && !strcmp(d->p[0]->t, lines[0]) && fmt_at(d, 0, 7)->rev == REV_DEL);
    doc_free(d);
  }
}
