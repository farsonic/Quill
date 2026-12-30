/*
 * edit.c - the editing commands (edit.h): what the page view does to a document for its menus,
 * ribbon, keys and dialogs, without the view. The view (amiga/view.c) keeps the caret, the selection
 * and the pending format in its own data and hands them here in an Ed for each command; the native
 * tests (tests/test_cmds.c) make an Ed of their own. Moved here from view.c unchanged in behaviour.
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "edit.h"
#include "table.h"
#include "toc.h"
#include "review.h"
#include "protect.h"
#include "util.h"

Pos ed_sel_lo(const Ed *e) { return pos_cmp(e->anchor, e->caret) <= 0 ? e->anchor : e->caret; }
Pos ed_sel_hi(const Ed *e) { return pos_cmp(e->anchor, e->caret) <= 0 ? e->caret : e->anchor; }
int ed_has_sel(const Ed *e) { return pos_cmp(e->anchor, e->caret) != 0; }
#define sel_lo(e) ed_sel_lo(e)
#define sel_hi(e) ed_sel_hi(e)
#define has_sel(e) ed_has_sel(e)
/* the page setup of paragraph pi's section */
static const PageSetup *para_page(Doc *doc, u32 pi) { return sect_page(doc, doc_sect(doc, pi), doc_last_sect(doc, pi)); }

/* start a pending format (what the next typing gets: Bold pressed with nothing selected) from the
   format at the caret */
static void set_pending(Ed *e)
{
  if (!e->pending) { e->pendfmt = *para_fmt_before(e->doc->p[e->caret.para], e->caret.off); e->pending = 1; }
}
/* the range a character format applies to: the selection, or the word the caret is in */
int ed_format_range(Ed *e, Pos *a, Pos *b)
{
  Para *p = e->doc->p[e->caret.para];
  if (has_sel(e)) { *a = sel_lo(e); *b = sel_hi(e); return 1; }
  if (e->caret.off > 0 && e->caret.off < p->len && p->t[e->caret.off] != ' ' && p->t[e->caret.off - 1] != ' ') {
    *a = pos_word_left(e->doc, e->caret);
    *b = e->caret;
    while (b->off < p->len && p->t[b->off] != ' ' && p->t[b->off] != '\t') b->off = (u32)utf8_next(p->t, p->len, b->off);
    return 1;
  }
  return 0;
}
#define format_range(...) ed_format_range(__VA_ARGS__)
/* a selection over several cells is a block of them (Word's cell selection): formatting, deleting and
   copying take each cell in the block */
#define MAXBLK 512
static u32 blk_first[MAXBLK], blk_end[MAXBLK];
static int sel_cells(Ed *e) { return has_sel(e) ? tbl_block_cells(e->doc, e->anchor, e->caret, blk_first, blk_end, MAXBLK) : 0; }
int ed_sel_cells(Ed *e, u32 **first, u32 **end) { int n = sel_cells(e); *first = blk_first; *end = blk_end; return n; }
/* the selected paragraphs as ranges (first and last of each): the selection's, or each cell's of a block */
static int sel_ranges(Ed *e, u32 *first, u32 *last, int max)
{
  int n = sel_cells(e), k;
  if (n) { for (k = 0; k < n && k < max; k++) { first[k] = blk_first[k]; last[k] = blk_end[k] - 1; } return n < max ? n : max; }
  first[0] = sel_lo(e).para; last[0] = sel_hi(e).para;
  return 1;
}
/* paragraph formatting on the selected paragraphs (one undo step) */
void ed_para_format(Ed *e, unsigned mask, const ParaFmt *pf)
{
  static u32 f[MAXBLK], l[MAXBLK];
  int n = sel_ranges(e, f, l, MAXBLK), k;
  doc_begin(e->doc, e->caret);
  for (k = 0; k < n; k++) doc_para_format(e->doc, f[k], l[k], mask, pf);
  doc_end(e->doc, e->caret);
}
#define sel_para_format ed_para_format
/* a paragraph style on the selected paragraphs (one undo step) */
void ed_apply_style(Ed *e, int style)
{
  static u32 f[MAXBLK], l[MAXBLK];
  int n = sel_ranges(e, f, l, MAXBLK), k;
  doc_begin(e->doc, e->caret);
  for (k = 0; k < n; k++) doc_apply_style(e->doc, f[k], l[k], style);
  doc_end(e->doc, e->caret);
}
#define sel_apply_style ed_apply_style
/* character formatting: the CM_ fields in mask set from v, or the CF_ flags in toggle flipped, on the
   selection, each cell of a block, or the caret's word. With none of those it becomes the pending
   format for the next typing */
void ed_char_format(Ed *e, unsigned mask, const CharFmt *v, unsigned toggle)
{
  Pos a, b;
  int n = sel_cells(e);
  if (n) {
    /* a block of cells: each cell's text (a toggle as the first cell turns out) */
    int k;
    CharFmt w;
    doc_begin(e->doc, e->caret);
    for (k = 0; k < n; k++) {
      a.para = blk_first[k]; a.off = 0; b.para = blk_end[k] - 1; b.off = e->doc->p[b.para]->len;
      if (toggle && k == 0) {
        doc_toggle(e->doc, a, b, toggle);
        memset(&w, 0, sizeof w); w.flags = (u8)(para_fmt_at(e->doc->p[a.para], 0)->flags & toggle);
      } else if (toggle) doc_format(e->doc, a, b, toggle, &w);
      else doc_format(e->doc, a, b, mask, v);
    }
    doc_end(e->doc, e->caret);
    return;
  }
  if (format_range(e, &a, &b)) {
    if (toggle) doc_toggle(e->doc, a, b, toggle);
    else doc_format(e->doc, a, b, mask, v);
  } else {
    set_pending(e);
    if (toggle) e->pendfmt.flags ^= (u8)toggle;
    else {
      cf_apply(&e->pendfmt, mask & ~(CM_LINK | CM_BMARK | CM_REV), v);      /* (every field, WP9's too) */
    }
  }
}
#define char_format(...) ed_char_format(__VA_ARGS__)
/* bullets (numbered 0) or numbering on the selected paragraphs, or off if the first is already that
   kind of list */
void ed_list_toggle(Ed *e, int numbered)
{
  Doc *doc = e->doc;
  Pos a = sel_lo(e), b = sel_hi(e);
  Para *p = doc->p[a.para];
  ParaFmt pf = p->pf;
  int on = p->pf.list && ((doc->lists[p->pf.list - 1].lvl[0].fmt == NF_BULLET) != numbered);
  if (on) {                                /* off: back to the style's indents */
    const Style *st = &doc->styles[p->pf.style < doc->nstyles ? p->pf.style : 0];
    pf.list = 0; pf.level = 0; pf.left = st->pf.left; pf.first = st->pf.first;
  } else {
    /* continue a list of the same kind just above, else a new one */
    int l = 0;
    if (a.para > 0) {
      Para *q = doc->p[a.para - 1];
      if (q->pf.list && (doc->lists[q->pf.list - 1].lvl[0].fmt != NF_BULLET) == numbered) l = q->pf.list;
    }
    if (!l) l = doc_new_list(doc, numbered);
    if (!l) return;
    pf.list = (u16)l; pf.level = 0;
    pf.left = doc->lists[l - 1].lvl[0].left; pf.first = -doc->lists[l - 1].lvl[0].hanging;
  }
  doc_para_format(doc, a.para, b.para, PM_LIST | PM_INDENT, &pf);
}
#define list_toggle(...) ed_list_toggle(__VA_ARGS__)
/* the selected paragraphs in (dir 1) or out (-1): a list item a level deeper or up, others by half
   an inch (720 twips). One undo step */
void ed_indent(Ed *e, int dir)
{
  Doc *doc = e->doc;
  u32 i, a = sel_lo(e).para, b = sel_hi(e).para;
  doc_begin(doc, e->caret);
  for (i = a; i <= b; i++) {
    ParaFmt pf = doc->p[i]->pf;
    if (pf.list) {
      int lv = pf.level + dir;
      if (lv < 0 || lv > 8) continue;
      pf.level = (u8)lv;
      pf.left = doc->lists[pf.list - 1].lvl[lv].left; pf.first = -doc->lists[pf.list - 1].lvl[lv].hanging;
      doc_para_format(doc, i, i, PM_LIST | PM_INDENT, &pf);
    } else {
      pf.left += dir * 720;
      if (pf.left < 0) pf.left = 0;
      doc_para_format(doc, i, i, PM_INDENT, &pf);
    }
  }
  doc_end(doc, e->caret);
}
#define indent(...) ed_indent(__VA_ARGS__)
/* a range that can be deleted by joining paragraphs: not across table cells */
static int flat_range(Doc *doc, Pos a, Pos b)
{
  u32 i;
  if (a.para == b.para || same_cell(&doc->p[a.para]->pf, &doc->p[b.para]->pf)) {
    if (!in_table(&doc->p[a.para]->pf)) for (i = a.para; i <= b.para; i++) if (in_table(&doc->p[i]->pf)) return 0;
    return 1;
  }
  return 0;
}
/* tracking changes: deletions are marked, insertions carry the author's mark */
int ed_tracking(const Ed *e) { return e->track || prot_forces_tracking(e->doc); }   /* (WP7: tracked changes only) */
#define tracking(...) ed_tracking(__VA_ARGS__)
/* the revision (author and date) new changes are marked with, added if new */
int ed_rev_id(Ed *e) { return doc_add_rev(e->doc, e->author ? e->author : prot_user, e->date ? e->date : ""); }
#define rev_id(...) ed_rev_id(__VA_ARGS__)
/* a deletion within a paragraph or across plain ones, only marked while tracking */
void ed_vdelete(Ed *e, Pos a, Pos b)
{
  if (tracking(e)) doc_track_delete(e->doc, a, b, rev_id(e));
  else doc_delete(e->doc, a, b);
}
/* delete a to b without breaking tables (across cells each paragraph's part is emptied instead of
   paragraphs being joined; one undo step); marked instead while tracking */
void ed_delete(Ed *e, Pos a, Pos b)
{
  Doc *doc = e->doc;
  u32 i;
  if (tracking(e)) { doc_track_delete(doc, a, b, rev_id(e)); return; }
  if (flat_range(doc, a, b)) { doc_delete(doc, a, b); return; }
  /* across cells (or into a table): each paragraph's part is emptied and the cells stay */
  doc_begin(doc, a);
  for (i = b.para + 1; i-- > a.para; ) {
    Para *p = doc->p[i];
    Pos s, t;
    s.para = t.para = i;
    s.off = i == a.para ? a.off : 0; t.off = i == b.para ? b.off : p->len;
    if (t.off > s.off) doc_delete(doc, s, t);
  }
  doc_end(doc, a);
}
/* delete the selection (a block of cells: what is in them); the caret goes where it began */
void ed_delete_sel(Ed *e)
{
  Pos a = sel_lo(e), b = sel_hi(e);
  int n = sel_cells(e), k;
  if (!has_sel(e)) return;
  if (n) {                                 /* a block of cells: what's in each goes, the cells stay */
    doc_begin(e->doc, e->caret);
    for (k = n - 1; k >= 0; k--) {
      Pos s, t;
      s.para = blk_first[k]; s.off = 0; t.para = blk_end[k] - 1; t.off = e->doc->p[t.para]->len;
      if (pos_cmp(s, t)) ed_delete(e, s, t);
    }
    doc_end(e->doc, e->caret);
    e->caret.para = blk_first[0]; e->caret.off = 0;
    e->caret = e->anchor = pos_clamp(e->doc, e->caret);
    return;
  }
  ed_delete(e, a, b);
  e->caret = e->anchor = a;
}
#define delete_sel(...) ed_delete_sel(__VA_ARGS__)
/* select the contents of the cell paragraph pi is in (Tab into a cell, as Word) */
void ed_select_cell(Ed *e, u32 pi)
{
  u32 t = cell_end(e->doc, pi) - 1;
  e->anchor.para = cell_first(e->doc, pi); e->anchor.off = 0;
  e->caret.para = t; e->caret.off = e->doc->p[t]->len;
}
#define select_cell(...) ed_select_cell(__VA_ARGS__)
/* select the caret's word and the spaces after it (a double-click) */
void ed_select_word(Ed *e)
{
  Para *p = e->doc->p[e->caret.para];
  Pos a = e->caret, b = e->caret;
  while (a.off > 0 && p->t[a.off - 1] != ' ' && p->t[a.off - 1] != '\t') a.off = (u32)utf8_prev(p->t, a.off);
  while (b.off < p->len && p->t[b.off] != ' ' && p->t[b.off] != '\t') b.off = (u32)utf8_next(p->t, p->len, b.off);
  while (b.off < p->len && p->t[b.off] == ' ') b.off++;                /* and the space after it, as Word */
  e->anchor = a; e->caret = b;
}
#define select_word(...) ed_select_word(__VA_ARGS__)
/* text typed just after a link isn't part of it (as in Word): the format before the caret without
   the link, and without the Hyperlink style's look (the paragraph style's colour and underline back) */
static const CharFmt *past_link(Ed *e, const CharFmt *near, CharFmt *plain)
{
  Pos la, lb;
  const CharFmt *pc;
  int hs;
  if (!near->link || !doc_link_at(e->doc, e->caret, &la, &lb) || lb.off != e->caret.off) return near;
  *plain = *near;
  plain->link = 0;
  hs = doc_style(e->doc, "Hyperlink");
  if (hs > 0 && plain->cstyle == hs) {
    pc = &e->doc->styles[e->doc->p[e->caret.para]->pf.style < e->doc->nstyles ? e->doc->p[e->caret.para]->pf.style : 0].cf;
    plain->cstyle = 0; plain->color = pc->color; plain->ul = pc->ul;
    plain->flags = (u8)((plain->flags & ~CF_UNDERLINE) | (pc->flags & CF_UNDERLINE));
  }
  return plain;
}
/* type n bytes of UTF-8 at the caret, replacing the selection (in one undo step with it), in the
   pending format if any; the caret ends after it */
void ed_insert_text(Ed *e, const char *s, u32 n)
{
  int grouped = has_sel(e);
  const CharFmt *near;
  CharFmt plain;
  if (grouped) { doc_begin(e->doc, e->caret); delete_sel(e); }
  near = para_fmt_before(e->doc->p[e->caret.para], e->caret.off);
  if (!e->pending && near->link && (near = past_link(e, near, &plain)) == &plain) { e->pendfmt = plain; e->pending = 1; }
  if (tracking(e) || near->rev || (e->pending && e->pendfmt.rev)) {
    /* the new text is the author's insertion when tracking, and never part of a neighbouring change otherwise */
    CharFmt f = e->pending ? e->pendfmt : *near;
    if (tracking(e)) { f.rev = REV_INS; f.rid = (u16)rev_id(e); f.frev = 0; } else { f.rev = REV_NONE; f.rid = 0; }
    f.move = 0;                                   /* (WP5: new text is no formatting change, nor a move) */
    doc_insert(e->doc, &e->caret, s, n, &f);
  } else doc_insert(e->doc, &e->caret, s, n, e->pending ? &e->pendfmt : NULL);
  if (grouped) doc_end(e->doc, e->caret);
  e->anchor = e->caret;
  e->pending = 0;
}
#define insert_text(...) ed_insert_text(__VA_ARGS__)
/* the width text has where paragraph pi is: its cell's, or the page's, less the indents */
i32 ed_column_width(Doc *doc, u32 pi)
{
  Para *p = doc->p[pi];
  Table *t = doc_table(doc, &p->pf);
  i32 w = para_page(doc, pi)->width - para_page(doc, pi)->left - para_page(doc, pi)->right;
  if (t) {
    int c;
    w = -t->marl - t->marr;
    for (c = p->pf.cell.col; c < p->pf.cell.col + p->pf.cell.span && c < t->ncols; c++) w += t->grid[c];
  }
  w -= p->pf.left + p->pf.right;
  return w < 720 ? 720 : w;
}
#define column_width(...) ed_column_width(__VA_ARGS__)
/* the picture selected, or just before or after the caret: its position, or -1 */
int ed_pic_near(Ed *e, Pos *at)
{
  Para *p = e->doc->p[e->caret.para];
  Pos lo = sel_lo(e), hi = sel_hi(e);
  if (has_sel(e) && lo.para == hi.para && hi.off - lo.off == 4 && IS_PIC(e->doc->p[lo.para]->t + lo.off)) { *at = lo; return 1; }
  if (has_sel(e)) return 0;
  *at = e->caret;
  if (e->caret.off >= 4 && IS_PIC(p->t + e->caret.off - 4)) { at->off -= 4; return 1; }
  if (e->caret.off + 4 <= p->len && IS_PIC(p->t + e->caret.off)) return 1;
  return 0;
}
#define pic_near(...) ed_pic_near(__VA_ARGS__)
/* table helpers for the commands: the first paragraph of the cell at row r covering grid column c of
   table t (whose paragraphs are a..b), or b if none; the last paragraph of a row */
u32 ed_cell_para_at(Doc *doc, u16 t, u32 a, u32 b, int r, int c)
{
  u32 i;
  for (i = a; i < b; i++) {
    const Cell *x = cell_in(&doc->p[i]->pf, t);
    if (x && x->row == r && c >= x->col && c < x->col + x->span && (i == a || !cell_in(&doc->p[i - 1]->pf, t) || cell_in(&doc->p[i - 1]->pf, t)->col != x->col ||
                                                                     cell_in(&doc->p[i - 1]->pf, t)->row != x->row)) return i;
  }
  return b;
}
#define cell_para_at(...) ed_cell_para_at(__VA_ARGS__)
u32 ed_row_last(Doc *doc, u16 t, u32 a, u32 b, int r)
{
  u32 i, last = b;
  for (i = a; i < b; i++) { const Cell *x = cell_in(&doc->p[i]->pf, t); if (x && x->row == r) last = i; }
  return last;
}
#define row_last(...) ed_row_last(__VA_ARGS__)
/* the rows and grid columns the selection covers in the caret's table (the caret's cell alone if
   nothing is selected) */
void ed_sel_rect(Ed *e, int *r0, int *r1, int *c0, int *c1)
{
  u16 t;
  const Cell *c = &e->doc->p[e->caret.para]->pf.cell;
  if (!has_sel(e) || !tbl_block(e->doc, e->anchor, e->caret, &t, r0, r1, c0, c1)) { *r0 = *r1 = c->row; *c0 = c->col; *c1 = c->col + c->span - 1; }
}
#define sel_rect(...) ed_sel_rect(__VA_ARGS__)
i32 ed_table_room(Doc *doc, u32 pi)
{
  const ParaFmt *pf = &doc->p[pi]->pf;
  if (is_nested(pf)) {
    Table *o = &doc->tables[pf->outer.table - 1];
    i32 w = -o->marl - o->marr;
    int c;
    for (c = pf->outer.col; c < pf->outer.col + pf->outer.span && c < o->ncols; c++) w += o->grid[c];
    return w > 720 ? w : 720;
  }
  return para_page(doc, pi)->width - para_page(doc, pi)->left - para_page(doc, pi)->right;
}
#define table_room(...) ed_table_room(__VA_ARGS__)

/* the commands the view doesn't need to be there for (edit.h) */
static const unsigned mine[] = {
  CMD_BOLD, CMD_ITALIC, CMD_UNDERLINE, CMD_STRIKE, CMD_CBORDER, CMD_SUPER, CMD_SUB, CMD_CAPS, CMD_SIZE,
  CMD_FONT, CMD_ALIGN, CMD_SPACING, CMD_STYLE, CMD_BULLETS, CMD_NUMBERS, CMD_INDENT, CMD_OUTDENT, CMD_UNDO,
  CMD_REDO, CMD_DELETE, CMD_SELALL, CMD_REPLACEALL, CMD_COLUMNS, CMD_LINENUM, CMD_PAGEALIGN, CMD_LINEOPTS,
  CMD_SECTBREAK, CMD_HYPHENATE, CMD_DROPCAP, CMD_DESIGN, CMD_COLBREAK, CMD_PAGEBREAK, CMD_END, CMD_LINEBREAK,
  CMD_COLOR, CMD_HIGHLIGHT, CMD_GROW, CMD_CLEARFMT, CMD_CASE, CMD_NEXTNOTE, CMD_MERGE, CMD_SPLIT, CMD_VALIGN,
  CMD_SHADE, CMD_DELCOMMENT, CMD_NEXTCOMMENT, CMD_RESOLVE, CMD_NEXTCHANGE, CMD_SORT, CMD_TEXT, CMD_REPLACE,
  CMD_LINK, CMD_UNLINK, CMD_BLANKPAGE, CMD_TOCREMOVE, CMD_SELUNIT, CMD_TABLE, CMD_ROW_ABOVE, CMD_ROW_BELOW,
  CMD_COL_LEFT, CMD_COL_RIGHT, CMD_DEL_ROW, CMD_DEL_COL, CMD_DEL_TABLE, CMD_ROW_ABOVE, CMD_ROW_BELOW,
  CMD_COL_LEFT, CMD_COL_RIGHT, CMD_DEL_ROW, CMD_DEL_COL, CMD_INDENTS, CMD_PARAFMT, CMD_TABS, CMD_PICTURE,
  CMD_BOOKMARK, CMD_UNBOOKMARK, CMD_XREF, CMD_SHAPE, CMD_SETSTYLE, CMD_DELSTYLE, CMD_CHARSTYLE, CMD_CHARFMT,
  CMD_LISTPRESET, CMD_LISTDEF, CMD_LISTRESTART, CMD_LISTCONTINUE, CMD_HEADNUM, CMD_DOCLOOK, CMD_PAGECOLOR,
  CMD_PICSIZE, CMD_HEADERROW, CMD_TSTYLE, CMD_TLOOK, CMD_TBORDERS, CMD_TSELECT, CMD_TPROPS, CMD_SPLITCELLS,
  CMD_SPLITTABLE, CMD_ROWH, CMD_COLW, CMD_DISTCOLS, CMD_TSORT, CMD_TOTEXT, CMD_TOTABLE, CMD_FORMULA,
  CMD_COLEDGE,
};
int ed_handles(unsigned cmd)
{
  size_t k;
  for (k = 0; k < sizeof mine / sizeof mine[0]; k++) if (mine[k] == cmd) return 1;
  return 0;
}
/* a command (CMD_, arg its value or struct) on the document, caret and selection in e */
int ed_command(Ed *e, unsigned cmd, long arg)
{
  struct { unsigned cmd; long arg; } mm, *m = &mm;
  Doc *doc = e->doc;
  CharFmt v;
  int edited = 1, beep = 0;
  if (!doc || !ed_handles(cmd)) return ED_NOTMINE;
  mm.cmd = cmd; mm.arg = arg;
  memset(&v, 0, sizeof v);
  doc->rvtrack = (u16)(tracking(e) ? rev_id(e) + 1 : 0);       /* (WP5: formatting changes tracked too) */
  switch (m->cmd) {
  case CMD_BOLD: char_format(e, 0, NULL, CF_BOLD); break;
  case CMD_ITALIC: char_format(e, 0, NULL, CF_ITALIC); break;
  case CMD_UNDERLINE: char_format(e, 0, NULL, CF_UNDERLINE); break;
  case CMD_STRIKE: char_format(e, 0, NULL, CF_STRIKE); break;
  case CMD_CBORDER: {   /* on, or off if the selection's start (or the caret) already has one */
    CharFmt v;
    Pos a = sel_lo(e);
    const CharFmt *f = has_sel(e) ? para_fmt_at(doc->p[a.para], a.off) : e->pending ? &e->pendfmt : para_fmt_before(doc->p[a.para], a.off);
    memset(&v, 0, sizeof v);
    v.fx = (u8)(f->fx & FX_BORDER ? 0 : FX_BORDER);
    char_format(e, CM_CBORDER, &v, 0);
    break; }
  case CMD_SUPER: char_format(e, 0, NULL, CF_SUPER); break;
  case CMD_SUB: char_format(e, 0, NULL, CF_SUB); break;
  case CMD_CAPS: char_format(e, 0, NULL, CF_CAPS); break;
  case CMD_SIZE: v.size = (u16)m->arg; char_format(e, CM_SIZE, &v, 0); break;
  case CMD_FONT: v.font = (u8)doc_font(doc, (const char *)m->arg); char_format(e, CM_FONT, &v, 0); break;
  case CMD_ALIGN: { ParaFmt pf; memset(&pf, 0, sizeof pf); pf.align = (u8)m->arg; sel_para_format(e, PM_ALIGN, &pf); break; }
  case CMD_SPACING: { ParaFmt pf; memset(&pf, 0, sizeof pf); pf.line = m->arg; pf.linerule = LS_AUTO; sel_para_format(e, PM_LINE, &pf); break; }
  case CMD_STYLE:
    if ((int)m->arg >= 0 && (int)m->arg < doc->nstyles && doc->styles[m->arg].type == ST_CHAR) {      /* a character style from the gallery */
      Pos a = sel_lo(e), b = sel_hi(e);
      if (!has_sel(e)) { select_word(e); a = sel_lo(e); b = sel_hi(e); }
      if (!pos_cmp(a, b) || !doc_char_style(doc, a, b, (int)m->arg)) { beep = 1; edited = 0; }
      break;
    }
    sel_apply_style(e, (int)m->arg); e->pending = 0; break;
  case CMD_BULLETS: list_toggle(e, 0); break;
  case CMD_NUMBERS: list_toggle(e, 1); break;
  case CMD_INDENT: indent(e, 1); break;
  case CMD_OUTDENT: indent(e, -1); break;
  case CMD_UNDO: if (!doc_undo(doc, &e->caret)) beep = 1; e->anchor = e->caret; break;
  case CMD_REDO: if (!doc_redo(doc, &e->caret)) beep = 1; e->anchor = e->caret; break;
  case CMD_DELETE: delete_sel(e); break;
  case CMD_SELALL: e->anchor = doc_start(doc); e->caret = doc_end_pos(doc); edited = 0; break;
  case CMD_REPLACEALL: {
    struct QFind *q = (struct QFind *)m->arg;
    q->count = doc_replace_all(doc, q->what, q->with, q->flags & ~FIND_BACK);
    if (!q->count) { beep = 1; edited = 0; }
    e->caret = e->anchor = pos_clamp(doc, e->caret);
    break; }
  case CMD_COLUMNS: case CMD_LINENUM: case CMD_PAGEALIGN: case CMD_LINEOPTS: {
    /* section formats: a new one for each section changed, on the paragraph that ends it (undoable) */
    u32 a = 0, b = doc->np - 1, i;
    if (m->cmd == CMD_COLUMNS) { a = b = doc_sect_end(doc, e->caret.para); }
    if (in_table(&doc->p[doc_sect_end(doc, doc->np - 1)]->pf) && b == doc->np - 1) { beep = 1; edited = 0; break; }
    doc_begin(doc, e->caret);
    for (i = a; i <= b; i++) {
      SectFmt s;
      ParaFmt pf;
      if (!doc->p[i]->pf.sect && i != doc->np - 1) continue;
      if (in_table(&doc->p[i]->pf)) continue;
      s = *doc_sect(doc, i);
      if (m->cmd == CMD_COLUMNS) { if (m->arg) s.cols = (u8)m->arg; else s.colline = (u8)!s.colline; }
      else if (m->cmd == CMD_LINENUM) s.linenum = (u8)m->arg;
      else if (m->cmd == CMD_LINEOPTS) {
        const struct QLineNum *q = (const struct QLineNum *)m->arg;
        s.linenum = q->linenum; s.lnby = q->by; s.lnstart = q->start; s.lndist = q->dist;
      }
      else s.valign = (u8)m->arg;
      memset(&pf, 0, sizeof pf);
      if (!(pf.sect = (u16)doc_add_sect(doc, &s))) break;
      doc_para_format(doc, i, i, PM_SECT, &pf);
    }
    doc_end(doc, e->caret);
    break; }
  case CMD_SECTBREAK: {
    /* the paragraph before the caret ends a section like the one it is in; the one after starts as asked */
    SectFmt s, t;
    ParaFmt pf;
    u32 se;
    if (in_table(&doc->p[e->caret.para]->pf)) { beep = 1; edited = 0; break; }
    doc_begin(doc, e->caret);
    delete_sel(e);
    s = *doc_sect(doc, e->caret.para);
    s.titlepg = (u8)sect_titlepg(doc, &s, doc_last_sect(doc, e->caret.para));     /* (Word copies the section's settings) */
    doc_insert(doc, &e->caret, "\n", 1, NULL);
    memset(&pf, 0, sizeof pf);
    if ((pf.sect = (u16)doc_add_sect(doc, &s))) doc_para_format(doc, e->caret.para - 1, e->caret.para - 1, PM_SECT, &pf);
    se = doc_sect_end(doc, e->caret.para);
    t = s; t.start = (u8)m->arg;
    if (!in_table(&doc->p[se]->pf) && (pf.sect = (u16)doc_add_sect(doc, &t))) doc_para_format(doc, se, se, PM_SECT, &pf);
    doc_end(doc, e->caret);
    e->anchor = e->caret;
    break; }
  case CMD_HYPHENATE: doc->hyphenate = (u8)(m->arg != 0); doc->dirty = 1; break;
  case CMD_DROPCAP: {
    ParaFmt pf;
    if (in_table(&doc->p[e->caret.para]->pf)) { beep = 1; edited = 0; break; }
    memset(&pf, 0, sizeof pf);
    pf.dropcap = (u8)((m->arg & 255) ? ((m->arg >> 8) & 255 ? (m->arg >> 8) & 255 : 3) : 0); pf.dropmargin = (u8)((m->arg & 255) == 2);
    doc_para_format(doc, e->caret.para, e->caret.para, PM_DROP, &pf);
    break; }
  case CMD_DESIGN: doc->dirty = 1; break;
  case CMD_COLBREAK:
  case CMD_PAGEBREAK: {
    ParaFmt pf;
    doc_begin(doc, e->caret);
    delete_sel(e);
    doc_insert(doc, &e->caret, "\n", 1, NULL);
    memset(&pf, 0, sizeof pf);
    if (m->cmd == CMD_COLBREAK) pf.colbreak = 1; else pf.pagebreak = 1;
    doc_para_format(doc, e->caret.para, e->caret.para, PM_BREAK, &pf);
    doc_end(doc, e->caret);
    e->anchor = e->caret;
    break; }
  case CMD_END: e->caret = e->anchor = doc_end_pos(doc); edited = 0; break;
  case CMD_LINEBREAK: insert_text(e, "\v", 1); break;
  case CMD_COLOR: v.color = (u32)m->arg; char_format(e, CM_COLOR, &v, 0); break;
  case CMD_HIGHLIGHT: v.hl = (u32)m->arg == COLOR_AUTO ? 0 : HL_ON | ((u32)m->arg & 0xFFFFFF); char_format(e, CM_HL, &v, 0); break;
  case CMD_GROW: case CMD_CLEARFMT: case CMD_CASE: {
    Pos a, b;
    if (!format_range(e, &a, &b)) { edited = 0; beep = 1; break; }
    if (m->cmd == CMD_GROW) doc_grow(doc, a, b, (int)m->arg);
    else if (m->cmd == CMD_CLEARFMT) doc_clear_format(doc, a, b);
    else doc_change_case(doc, a, b, (int)m->arg);
    break; }
  case CMD_NEXTNOTE: {
    /* from the caret on, wrapping round once */
    u32 pi = e->caret.para, off = e->caret.off + (e->caret.off + 4 <= doc->p[e->caret.para]->len && IS_NOTE(doc->p[e->caret.para]->t + e->caret.off) ? 4 : 0), n;
    int found = 0;
    for (n = 0; n <= doc->np && !found; n++, pi = (pi + 1) % doc->np, off = 0) {
      Para *p = doc->p[pi];
      u32 k;
      for (k = off; k + 4 <= p->len; k++) if (IS_NOTE(p->t + k)) { e->caret.para = pi; e->caret.off = k; e->anchor = e->caret; found = 1; break; }
    }
    if (!found) beep = 1;
    edited = 0;
    break; }
  case CMD_MERGE:
    if (!tbl_merge(doc, sel_lo(e), sel_hi(e))) { beep = 1; edited = 0; }
    else { e->caret = e->anchor = pos_clamp(doc, sel_lo(e)); }
    break;
  case CMD_SPLIT: { Pos c = e->caret; if (!tbl_split(doc, &c)) { beep = 1; edited = 0; } else e->caret = e->anchor = c; break; }
  case CMD_VALIGN: case CMD_SHADE: {
    Pos a = sel_lo(e), b = sel_hi(e);
    if (!tbl_cell_format(doc, a, b, m->cmd == CMD_SHADE, (u32)m->arg)) { beep = 1; edited = 0; }
    else { e->anchor = pos_clamp(doc, a); e->caret = pos_clamp(doc, b); }
    break; }
  case CMD_DELCOMMENT: {
    int k = doc_comment_at(doc, has_sel(e) ? sel_lo(e) : e->caret, NULL, NULL);
    if (k < 0 && has_sel(e)) { Pos q = sel_lo(e); q.off += 4 <= doc->p[q.para]->len - q.off ? 4 : 0; k = doc_comment_at(doc, q, NULL, NULL); }
    if (k < 0 || !doc_delete_comment(doc, k)) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = pos_clamp(doc, e->caret);
    break; }
  case CMD_NEXTCOMMENT: {
    /* the next (arg > 0) or previous comment's range selected */
    u32 pi = e->caret.para, n;
    int dir = (int)m->arg, found = 0;
    Pos at = e->caret;
    for (n = 0; n <= doc->np && !found; n++) {
      Para *q = doc->p[pi];
      if (dir > 0) {
        u32 k0 = pi == e->caret.para && n == 0 ? e->caret.off : 0, k;
        for (k = k0; k + 4 <= q->len; k++) if (IS_CSTART(q->t + k) && !(pi == e->caret.para && n == 0 && k + 4 == e->caret.off)) { at.para = pi; at.off = k; found = 1; break; }
        pi = (pi + 1) % doc->np;
      } else {
        u32 k = pi == e->caret.para && n == 0 ? e->caret.off : q->len;
        while (k >= 4) {
          k = (u32)utf8_prev(q->t, k);
          if (IS_CSTART(q->t + k) && !(pi == e->caret.para && n == 0 && k + 4 >= e->caret.off)) { at.para = pi; at.off = k; found = 1; break; }
        }
        pi = pi ? pi - 1 : doc->np - 1;
      }
    }
    if (found) {
      Pos ce;
      int k = note_index(doc->p[at.para]->t + at.off);
      if (!doc_comment_mark(doc, k, 1, &ce)) ce = at;
      at.off += 4;
      e->anchor = at; e->caret = pos_cmp(ce, at) > 0 ? ce : at;
    } else beep = 1;
    edited = 0;
    break; }
  case CMD_RESOLVE: {
    /* arg: bit 0 accept (else reject), bits 1-2: 0 this change, 1 all, 2 this and on to the next */
    int accept = (int)(m->arg & 1), how = (int)(m->arg >> 1);
    Pos a, b, was = e->caret;
    if (how == 1) { a = doc_start(doc); b = doc_end_pos(doc); }
    else if (has_sel(e)) { a = sel_lo(e); b = sel_hi(e); }
    else {
      /* the change at the caret, or the next one */
      Para *q = doc->p[e->caret.para];
      u32 r, rs = 0;
      a = b = e->caret;
      for (r = 0; r < q->nr; r++) {
        if (rv_is_change(&q->r[r].f) && rs <= e->caret.off && q->r[r].end >= e->caret.off && q->r[r].end > rs) { a.off = rs; b.off = q->r[r].end; break; }
        rs = q->r[r].end;
      }
      if (r == q->nr && !doc_next_change(doc, e->caret, 1, &a, &b)) { beep = 1; edited = 0; break; }
    }
    if (!doc_resolve(doc, a, b, accept)) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = pos_clamp(doc, how == 1 ? was : a);      /* (all of them: the caret stays where it was, as in Word) */
    if (how == 2 && doc_next_change(doc, e->caret, 1, &a, &b)) { e->anchor = a; e->caret = b; }
    break; }
  case CMD_NEXTCHANGE: {
    Pos a, b;
    if (doc_next_change(doc, (int)m->arg > 0 ? sel_hi(e) : sel_lo(e), (int)m->arg, &a, &b)) { e->anchor = a; e->caret = b; }
    else beep = 1;
    edited = 0;
    break; }
  case CMD_SORT:
    if (!doc_sort(doc, sel_lo(e).para, sel_hi(e).para)) { beep = 1; edited = 0; }
    else { e->anchor.para = sel_lo(e).para; e->anchor.off = 0; e->caret = e->anchor; }
    break;
  case CMD_TEXT: case CMD_REPLACE: insert_text(e, (const char *)m->arg, (u32)strlen((const char *)m->arg)); break;
  case CMD_LINK: case CMD_UNLINK: {
    /* on the selection, or on the whole link the caret is in */
    const struct QLink *q = (const struct QLink *)m->arg;
    Pos a = sel_lo(e), b = sel_hi(e), la, lb, end;
    int ok;
    if (!has_sel(e) && doc_link_at(doc, e->caret, &la, &lb)) { a = la; b = lb; }
    doc_begin(doc, a);
    if (m->cmd == CMD_LINK && q && q->text && q->text[0] && pos_cmp(a, b) && a.para == b.para) {
      /* the text to show changed: it replaces what was there */
      u32 n = b.off - a.off;
      if (strlen(q->text) != n || memcmp(doc->p[a.para]->t + a.off, q->text, n)) { doc_delete(doc, a, b); b = a; }
    }
    ok = m->cmd == CMD_LINK ? (q && doc_set_link(doc, a, b, q->url, q->text, &end)) : doc_set_link(doc, a, b, NULL, NULL, &end);
    doc_end(doc, ok ? end : a);
    if (!ok) { beep = 1; edited = 0; break; }
    e->anchor = e->caret = end; e->pending = 0;
    break; }
  case CMD_BLANKPAGE: {
    /* a page break, an empty Normal paragraph, another page break; the caret on the empty page.
       At a paragraph's start one split is enough: the empty part before it is the blank page */
    ParaFmt pf;
    u32 blank;
    int start, k;
    if (in_table(&doc->p[e->caret.para]->pf)) { beep = 1; edited = 0; break; }
    doc_begin(doc, e->caret);
    delete_sel(e);
    start = e->caret.off == 0;
    doc_insert(doc, &e->caret, "\n\n", start ? 1 : 2, NULL);
    blank = e->caret.para - 1;
    if ((k = doc_style(doc, "Normal")) >= 0) doc_apply_style(doc, blank, blank, k);
    memset(&pf, 0, sizeof pf); pf.pagebreak = 1;
    doc_para_format(doc, blank, e->caret.para, PM_BREAK, &pf);
    e->caret.para = blank; e->caret.off = 0; e->anchor = e->caret;
    doc_end(doc, e->caret);
    break; }
  case CMD_TOCREMOVE:
    doc_begin(doc, e->caret);
    if (!doc_toc_remove(doc, &e->caret)) { beep = 1; edited = 0; }
    doc_end(doc, e->caret);
    e->caret = e->anchor = pos_clamp(doc, e->caret);
    break;
  case CMD_SELUNIT: {
    /* the sentence round the caret (to just after its full stop and the spaces after that), or the
       whole paragraph */
    Para *p = doc->p[e->caret.para];
    u32 a = e->caret.off, b = e->caret.off;
    if (m->arg) { a = 0; b = p->len; }
    else {
      while (a > 0 && !((p->t[a - 1] == ' ' || p->t[a - 1] == '\t') && a >= 2 && strchr(".!?", p->t[a - 2]))) a--;
      while (b < p->len && !strchr(".!?", p->t[b])) b++;
      while (b < p->len && strchr(".!?\"')", p->t[b])) b++;
      while (b < p->len && p->t[b] == ' ') b++;
    }
    e->anchor.para = e->caret.para; e->anchor.off = a; e->caret.off = b;
    edited = 0;
    break; }
  case CMD_TABLE: {
    int rows = (int)((m->arg >> 8) & 0xFFFF), cols = (int)(m->arg & 255);
    doc_begin(doc, e->caret);
    delete_sel(e);
    if (!tbl_insert(doc, &e->caret, rows, cols, in_table(&doc->p[e->caret.para]->pf) ? column_width(doc, e->caret.para) : table_room(doc, e->caret.para))) beep = 1;
    doc_end(doc, e->caret);
    e->anchor = e->caret;
    break; }
  case CMD_ROW_ABOVE: case CMD_ROW_BELOW: case CMD_COL_LEFT: case CMD_COL_RIGHT: case CMD_DEL_ROW: case CMD_DEL_COL: case CMD_DEL_TABLE: {
    int r;
    e->caret = sel_lo(e);
    switch (m->cmd) {
    case CMD_ROW_ABOVE: r = tbl_row_insert(doc, &e->caret, 0); break;
    case CMD_ROW_BELOW: r = tbl_row_insert(doc, &e->caret, 1); break;
    case CMD_COL_LEFT: r = tbl_col_insert(doc, &e->caret, 0); break;
    case CMD_COL_RIGHT: r = tbl_col_insert(doc, &e->caret, 1); break;
    case CMD_DEL_ROW: r = tbl_row_delete(doc, &e->caret); break;
    case CMD_DEL_COL: r = tbl_col_delete(doc, &e->caret); break;
    default: r = tbl_delete(doc, &e->caret);
    }
    if (!r) beep = 1;
    e->anchor = e->caret;
    break; }
  case CMD_INDENTS: {
    const i32 *iv = (const i32 *)m->arg;
    ParaFmt pf;
    memset(&pf, 0, sizeof pf);
    pf.left = iv[0]; pf.first = iv[1]; pf.right = iv[2];
    doc_para_format(doc, sel_lo(e).para, sel_hi(e).para, PM_INDENT, &pf);
    break; }
  case CMD_PARAFMT: {
    const struct QParaFmt *q = (const struct QParaFmt *)m->arg;
    sel_para_format(e, q->mask, &q->pf);
    break; }
  case CMD_TABS: {
    const struct QTabs *q = (const struct QTabs *)m->arg;
    ParaFmt pf;
    memset(&pf, 0, sizeof pf);
    memcpy(pf.tabs, q->pos, sizeof pf.tabs); memcpy(pf.tabkind, q->kind, sizeof pf.tabkind); memcpy(pf.tablead, q->lead, sizeof pf.tablead);
    doc_para_format(doc, sel_lo(e).para, sel_hi(e).para, PM_TABS, &pf);
    break; }
  case CMD_PICTURE: {
    Image *im;
    char t[8];
    i32 w;
    if (m->arg < 0 || m->arg >= doc->nimages) { edited = 0; break; }
    im = &doc->images[m->arg];
    w = column_width(doc, sel_lo(e).para);
    if (im->cx > w) { im->cy = (i32)((long)im->cy * w / im->cx); im->cx = w; }    /* not wider than the column */
    pic_utf8(t, (int)m->arg);
    insert_text(e, t, 4);
    break; }
  case CMD_BOOKMARK: {
    /* the selection, or with none the caret's paragraph, made the bookmark */
    Pos a = sel_lo(e), b = sel_hi(e);
    const char *nm = (const char *)m->arg;
    if (!has_sel(e)) { a.off = 0; b = a; b.off = doc->p[a.para]->len; }
    if (!nm || !nm[0] || !doc_set_bmark(doc, a, b, nm)) { beep = 1; edited = 0; }
    break; }
  case CMD_UNBOOKMARK:
    if (!m->arg || !doc_remove_bmark(doc, (const char *)m->arg)) { beep = 1; edited = 0; }
    break;
  case CMD_XREF: {
    /* the bookmark's text (one paragraph's worth) or the page-reference field, linked to the
       bookmark (so Ctrl-click goes there), in the caret's formatting; one undo step with the hidden
       bookmark a heading gets */
    const struct QXref *q = (const struct QXref *)m->arg;
    char name[64], url[80];
    Pos a, b;
    CharFmt f;
    if (!q) { edited = 0; break; }
    doc_begin(doc, e->caret);
    delete_sel(e);
    if (q->para >= 0 && (u32)q->para < doc->np) {
      /* a heading: its own hidden bookmark (the one there, or a new one) */
      Pos h;
      int k;
      h.para = (u32)q->para; h.off = 0;
      k = doc_bmark_at(doc, h, &a, &b);
      if (k && doc_bmark_name(doc, k)[0] == '_') strcpy(name, doc_bmark_name(doc, k));
      else {
        int n = 1;
        do sprintf(name, "_Ref%d", n++); while (doc_bmark_find(doc, name, NULL, NULL));
        b = h; b.off = doc->p[h.para]->len;
        if (!doc_set_bmark(doc, h, b, name)) name[0] = 0;
      }
    } else if (q->name) { strncpy(name, q->name, sizeof name - 1); name[sizeof name - 1] = 0; }
    else name[0] = 0;
    if (!name[0] || !doc_bmark_find(doc, name, &a, &b)) { doc_end(doc, e->caret); beep = 1; edited = 0; break; }
    sprintf(url, "#%.70s", name);
    f = *para_fmt_before(doc->p[e->caret.para], e->caret.off);
    f.link = (u16)doc_link(doc, url);
    f.bmark = 0;
    if (q->kind == 1) doc_insert(doc, &e->caret, FIELD_PAGEREF, 3, &f);
    else {
      /* its text, up to its paragraph's end, without objects, notes or fields */
      char t[256];
      u32 i, n = 0, xe = a.para == b.para ? b.off : doc->p[a.para]->len;
      const char *s = doc->p[a.para]->t;
      for (i = a.off; i < xe && n < sizeof t - 4; ) {
        if (i + 4 <= xe && (IS_PIC(s + i) || IS_NOTE(s + i) || IS_MARK(s + i) || IS_ENOTE(s + i))) { i += 4; continue; }
        if (i + 3 <= xe && IS_FIELD(s + i)) { i += 3; continue; }
        if (s[i] == '\t' || s[i] == '\v') { t[n++] = ' '; i++; continue; }
        t[n++] = s[i++];
      }
      if (n) doc_insert(doc, &e->caret, t, n, &f);
    }
    doc_end(doc, e->caret);
    e->anchor = e->caret;
    break; }
  case CMD_SHAPE: {
    int sh = (int)m->arg, k = doc_add_shape(doc, sh < 0 ? -1 : sh, sh < 0 ? 2880 : 1440, sh < 0 || sh == SH_LINE || sh == SH_ARROW ? 1440 / (sh < 0 ? 1 : 2) : 1440);
    char t[8];
    if (k < 0) { edited = 0; break; }
    /* at the paragraph's top left in its column, in front of the text (a text box: square) */
    doc->images[k].hrel = POS_COLUMN; doc->images[k].x = 0; doc->images[k].vrel = POS_PARA; doc->images[k].y = 0;
    pic_utf8(t, k);
    e->caret = e->anchor = sel_hi(e);           /* after the selection (another object, say), not over it */
    insert_text(e, t, 4);
    e->anchor = e->caret; e->anchor.off -= 4;
    break; }
  case CMD_SETSTYLE: {
    struct QStyle *q = (struct QStyle *)m->arg;
    int k = doc_set_style(doc, q->k, &q->s);
    if (k < 0) { beep = 1; edited = 0; break; }
    q->k = k;
    break; }
  case CMD_DELSTYLE: if (!doc_delete_style(doc, (int)m->arg)) { beep = 1; edited = 0; } break;
  case CMD_CHARSTYLE: {
    Pos a = sel_lo(e), b = sel_hi(e);
    if (!has_sel(e)) { select_word(e); a = sel_lo(e); b = sel_hi(e); }
    if (!pos_cmp(a, b) || !doc_char_style(doc, a, b, (int)m->arg)) { beep = 1; edited = 0; }
    break; }
  case CMD_CHARFMT: {
    const struct QCharFmt *q = (const struct QCharFmt *)m->arg;
    char_format(e, q->mask, &q->cf, 0);
    break; }
  case CMD_LISTPRESET: {
    int l = doc_list_preset(doc, (int)m->arg);
    if (!l || !doc_list_apply(doc, sel_lo(e).para, sel_hi(e).para, l)) { beep = 1; edited = 0; }
    break; }
  case CMD_LISTDEF: {
    int l = doc_add_list(doc, (const ListDef *)m->arg);
    if (!l || !doc_list_apply(doc, sel_lo(e).para, sel_hi(e).para, l)) { beep = 1; edited = 0; }
    break; }
  case CMD_LISTRESTART: if (!doc_list_restart(doc, e->caret.para, (int)m->arg)) { beep = 1; edited = 0; } break;
  case CMD_LISTCONTINUE: if (!doc_list_continue(doc, e->caret.para)) { beep = 1; edited = 0; } break;
  case CMD_HEADNUM: if (!doc_heading_numbering(doc, (int)m->arg)) { beep = 1; edited = 0; } break;
  case CMD_DOCLOOK: {
    int kind = (int)(m->arg >> 8), v = (int)(m->arg & 255), ok;
    ok = kind == 0 ? doc_style_set(doc, v) : kind == 1 ? doc_theme_fonts(doc, v) : kind == 2 ? doc_para_spacing(doc, v) :
         kind == 3 ? doc_color_set(doc, v) : doc_theme(doc, v);
    if (!ok) { beep = 1; edited = 0; }
    break; }
  case CMD_PAGECOLOR:   /* not in the undo history, like the page setup */
    if (doc->pagecolor == (u32)m->arg) { edited = 0; break; }
    doc->pagecolor = (u32)m->arg;
    doc->dirty = 1;
    break;
  case CMD_PICSIZE: {
    Pos at, end;
    Image *im;
    u8 *copy;
    int k, nk;
    char t[8];
    CharFmt f;
    i32 w;
    if (!pic_near(e, &at) || (k = pic_index(doc->p[at.para]->t + at.off)) >= doc->nimages ||
        doc->images[k].kind != OBJ_PICTURE || !doc->images[k].data) { beep = 1; edited = 0; break; }   /* (a picture's: not a shape's) */
    im = &doc->images[k];
    w = column_width(doc, at.para) * (i32)m->arg / 100;
    if (w < 60) w = 60;
    /* a new entry at the new size takes the old one's place in the text: an edit like any other, so undoable */
    if (!(copy = (u8 *)malloc(im->len))) { edited = 0; break; }
    memcpy(copy, im->data, im->len);
    nk = doc_add_image(doc, copy, im->len, w, (i32)((long)w * doc->images[k].ph / (doc->images[k].pw ? doc->images[k].pw : 1)));
    if (nk < 0) { edited = 0; break; }
    f = *para_fmt_at(doc->p[at.para], at.off);
    end = at; end.off += 4;
    pic_utf8(t, nk);
    doc_begin(doc, at);
    doc_delete(doc, at, end);
    doc_insert(doc, &at, t, 4, &f);
    doc_end(doc, at);
    e->anchor = at; e->anchor.off -= 4; e->caret = at;          /* the picture stays selected */
    break; }
  case CMD_HEADERROW: {
    Para *cp = doc->p[e->caret.para];
    u32 a, b, i;
    u8 on;
    if (!in_table(&cp->pf)) { beep = 1; edited = 0; break; }
    on = (u8)!cp->pf.cell.header;
    a = tbl_first(doc, e->caret.para); b = tbl_end(doc, e->caret.para);
    doc_begin(doc, e->caret);
    for (i = a; i < b; i++)
      if (doc->p[i]->pf.cell.row == cp->pf.cell.row) { ParaFmt pf = doc->p[i]->pf; pf.cell.header = on; doc_para_format(doc, i, i, PM_CELL, &pf); }
    doc_end(doc, e->caret);
    break; }
  case CMD_TSTYLE: case CMD_TLOOK: {
    Table *t = doc_table(doc, &doc->p[e->caret.para]->pf);
    Pos c = e->caret;
    u16 look;
    int ts;
    if (!t) { beep = 1; edited = 0; break; }
    look = t->look; ts = t->tstyle;
    if (m->cmd == CMD_TSTYLE) ts = (int)m->arg; else look ^= (u16)m->arg;
    if (!tbl_apply_style(doc, &c, ts, look)) { beep = 1; edited = 0; break; }
    e->caret = c; if (!has_sel(e)) e->anchor = c;
    break; }
  case CMD_TBORDERS: {
    const struct QBorders *q = (const struct QBorders *)m->arg;
    Pos a = has_sel(e) ? e->anchor : e->caret, b = e->caret;
    if (!in_table(&doc->p[e->caret.para]->pf) || !tbl_borders(doc, a, b, q->which, q->style, q->width, q->color)) { beep = 1; edited = 0; }
    break; }
  case CMD_TSELECT: {
    u16 t = doc->p[e->caret.para]->pf.cell.table;
    const Cell *c = &doc->p[e->caret.para]->pf.cell;
    u32 a, b, i;
    int r, rows = 0;
    if (!t) { beep = 1; edited = 0; break; }
    a = tbl_first(doc, e->caret.para); b = tbl_end(doc, e->caret.para);
    for (i = a; i < b; i++) { const Cell *x = cell_in(&doc->p[i]->pf, t); if (x && x->row + 1 > rows) rows = x->row + 1; }
    switch ((int)m->arg) {
    case 0: select_cell(e, e->caret.para); break;
    case 1: {                                   /* the column: from its top cell to its bottom one */
      u32 top = cell_para_at(doc, t, a, b, 0, c->col), bot = b;
      for (r = rows - 1; r >= 0 && bot >= b; r--) bot = cell_para_at(doc, t, a, b, r, c->col);
      if (top >= b || bot >= b) { beep = 1; break; }
      e->anchor.para = top; e->anchor.off = 0;
      e->caret.para = cell_end(doc, bot) - 1; e->caret.off = doc->p[e->caret.para]->len;
      break; }
    case 2: {
      u32 first = cell_para_at(doc, t, a, b, c->row, 0), last = row_last(doc, t, a, b, c->row);
      if (first >= b) first = e->caret.para;
      e->anchor.para = first; e->anchor.off = 0;
      e->caret.para = last < b ? last : e->caret.para; e->caret.off = doc->p[e->caret.para]->len;
      break; }
    default:
      e->anchor.para = a; e->anchor.off = 0; e->caret.para = b - 1; e->caret.off = doc->p[b - 1]->len;
    }
    edited = 0;
    break; }
  case CMD_TPROPS: {
    const struct QTableProps *q = (const struct QTableProps *)m->arg;
    Table *t = doc_table(doc, &doc->p[e->caret.para]->pf), nt;
    Pos c = e->caret, a = has_sel(e) ? sel_lo(e) : e->caret, b = has_sel(e) ? sel_hi(e) : e->caret;
    if (!t) { beep = 1; edited = 0; break; }
    nt = *t;
    nt.jc = q->jc; nt.indent = q->indent; nt.autofit = q->autofit;
    nt.marl = q->marl; nt.marr = q->marr; nt.mart = q->mart; nt.marb = q->marb;
    doc_begin(doc, c);
    tbl_set_table(doc, &c, &nt);
    a.para = a.para >= tbl_first(doc, c.para) ? a.para : c.para; b.para = b.para < tbl_end(doc, c.para) ? b.para : c.para;
    tbl_cell_format(doc, a, b, TF_ROWH, (u32)(i32)q->rowh);
    tbl_cell_format(doc, a, b, TF_CANTSPLIT, q->cantsplit);
    tbl_cell_format(doc, a, b, TF_HEADER, q->header);
    doc_end(doc, c);
    e->caret = pos_clamp(doc, e->caret); e->anchor = pos_clamp(doc, e->anchor);
    break; }
  case CMD_SPLITCELLS: {
    Pos c = e->caret;
    if (!tbl_split_cells(doc, &c, (int)((m->arg >> 8) & 255), (int)(m->arg & 255))) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = c;
    break; }
  case CMD_SPLITTABLE: {
    Pos c = e->caret;
    if (!tbl_split_table(doc, &c)) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = c;
    break; }
  case CMD_ROWH: {
    Pos a = has_sel(e) ? sel_lo(e) : e->caret, b = has_sel(e) ? sel_hi(e) : e->caret;
    if (!tbl_cell_format(doc, a, b, TF_ROWH, (u32)m->arg)) { beep = 1; edited = 0; }
    break; }
  case CMD_COLW: case CMD_DISTCOLS: {
    Table *t = doc_table(doc, &doc->p[e->caret.para]->pf), nt;
    Pos c = e->caret;
    int r0, r1, c0, c1, k;
    i32 sum = 0;
    if (!t) { beep = 1; edited = 0; break; }
    sel_rect(e, &r0, &r1, &c0, &c1);
    nt = *t;
    if (m->cmd == CMD_DISTCOLS && c0 == c1) { c0 = 0; c1 = t->ncols - 1; }    /* nothing selected across: every column */
    for (k = c0; k <= c1 && k < t->ncols; k++) sum += t->grid[k];
    {
      /* each selected column that wide (one merged cell alone: its columns share the width) */
      const Cell *cc = &doc->p[e->caret.para]->pf.cell;
      int per = r0 == r1 && c0 == cc->col && c1 == cc->col + cc->span - 1 ? cc->span : 1;
      for (k = c0; k <= c1 && k < t->ncols; k++) nt.grid[k] = m->cmd == CMD_COLW ? (i32)m->arg / per : sum / (c1 - c0 + 1);
    }
    for (k = 0; k < nt.ncols; k++) if (nt.grid[k] < 240) nt.grid[k] = 240;
    if (!tbl_set_table(doc, &c, &nt)) { beep = 1; edited = 0; break; }
    e->caret = c; e->anchor = pos_clamp(doc, e->anchor);
    break; }
  case CMD_TSORT: {
    const struct QSort *q = (const struct QSort *)m->arg;
    Pos c = e->caret;
    if (!tbl_sort(doc, &c, q->col, q->desc, q->numeric, q->header)) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = c;
    break; }
  case CMD_TOTEXT: {
    Pos c = e->caret;
    if (!tbl_to_text(doc, &c, (int)m->arg)) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = c;
    break; }
  case CMD_TOTABLE: {
    Pos c = e->caret;
    if (!tbl_from_text(doc, sel_lo(e).para, sel_hi(e).para, (int)m->arg, para_page(doc, sel_lo(e).para)->width - para_page(doc, sel_lo(e).para)->left - para_page(doc, sel_lo(e).para)->right, &c)) { beep = 1; edited = 0; break; }
    e->caret = e->anchor = c;
    break; }
  case CMD_FORMULA: {
    struct QFormula *q = (struct QFormula *)m->arg;
    if (!(q->ok = tbl_formula(doc, e->caret, q->expr, q->result, sizeof q->result))) { edited = 0; break; }
    insert_text(e, q->result, (u32)strlen(q->result));
    break; }
  case CMD_COLEDGE: {
    const struct QColEdge *q = (const struct QColEdge *)m->arg;
    Table *t = doc_table(doc, &doc->p[e->caret.para]->pf), nt;
    Pos c = e->caret;
    i32 left = 0;
    int k = q->edge;
    if (!t || doc->p[e->caret.para]->pf.cell.table != q->table || k < 1 || k > t->ncols) { edited = 0; break; }
    nt = *t;
    for (left = 0, k = 0; k < q->edge - 1; k++) left += t->grid[k];
    k = q->edge;
    /* the column left of the edge takes the new width; the one right of it gives or takes the difference (the last edge: the table's width changes) */
    {
      i32 w = q->x - left, diff;
      if (w < 240) w = 240;
      diff = w - t->grid[k - 1];
      if (k < t->ncols) { if (t->grid[k] - diff < 240) diff = t->grid[k] - 240; nt.grid[k] = t->grid[k] - diff; }
      nt.grid[k - 1] = t->grid[k - 1] + diff;
    }
    if (!tbl_set_table(doc, &c, &nt)) { edited = 0; break; }
    e->caret = c; e->anchor = pos_clamp(doc, e->anchor);
    break; }
  default: edited = 0;
  }
  return (edited ? ED_EDITED : 0) | (beep ? ED_BEEP : 0);
}
