/*
 * edcmd.h - editing commands a front end runs on a document and its selection: insert a table or a
 * picture, change a table's rows and columns, breaks and sections, footnotes, fields and text. The
 * Amiga's page view (amiga/view.c, MUIM_Quill_Command) does each of these inline with its own idea
 * of the selection; the classic Mac's front end (mac/) needed the same document work, so it is here
 * once, portable and tested natively (tests/test_wpmac.c), each command one undo step. A front end
 * keeps its selection as an ESel and draws the document again when a command says it changed it.
 */
#ifndef QUILL_EDCMD_H
#define QUILL_EDCMD_H

#include "doc.h"

/* the selection: from anchor to caret (equal: just the caret) */
typedef struct { Pos anchor, caret; } ESel;
Pos  es_lo(const ESel *s);
Pos  es_hi(const ESel *s);

/* the width text has where paragraph pi is: its cell's, or the page's between the margins, less the
   paragraph's indents (at least half an inch) */
i32  ec_text_width(Doc *d, u32 pi);
/* text (UTF-8, '\n' a new paragraph) in place of the selection; the caret after it */
int  ec_text(Doc *d, ESel *s, const char *text);
/* a table of rows x cols at the caret (in place of the selection), as wide as the room there; the
   caret in its first cell */
int  ec_table(Doc *d, ESel *s, int rows, int cols);
/* the caret's table changed (ET_): rows and columns put in or taken out, the selected cells of a row
   merged, a merged cell split, the whole table deleted. 0 if the caret is not in a table or it can't be */
enum { ET_ROW_ABOVE, ET_ROW_BELOW, ET_COL_LEFT, ET_COL_RIGHT, ET_DEL_ROW, ET_DEL_COL, ET_DEL_TABLE, ET_MERGE, ET_SPLIT };
int  ec_table_op(Doc *d, ESel *s, int op);
/* a page break (column: a column break) at the caret: a new paragraph that starts a page or column */
int  ec_break(Doc *d, ESel *s, int column);
/* a section break at the caret: the paragraph before it ends a section like the one it is in, and the
   next section starts as start says (SB_NEXT a new page, SB_CONT on the same page, SB_EVEN, SB_ODD) */
int  ec_section(Doc *d, ESel *s, int start);
/* a picture (PNG or JPEG data, which the document takes) at the caret, no wider than the column:
   its Doc.images index, or -1 if it isn't a picture Quill reads (the data is freed then) */
int  ec_picture(Doc *d, ESel *s, u8 *data, u32 len);
/* a footnote (end: an endnote) at the caret, its text one paragraph of text (UTF-8): its index or -1 */
int  ec_note(Doc *d, ESel *s, int end, const char *text);
/* a field (its code, "DATE \@ \"d MMMM yyyy\"", "PAGE") at the caret, worked out now */
int  ec_field(Doc *d, ESel *s, const char *code);

/* Layout: the whole document's page (Word's Page Setup for the whole document): size and margins,
   twips; sections set up like the document follow it. 1 if anything changed (not in the undo
   history, as on the Amiga) */
int  ec_page_setup(Doc *d, i32 width, i32 height, i32 top, i32 bottom, i32 left, i32 right);
/* the same for the caret's section alone (its own page setup from now on: one undo step); the last
   section's page setup is the document's (ec_page_setup). 0 if nothing changed or the margins don't fit */
int  ec_sect_page_setup(Doc *d, ESel *s, i32 width, i32 height, i32 top, i32 bottom, i32 left, i32 right);
/* the caret's section in cols columns (1 to 3), one undo step; 0 in a table's section */
int  ec_columns(Doc *d, ESel *s, int cols);
/* line numbers (LN_) in every section, one undo step */
int  ec_line_numbers(Doc *d, ESel *s, int ln);
/* the selected paragraphs' PM_ fields in mask set from pf (indents, spacing...), one undo step */
int  ec_para(Doc *d, ESel *s, unsigned mask, const ParaFmt *pf);

/* Find and Replace (FIND_ flags): the next match after the selection (FIND_BACK: before it),
   wrapping round, selected; ec_replace: the selection, if it is a match, becomes with, then the next
   match is selected (1 if either happened); ec_replace_all: every match, one undo step, how many */
int  ec_find(Doc *d, ESel *s, const char *what, unsigned flags);
int  ec_replace(Doc *d, ESel *s, const char *what, const char *with, unsigned flags);
u32  ec_replace_all(Doc *d, ESel *s, const char *what, const char *with, unsigned flags);

/* References: a table of contents at the caret, or the one there is brought up to date (L: d laid
   out in pages), one undo step; the next footnote or endnote reference after the caret, wrapping
   round (the caret put before it); a caption below the caret's paragraph or table (label 0 Figure,
   1 Table, 2 Equation, then the document's own) with text after its number; the selection made a
   bookmark (a word at least: an empty selection takes the word at the caret); a cross-reference to
   a bookmark (a REF field showing the bookmark's text) */
struct Layout;
int  ec_toc(Doc *d, struct Layout *L, ESel *s);
int  ec_next_note(Doc *d, ESel *s);
int  ec_caption(Doc *d, ESel *s, int label, const char *text);
int  ec_bookmark(Doc *d, ESel *s, const char *name);
int  ec_xref(Doc *d, ESel *s, const char *bookmark);

/* Review. Comments: one on the selection (or the word at the caret, else the caret) with text, by
   author at date (W3C time, "" none), one undo step: its index or -1; the next (dir > 0) or previous
   comment, its range selected, wrapping round: its index or -1; the comment at the selection taken
   out. Tracked changes: the next or previous one selected; the change at the caret (or selected, or
   the next one) accepted or rejected (all: every change), then the next one selected; deleting a..b
   marked as rid's deletion when rid >= 0 (else deleted), and the format new text takes when rid's
   insertions are tracked */
int  ec_comment(Doc *d, ESel *s, const char *text, const char *author, const char *date);
int  ec_comment_next(Doc *d, ESel *s, int dir);
int  ec_comment_delete(Doc *d, ESel *s);
int  ec_change_next(Doc *d, ESel *s, int dir);
int  ec_resolve(Doc *d, ESel *s, int accept, int all);
int  ec_delete(Doc *d, Pos a, Pos b, int rid);
void ec_track_fmt(CharFmt *f, int rid);
/* the time now as Word writes a change's or comment's date ("2026-11-19T10:00:00Z"; 21 bytes) */
void ec_now(char *out);

/* measurements as people type them: EU_ units; "1.25", "1,25" (a comma for the point), "-0.5"; at
   most two decimals. ec_measure: 1 and *tw, or 0 if it isn't a number */
enum { EU_INCH, EU_CM, EU_PT };
int  ec_measure(const char *s, int unit, i32 *tw);
/* tw in the unit, two decimals at most, trailing zeros left out ("1.25", "2", "-0.5") */
void ec_measure_text(i32 tw, int unit, char *out, int cap);

#endif
