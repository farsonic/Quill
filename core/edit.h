/*
 * edit.h - the editing commands (CMD_) the page view sends itself, done on a document natively: the
 * selection's helpers (character and paragraph formatting, lists, indents, typing, deleting across
 * table cells, tracked changes) and ed_command(), which does every CMD_ that needs only the document,
 * the caret and the selection. amiga/view.c's MUIM_Quill_Command hands those here and keeps the rest
 * (the clipboard, layout, scrolling, objects being dragged); tests/test_cmds.c runs them natively.
 */
#ifndef QUILL_EDIT_H
#define QUILL_EDIT_H

#include "doc.h"

/* what the commands work on: the document, the caret and the selection's other end (equal: none),
   the formatting the next typing gets (Bold with nothing selected), and tracked changes: on, by
   whom (UTF-8) and when (ISO 8601) */
typedef struct {
  Doc *doc;
  Pos caret, anchor;
  int pending; CharFmt pendfmt;
  int track;
  const char *author, *date;
} Ed;

/* ed_command's answer: ED_NOTMINE if the command needs the view (it does nothing then), else
   ED_EDITED if the document may have changed, ED_BEEP if the command couldn't be done (or found nothing) */
#define ED_NOTMINE (-1)
#define ED_EDITED 1
#define ED_BEEP 2
int ed_command(Ed *e, unsigned cmd, long arg);
int ed_handles(unsigned cmd);                 /* 1 if ed_command does cmd */

/* the selection's helpers (the view calls them for keys and the mouse too) */
Pos ed_sel_lo(const Ed *e);
Pos ed_sel_hi(const Ed *e);
int ed_has_sel(const Ed *e);
int ed_tracking(const Ed *e);                 /* changes are marked (track, or Restrict Editing wants it) */
int ed_rev_id(Ed *e);                         /* the revision new changes are marked with (added if new) */
int ed_format_range(Ed *e, Pos *a, Pos *b);   /* the selection, or the caret's word; 0 none */
/* a selection over several cells is a block of them: their paragraph ranges (end excluded) in
   *first and *end (static, good until the next call), how many; 0 if it isn't a block */
int ed_sel_cells(Ed *e, u32 **first, u32 **end);
void ed_para_format(Ed *e, unsigned mask, const ParaFmt *pf);           /* the selected paragraphs, one undo step */
void ed_apply_style(Ed *e, int style);
void ed_char_format(Ed *e, unsigned mask, const CharFmt *v, unsigned toggle);   /* CM_ fields from v, or CF_ toggled */
void ed_list_toggle(Ed *e, int numbered);
void ed_indent(Ed *e, int dir);
void ed_delete(Ed *e, Pos a, Pos b);          /* a to b, not breaking tables; marked while tracking */
void ed_vdelete(Ed *e, Pos a, Pos b);         /* within a paragraph or plain ones: marked while tracking */
void ed_delete_sel(Ed *e);
void ed_insert_text(Ed *e, const char *s, u32 n);   /* typed at the caret over the selection */
void ed_select_word(Ed *e);                   /* the caret's word and the spaces after it */
void ed_select_cell(Ed *e, u32 pi);           /* the contents of paragraph pi's cell */
i32  ed_column_width(Doc *doc, u32 pi);       /* the width text has at paragraph pi (its cell's, or the page's, less indents) */
i32  ed_table_room(Doc *doc, u32 pi);         /* the width a new table may have there */
int  ed_pic_near(Ed *e, Pos *at);             /* the picture selected or by the caret */
u32  ed_cell_para_at(Doc *doc, u16 t, u32 a, u32 b, int r, int c);
u32  ed_row_last(Doc *doc, u16 t, u32 a, u32 b, int r);
void ed_sel_rect(Ed *e, int *r0, int *r1, int *c0, int *c1);

enum {
  CMD_BOLD = 1, CMD_ITALIC, CMD_UNDERLINE, CMD_STRIKE, CMD_SUPER, CMD_SUB, CMD_CAPS,
  CMD_ALIGN,                /* arg: AL_ */
  CMD_STYLE,                /* arg: style index */
  CMD_SIZE,                 /* arg: half-points */
  CMD_FONT,                 /* arg: (const char *) family */
  CMD_BULLETS, CMD_NUMBERS, CMD_INDENT, CMD_OUTDENT,
  CMD_SPACING,              /* arg: line spacing in 240ths (240 single, 360 one and a half, 480 double) */
  CMD_UNDO, CMD_REDO, CMD_CUT, CMD_COPY, CMD_PASTE, CMD_SELALL, CMD_DELETE,
  CMD_FIND,                 /* arg: (const char *) text: from the caret on, wrapping */
  CMD_PAGEBREAK,
  CMD_TOP,                  /* scroll to the start (a new document) */
  CMD_LINEBREAK,
  CMD_COLOR,                /* arg: 0xRRGGBB or COLOR_AUTO */
  CMD_TABLE,                /* arg: rows << 8 | columns */
  CMD_ROW_ABOVE, CMD_ROW_BELOW, CMD_COL_LEFT, CMD_COL_RIGHT, CMD_DEL_ROW, CMD_DEL_COL, CMD_DEL_TABLE,
  CMD_GOTO,                 /* arg: paragraph: the caret to its start, near the top of the view */
  CMD_TEXT,                 /* arg: (const char *) UTF-8 text typed at the caret ("\n" a new paragraph) */
  CMD_INDENTS,              /* arg: (const i32 *) left, first, right: the paragraphs' indents (the ruler) */
  CMD_TABS,                 /* arg: struct QTabs *: MAX_TABS tab stops (0-terminated), their kinds and leaders */
  CMD_PAGESETUP,            /* the page size or margins changed (main changed Doc.page) */
  CMD_END,                  /* the caret to the end */
  CMD_REPLACE,              /* arg: (const char *) the selection becomes this text */
  CMD_FINDX,                /* arg: struct QFind *: find with options */
  CMD_REPLACE1,             /* arg: struct QFind *: replace the selection if it matches, then find the next */
  CMD_REPLACEALL,           /* arg: struct QFind *: replace every match (count in QFind.count) */
  CMD_HEADERROW,            /* the caret's table row repeats at the top of each page (toggle) */
  CMD_PICTURE,              /* arg: Doc.images index: put it in at the caret (narrowed to fit the column) */
  CMD_PICSIZE,              /* arg: percent of the column's width: the selected picture (or the one by the caret) */
  CMD_REFRESH,              /* the controls (ribbon, status bar...) shown afresh */
  CMD_SELECT,               /* arg: Pos[2]: select from the first to the second, shown in the view */
  CMD_PARAFMT,              /* arg: struct QParaFmt *: the selected paragraphs get the masked fields */
  CMD_HIGHLIGHT,            /* arg: 0xRRGGBB, or COLOR_AUTO for none */
  CMD_GROW,                 /* arg: 1 bigger, -1 smaller (the selection, or the word at the caret) */
  CMD_CLEARFMT,             /* back to the paragraph style's character formatting */
  CMD_CASE,                 /* arg: CASE_ */
  CMD_MARKS,                /* formatting marks shown or not */
  CMD_BRUSH,                /* the format painter: on (the formatting at the caret copied) or off */
  CMD_SORT,                 /* the selected paragraphs sorted A to Z */
  CMD_TOC,                  /* a table of contents at the caret, or the one there is brought up to date */
  CMD_NEXTNOTE,             /* the caret to the next footnote's number */
  CMD_MERGE, CMD_SPLIT,     /* the selected cells (one row) merged; a merged cell split */
  CMD_VALIGN,               /* arg: 0 top, 1 centre, 2 bottom: the selected cells' text */
  CMD_SHADE,                /* arg: 0xRRGGBB or COLOR_AUTO: the selected cells' fill */
  CMD_COMMENT,              /* arg: struct QComment *: a comment on the selection (or the word at the caret), or a comment's new text */
  CMD_DELCOMMENT,           /* the comment at the caret goes */
  CMD_NEXTCOMMENT,          /* arg: 1 the next comment, -1 the previous: its range selected */
  CMD_RESOLVE,              /* arg: bit 0 accept (else reject); arg >> 1: 0 the change at the caret (or selected), 1 all, 2 this one and select the next */
  CMD_NEXTCHANGE,           /* arg: 1 the next tracked change, -1 the previous: selected */
  CMD_COLUMNS,              /* arg: 1-3 the caret's section in that many columns; 0 its line between them on or off */
  CMD_SECTBREAK,            /* arg: SB_: a section break at the caret, the next section starting so */
  CMD_COLBREAK,             /* a column break at the caret */
  CMD_LINENUM,              /* arg: LN_: line numbers in every section */
  CMD_PAGEALIGN,            /* arg: VA_: where the text sits on the pages of every section */
  CMD_HYPHENATE,            /* arg: automatic hyphenation on or off */
  CMD_DROPCAP,              /* arg: 0 none, 1 dropped, 2 in the margin, plus the lines it covers << 8 (0: 3): the caret's paragraph */
  CMD_DESIGN,               /* the watermark or page border changed (main changed Doc.wm or Doc.border) */
  /* tables */
  CMD_TSTYLE,               /* arg: Doc.tstyles number (0: none): the caret's table in that style, its look kept */
  CMD_TLOOK,                /* arg: LK_ flags turned over (the style's heading row, banded rows...) */
  CMD_TBORDERS,             /* arg: struct QBorders *: lines on the selected cells (the caret's cell) */
  CMD_TSELECT,              /* arg: 0 the caret's cell, 1 its column, 2 its row, 3 the table */
  CMD_TGRID,                /* table gridlines (where cells have no lines) shown or not */
  CMD_TPROPS,               /* arg: struct QTableProps *: the table's place, cell margins and layout; the selected rows' height */
  CMD_SPLITCELLS,           /* arg: columns << 8 | rows: the caret's cell split */
  CMD_SPLITTABLE,           /* the table split above the caret's row */
  CMD_AUTOFIT,              /* arg: 0 columns to the contents, 1 the table to the window's width, 2 fixed column widths */
  CMD_ROWH,                 /* arg: (i32) Cell.rowh: the selected rows' height (0 automatic, > 0 at least, < 0 exactly) */
  CMD_COLW,                 /* arg: twips: the selected cells' columns that wide */
  CMD_DISTROWS, CMD_DISTCOLS,   /* the selected rows the same height; the selected columns the same width */
  CMD_TSORT,                /* arg: struct QSort * */
  CMD_TOTEXT,               /* arg: the character between cells' text ('\t', ',' ...) */
  CMD_TOTABLE,              /* arg: the character text is split at (0: each paragraph a row of one cell): the selection a table */
  CMD_FORMULA,              /* arg: struct QFormula *: worked out for the caret's cell, its result put in (result back) */
  CMD_COLEDGE,              /* arg: struct QColEdge *: a column edge of the caret's table dragged (ruler or page) */
  CMD_OBJSET,               /* arg: const Image *: the selected object becomes this (one undo step; still selected) */
  CMD_OBJWRAP,              /* arg: WRAP_: how the selected object sits with the text (floated where it was shown) */
  CMD_SHAPE,                /* arg: SH_, or -1 a text box: a new one at the caret's paragraph, selected */
  CMD_SETSTYLE,             /* arg: struct QStyle *: a style changed (k >= 0) or made (k -1; its index back in k) */
  CMD_DELSTYLE,             /* arg: style index: deleted */
  CMD_CHARSTYLE,            /* arg: character style index (0 none): the selection (or the word at the caret) gets it */
  CMD_CHARFMT,              /* arg: struct QCharFmt *: the selection (or the next typing) gets the masked fields */
  CMD_LISTPRESET,           /* arg: LP_: the selected paragraphs in a new list of that kind */
  CMD_LISTRESTART,          /* arg: the number to start at (0 the list's start): from the caret's paragraph */
  CMD_LISTCONTINUE,         /* the caret's list carries on the numbering of the one before */
  CMD_HEADNUM,              /* arg: LP_ (or -1 none): the heading styles numbered */
  CMD_LISTDEF,              /* arg: const ListDef *: the selected paragraphs in a new list defined so */
  CMD_DOCLOOK,              /* arg: kind << 8 | value: 0 a style set (SS_), 1 fonts (TF_), 2 paragraph spacing (PS_), 3 colours (CS_), 4 a theme (TH_) */
  CMD_PAGECOLOR,
  CMD_CBORDER,              /* a character border on the selection, or off if it has one */            /* arg: Doc.pagecolor (0 none, else HL_ON | 0xRRGGBB) */
  CMD_PASTEAS,              /* arg: PASTE_: paste so */
  CMD_STORY,                /* arg: struct QStoryView *: the document's text changed places with a story's (or back): laid out afresh */
  CMD_GROUP,                /* the floating objects chosen together (Shift-click) made one group */
  CMD_UNGROUP,              /* the selected group taken apart */
  CMD_LINK,                 /* arg: struct QLink *: the selection (or the link at the caret) made a link to url; with
                               nothing selected, text is put in as the link. A link's text changed if text differs */
  CMD_UNLINK,               /* the links in the selection (or the one at the caret) taken off */
  CMD_BLANKPAGE,            /* an empty page at the caret (page breaks before and after an empty paragraph), one undo step */
  CMD_TOCREMOVE,            /* the table of contents taken out */
  CMD_SELUNIT,              /* arg: 0 the caret's sentence, 1 its paragraph, selected */
  CMD_LINEOPTS,             /* arg: struct QLineNum *: line numbering in every section */
  CMD_RESTACK,              /* arg: 1 forward, 2 to the front, -1 backward, -2 to the back: the selected floating object */
  CMD_BOOKMARK,             /* arg: name (UTF-8): the selection made that bookmark (none: the caret's paragraph) */
  CMD_UNBOOKMARK,           /* arg: name: the bookmark taken off */
  CMD_GOTOBM,               /* arg: name: its text selected and shown (a beep if it isn't there) */
  CMD_XREF,                 /* arg: struct QXref *: a cross-reference typed at the caret */
  CMD_OBJALIGN              /* arg: 0-5 align left, centre, right, top, middle, bottom (one object: to the margins;
                               several chosen together: to each other), 6-7 distribute them across, down */
};
/* a hyperlink (UTF-8): its address and the text it shows */
struct QLink { const char *url, *text; };
/* Line Numbering Options: LN_ kind, the first number, every how many lines, twips from the text */
struct QLineNum { u8 linenum, by; u16 start; i32 dist; };
/* a cross-reference: to bookmark name, or (para >= 0) to that heading paragraph (a hidden "_Ref"
   bookmark is put on it if it hasn't one); kind 0 its text, 1 the page it is on */
struct QXref { const char *name; long para; int kind; };
struct QBorders { int which; u8 style, width; u32 color; };      /* TB_, PB_, eighths of a point, 0xRRGGBB */
struct QTableProps { u8 jc, autofit, cantsplit, header; i32 indent, marl, marr, mart, marb; i16 rowh; };
struct QSort { int col, desc, numeric, header; };
struct QFormula { const char *expr; char result[48]; int ok; };
struct QColEdge { u16 table; int edge; i32 x; };                  /* edge k: between grid columns k - 1 and k; x: from the table's left, twips */
struct QComment { const char *text, *author, *initials, *date; int edit; };   /* UTF-8; edit: the comment changed, or -1 for a new one */
struct QParaFmt { unsigned mask; ParaFmt pf; };    /* PM_ mask */
struct QStyle { int k; Style s; };
struct QCharFmt { unsigned mask; CharFmt cf; };
struct QTabs { i16 pos[MAX_TABS]; u8 kind[MAX_TABS], lead[MAX_TABS]; };      /* TAB_, LEAD_ */
struct QFind { const char *what, *with; unsigned flags; unsigned long count; int found; };   /* UTF-8; FIND_ flags */

#endif
