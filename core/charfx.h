/*
 * charfx.h - WP9 and WP10's core helpers (docs/wordcraft-gap.md): run properties kept verbatim,
 * enclosed characters' field codes, the numbering formats WP10 adds, and Sort Text.
 * This file belongs to WP9/WP10 (helper "charpara").
 */
#ifndef QUILL_CHARFX_H
#define QUILL_CHARFX_H

#include "doc.h"
#include "xml.h"

/* ---- run properties Quill doesn't model but keeps (CharFmt.rx): the exact XML of a run's w14 text
   effects (w14:glow, textOutline, ligatures...) and w:effect, written back after the properties
   Quill writes itself. The texts live in one table for the whole program (so runs copied between
   documents keep them) and are only ever added to. rx_add: the number for that text (the same
   text gives the same number), 0 for an empty one or when out of room; rx_text: a number's text
   ("" for 0 or a bad number) */
u16  rx_add(const char *xml, size_t n);
const char *rx_text(u16 rx);
/* rx's text with every element named name (with its prefix, "w14:ligatures") taken out, and add
   (if not NULL or empty) appended: the number of the result (0: nothing left) */
u16  rx_edit(u16 rx, const char *name, const char *add);
/* (parity 2026-12-30) Word's "Kerning for fonts" (w:kern w:val, kept in rx): from what size on
   (half-points) the run's letters are kerned, 0 never; and whether f's are (its size that or more) */
int  rx_kern(u16 rx);
int  cf_kerned(const CharFmt *f);
/* (parity 2026-12-30) the OpenType features rx asks for (w14:ligatures with standard ones, w14:numForm,
   w14:numSpacing, w14:stylisticSets): TYB_ bits, drawn by core/fonts.c's fonts_lig/fonts_onum where the font has them */
enum { TYB_LIGA = 1, TYB_ONUM = 2, TYB_LNUM = 4, TYB_TNUM = 8, TYB_PNUM = 16 };
#define TYB_SET(ty) (((ty) >> 8) & 31)       /* a stylistic set (w14:stylisticSets' first, 1-20), 0 none */
#define TYB_SUBST(ty) (((ty) & (TYB_ONUM | TYB_LNUM | TYB_TNUM | TYB_PNUM)) || TYB_SET(ty))
int  rx_ty(u16 rx);
#define CF_TY(f) ((f)->rx ? rx_ty((f)->rx) : 0)

/* rx with a typography setting Word 2010 keeps in w14 (TY_): standard ligatures or none, old-style or
   lining numbers; the number of the result */
enum { TY_LIG_STD, TY_LIG_NONE, TY_NUM_OLD, TY_NUM_LINING, TY_NUM_TABULAR, TY_NUM_PROP };
u16  rx_typography(u16 rx, int kind);

/* ---- enclosed characters, as Word stores them: a field eq \o\ac(SYMBOL,TEXT), with "\* enlarge"
   when the symbol is enlarged (else the text is shrunk). The symbols by EN_ (UTF-8) */
const char *enclose_symbol(int shape);
/* a field code: 1 if it is an enclosure, its shape (EN_), whether enlarged and its text (UTF-8, at
   most cap - 1 bytes) */
int  enclose_parse(const char *instr, int *shape, int *enlarge, char *text, size_t cap);
/* the field code for text enclosed so (out at least 64 + strlen(text) bytes) */
void enclose_code(char *out, size_t cap, int shape, int enlarge, const char *text);
/* text holds an enclosure symbol (a field code's run of it) */
int  wp9_symbol_run(const char *s, size_t n);
/* .docx: enclosed characters written as Word does (a field with no result, the symbol and the text
   in runs of their own: the symbol larger when enlarged, the text smaller when shrunk); rpr is the
   run's w:rPr for f (rl bytes). 0 if f has no enclosure (nothing written) */
int  wp9_write_enclosed(Buf *o, const CharFmt *f, const char *rpr, size_t rl, const char *s, u32 n);
/* a bullet's font that .docx should be told (not a symbol font whose bullets were mapped to Unicode) */
int  wp10_bullet_font(const char *font);

/* ---- WP10's special characters in the layout: an optional hyphen U+00AD (no room, shown as a
   hyphen only where a line breaks at it), a nonbreaking hyphen U+2011 (drawn and measured as '-').
   wp10_special: s[0..n) holds one; wp10_plain: s with optional hyphens left out and nonbreaking ones
   made '-', into out (n bytes is enough): its length */
int  wp10_special(const char *s, u32 n);
u32  wp10_plain(const char *s, u32 n, char *out);
/* WP9: an enclosed box's width (fine units) for its text's w: room for the circle or square round
   the text (the text shrunk, or the symbol enlarged) */
i32  wp9_enclosed_w(i32 w, const CharFmt *f);

/* ---- list counters in the numbering formats beyond letters and roman numerals (WP10: NF_DECIMAL_ZERO 01, NF_ORDINAL 1st,
   NF_CARDINAL_TEXT One, NF_ORDINAL_TEXT First; parity 2026-12-30: the rest of ST_NumberFormat, NF_HEX to
   NF_DOLLAR_TEXT, those with no counting of their own (Vietnamese, Thai and Hindi counting, baht and
   dollar text) as decimal): out at least 24 bytes; 0 if fmt is decimal or none of them */
int  nf_counter(char *out, u32 n, int fmt);
/* a numbering format's .docx name (w:numFmt), and back (-1 if unknown) */
const char *nf_name(int fmt);
int  nf_from_name(const char *name);
/* and Word's binary code for it (.doc's LVLF.nfc, RTF's \\levelnfc; 255 none), and back */
int  nf_from_doc(int nfc);
int  nf_to_doc(int fmt);
/* OpenDocument's style:num-format for the formats LibreOffice writes too ("\u2460, \u2461, \u2462, ...":
   NULL for the rest), and back (-1 unknown) */
const char *nf_odf(int fmt);
int  nf_from_odf(const char *f);

/* ---- Sort Text (Home > Sort): paragraphs pa..pb sorted by up to three keys, each the whole
   paragraph (field 0) or its field-th field (fields separated by sep: '\t', ',' or another
   character), compared as text, numbers or dates, ascending or descending. header: the first
   paragraph stays where it is. casesens: capitals before small letters (else case is ignored).
   Equal ones keep their order. One undo step; 0 if nothing could be sorted (a table, one paragraph) */
enum { SORT_TEXT, SORT_NUMBER, SORT_DATE };
typedef struct { int field; int type; int desc; } SortKey;
typedef struct { SortKey key[3]; int nkeys; char sep; int header; int casesens; } SortOpt;
int  doc_sort_text(Doc *d, u32 pa, u32 pb, const SortOpt *o);
/* what a sort compares (for tests): a number field's value (thousandths), a date's day number
   (0: none) */
long sort_number(const char *s, u32 n, int *found);
long sort_date(const char *s, u32 n);

/* ---- WP9's run properties in .docx (docx_charfx.c), for core/docx.c's parse_rpr and w_rpr.
   wp9_read_rpr: a start tag inside w:rPr: 1 if it was WP9's (the caller skips the element), 2 if
   it was and has been read to its end (kept verbatim), 0 if not (w:u: its colour is taken, the
   caller reads the rest). wp9_rpr_diff: the CM_ bits of WP9's in which f differs from base.
   wp9_write_rpr: part 0 the effects (after w:dstrike), 1 shading (after w:bdr), 2 the kept ones
   (last). wp9_ulcolor_attr: w:u's colour attribute */
int  wp9_read_rpr(Xml *x, unsigned *set, CharFmt *cf);
unsigned wp9_rpr_diff(const CharFmt *f, const CharFmt *base);
void wp9_write_rpr(Buf *b, const CharFmt *f, const CharFmt *base, unsigned diff, int full, int part);
void wp9_ulcolor_attr(Buf *b, const CharFmt *f);

/* (WordCraft #8207) text from another program (Paste Special's RTF and HTML) made readable where it
   lands, before it is pasted at `at` in dst: a run whose colour has a contrast under 1.8 with what is
   behind it (its highlight or shading, its paragraph's or cell's fill, else the destination
   paragraph's or cell's, else the page colour, white) goes back to automatic, as does an underline
   colour; when src has a dark fill anywhere (dark-mode text), greys and other near-neutral colours on
   the destination's background need 3.0. Colours chosen on purpose (saturated, or readable) stay.
   Returns how many runs were changed */
int doc_paste_contrast(const Doc *dst, Pos at, Doc *src);

#endif
