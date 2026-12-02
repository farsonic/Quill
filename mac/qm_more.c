/*
 * mac/qm_more.c - Octavo on the classic Mac OS: the rest of the Amiga's ribbon. GPL-2.0-only, as Quill.
 *
 * Until December 2026 the Mac had the commands of the Amiga's ribbon that qm_main.c and qm_cmds.c
 * carry (81 of 268). These are the others people use most, each a menu item, with a dialog where it
 * needs one (mac/qm_dialog.c), the work done by the core as the Amiga's own windows do it:
 *
 *   Format    Styles... (any of the document's styles), New Style..., Update Style to Match, Delete
 *             Style...; the Design tab: Theme, Style Set, Colours, Fonts, Paragraph Spacing (submenus),
 *             Watermark..., Page Colour, Page Borders
 *   Insert    Header..., Footer..., Text Box, Shape, Chart, Equation...
 *   Layout    Table: Sort..., Formula..., All Borders, No Borders, Shading..., Table Style..., Repeat as
 *             Header Row, Convert Text to Table, Convert Table to Text, Split Table
 *   References  Insert Citation..., Bibliography, Mark Entry..., Insert Index, Table of Figures, Mark
 *             Citation..., Table of Authorities, Update Tables
 *   Review    Thesaurus..., Compare..., Restrict Editing...
 *   File      Mail Merge: Select Recipients..., Insert Merge Field..., Preview Results, Merge to New
 *             Document
 *
 * qx_state, qx_command and qx_label answer for these as qc_ does for qm_cmds.c's; the qx_menu_*
 * functions add the items to the menus qm_main.c and qm_cmds.c build.
 */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "mui/mm.h"
#include "quill_mac.h"
#include "qm_mac.h"
#include "qm_dialog.h"
#include "../core/edcmd.h"
#include "../core/table.h"
#include "../core/tstyle.h"
#include "../core/thesaurus.h"
#include "../core/protect.h"
#include "../core/compare.h"
#include "../core/refs.h"
#include "../core/cite.h"
#include "../core/merge.h"
#include "../core/math.h"
#include "../core/chart.h"
#include "../core/chartedit.h"
#include "../core/docx.h"
#include "../core/hyph.h"
#include "../core/review.h"
int qc_insert_text(ESel *s, const char *text);   /* qm_cmds.c (quill_mac.h, after edcmd.h) */

/* ---- names, in the Amiga's words (their translations are its) ---- */
static const char *const theme_names[TH_N] = { "Quill", "Amiga", "Workbench", "Boing", "Kickstart", "Paper", "Lagoon", "Velvet" };
static const char *const styleset_names[SS_N] = { "Quill", "Modern", "Classic", "Elegant", "Simple", "Bold" };
static const char *const colorset_names[CS_N] = { "Quill", "Blue", "Blue Green", "Green", "Orange", "Red", "Violet", "Grey" };
static const char *const tfont_names[TF_N] = { "Times New Roman / Arial", "Calibri / Cambria", "Calibri", "Cambria / Calibri", "Arial", "Times New Roman" };
static const char *const spacing_names[PS_N] = { "No Paragraph Space", "Compact", "Tight", "Open", "Relaxed", "Double" };
#define NPAGECOL 8
static const char *const pagecol_names[NPAGECOL] = { "No Colour", "Light Grey", "Cream", "Light Blue", "Light Green", "Light Yellow", "Light Pink", "Lavender" };
static const u32 pagecol_vals[NPAGECOL] = { 0, 0xF2F2F2, 0xFFF8E7, 0xDEEAF6, 0xE2EFD9, 0xFFF2CC, 0xFBE4D5, 0xE8E0F0 };
#define NPBORDER 4
static const char *const pborder_names[NPBORDER] = { "No Border", "Box", "Double", "Thick" };
static const u8 pborder_kinds[NPBORDER] = { PB_NONE, PB_SINGLE, PB_DOUBLE, PB_THICK };
#define NSHAPES 10
static const char *const shape_names[NSHAPES] = { "Rectangle", "Rounded Rectangle", "Oval", "Line", "Arrow", "Triangle", "Diamond", "Star", "Heart", "Callout" };
static const int shape_kinds[NSHAPES] = { SH_RECT, SH_ROUNDRECT, SH_ELLIPSE, SH_LINE, SH_ARROW, SH_TRIANGLE, SH_DIAMOND, SH_STAR, SH_HEART, SH_CALLOUT };
#define NCHARTS 4
static const char *const chart_names[NCHARTS] = { "Column", "Bar", "Line", "Pie" };
static const int chart_kinds[NCHARTS] = { CK_COL, CK_BAR, CK_LINE, CK_PIE };
#define NSHADES 7
static const char *const shade_names[NSHADES] = { "No Colour", "Light Grey", "Grey", "Light Blue", "Light Green", "Light Yellow", "Light Pink" };
static const u32 shade_vals[NSHADES] = { COLOR_AUTO, 0xF2F2F2, 0xD9D9D9, 0xDEEAF6, 0xE2EFD9, 0xFFF2CC, 0xFBE4D5 };

/* ---- the selection, to the core and back (as qm_cmds.c) ---- */

static ESel sel_now(void)
{
	ESel s;
	s.anchor = qd.anchor;
	s.caret = qd.caret;
	return s;
}

static void done(const ESel *s, int ok)
{
	if (!ok) {
		SysBeep(1);
		return;
	}
	qd.anchor = pos_clamp(qd.doc, s->anchor);
	qd.caret = pos_clamp(qd.doc, s->caret);
	qm_typing_reset();
	qv_changed(qm_view(), 1);
}

/* a change made to the document's own settings (not through an editing function): laid out afresh */
static void settings_changed(void)
{
	qd.doc->dirty = 1;
	qd.doc->ver++;
	if (qd.lay)
		lay_free(qd.lay);
	qd.lay = lay_new(qd.doc, qd.fonts);
	qv_changed(qm_view(), 0);
}

static int in_table_now(void)
{
	return qd.doc && in_table(&qd.doc->p[qd.caret.para]->pf);
}

static void to_utf8(const char *mac, char *out, int cap)
{
	int n = 0;
	for (; *mac && n + 4 < cap; mac++)
		n += macroman_to_utf8((unsigned char)*mac, out + n);
	out[n] = 0;
}

static Pos sel_lo(void) { return pos_cmp(qd.anchor, qd.caret) < 0 ? qd.anchor : qd.caret; }
static Pos sel_hi(void) { return pos_cmp(qd.anchor, qd.caret) < 0 ? qd.caret : qd.anchor; }

/* the selected text (or the word at the caret, which *a..*b then are), UTF-8; 0 if none. A letter is
   ASCII's, or a character from U+00C0 to U+1FFF (Latin, Greek, Cyrillic...): not an object's reference
   (U+F0000 on) or a field's mark (U+E000 on) */
static int letter_at(const char *t, u32 off, u32 len, u32 *n)
{
	unsigned char c = (unsigned char)t[off];
	u32 cp;
	*n = 1;
	if (c < 0x80)
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '\'' || c == '-';
	if ((c & 0xE0) == 0xC0 && off + 1 < len) {
		*n = 2;
		cp = (u32)(c & 0x1F) << 6 | ((unsigned char)t[off + 1] & 0x3F);
	} else if ((c & 0xF0) == 0xE0 && off + 2 < len) {
		*n = 3;
		cp = (u32)(c & 0x0F) << 12 | (u32)((unsigned char)t[off + 1] & 0x3F) << 6 | ((unsigned char)t[off + 2] & 0x3F);
	} else {
		*n = (c & 0xF8) == 0xF0 ? 4 : 1;
		return 0;
	}
	return cp >= 0xC0 && cp < 0x2000 && cp != 0xD7 && cp != 0xF7;
}
/* the start of the character before off */
static u32 char_before(const char *t, u32 off)
{
	do
		off--;
	while (off > 0 && ((unsigned char)t[off] & 0xC0) == 0x80);
	return off;
}
static int word_here(Pos *a, Pos *b, char *out, int cap)
{
	Para *p;
	u32 n, k;
	*a = sel_lo();
	*b = sel_hi();
	if (pos_cmp(*a, *b) == 0) {
		p = qd.doc->p[a->para];
		while (a->off > 0 && letter_at(p->t, k = char_before(p->t, a->off), p->len, &n))
			a->off = k;
		while (b->off < p->len && letter_at(p->t, b->off, p->len, &n))
			b->off += n;
	}
	if (a->para != b->para || b->off <= a->off)
		return 0;
	p = qd.doc->p[a->para];
	n = b->off - a->off;
	if ((int)n >= cap)
		n = (u32)cap - 1;
	memcpy(out, p->t + a->off, n);
	out[n] = 0;
	return 1;
}

/* ---- a choice from a list: radio buttons, ten to a page, Next and Previous between pages ---- */

#define PICK_PAGE 10
/* names Mac Roman when raw, else English through tr(); returns the index chosen, -1 cancelled */
static int pick(const char *title, const char *const *names, int n, int cur, const char *button, int raw)
{
	DItem it[2 + PICK_PAGE + 4];
	int page = cur > 0 ? cur / PICK_PAGE : 0, choice = cur >= 0 ? cur : 0;
	for (;;) {
		int k, m = 0, first = page * PICK_PAGE, cnt = n - first > PICK_PAGE ? PICK_PAGE : n - first, y, r;
		int b_ok, b_cancel, b_next = -1, b_prev = -1;
		memset(it, 0, sizeof it);
		it[m].kind = DI_TEXT; it[m].x = 13; it[m].y = 13; it[m].w = 300; it[m++].label = title;
		for (k = 0; k < cnt; k++) {
			it[m].kind = DI_RADIO; it[m].x = 20; it[m].y = 39 + 18 * k; it[m].w = 293;
			it[m].label = names[first + k]; it[m].raw = (unsigned char)raw; it[m].value = &choice; it[m++].ord = first + k;
		}
		y = 39 + 18 * (cnt > 0 ? cnt : 1) + 14;
		it[m].kind = DI_BUTTON; it[m].x = 243; it[m].y = y; it[m].w = 70; it[m].label = button; b_ok = m++;
		it[m].kind = DI_BUTTON; it[m].x = 161; it[m].y = y; it[m].w = 70; it[m].label = "_Cancel"; b_cancel = m++;
		if (n > PICK_PAGE) {
			it[m].kind = DI_BUTTON; it[m].x = 13; it[m].y = y; it[m].w = 30; it[m].label = "<"; it[m].raw = 1;
			it[m].off = (unsigned char)(page == 0); b_prev = m++;
			it[m].kind = DI_BUTTON; it[m].x = 51; it[m].y = y; it[m].w = 30; it[m].label = ">"; it[m].raw = 1;
			it[m].off = (unsigned char)(first + PICK_PAGE >= n); b_next = m++;
		}
		if (choice < first || choice >= first + cnt)
			choice = first;
		r = qdlg_run(326, y + 33, it, m, b_ok, b_cancel);
		if (r == b_ok)
			return choice;
		if (r == b_next) { page++; continue; }
		if (r == b_prev) { page--; continue; }
		return -1;
	}
}

/* one line of text asked for (prompt, the button's words); 0 if cancelled */
static int ask_text(const char *prompt, const char *button, char *mac, int cap)
{
	DItem it[] = {
		{ DI_TEXT, 0, 0, 13, 13, 334, prompt },
		{ DI_EDIT, 0, 0, 16, 40, 328, NULL, mac, cap },
		{ DI_BUTTON, 0, 0, 277, 75, 70, button },
		{ DI_BUTTON, 0, 0, 195, 75, 70, "_Cancel" },
	};
	return qdlg_run(360, 108, it, 4, 2, 3) == 2;
}

/* ---- Format: styles ---- */

static int style_list(int *idx, char names[][48], int max)
{
	int k, n = 0;
	for (k = 0; k < qd.doc->nstyles && n < max; k++) {
		const Style *s = &qd.doc->styles[k];
		if (s->type != ST_PARA || !s->name[0])
			continue;
		idx[n] = k;
		utf8_to_macroman(s->name, names[n], 48);
		if (names[n][0] >= 'a' && names[n][0] <= 'z')
			names[n][0] = (char)(names[n][0] - 'a' + 'A');      /* ("heading 1" as Word shows it) */
		n++;
	}
	return n;
}

#define MAXSTY 120
static int sty_idx[MAXSTY];
static char sty_names[MAXSTY][48];
static const char *sty_ptr[MAXSTY];

/* Format > Styles...: one of the document's paragraph styles for the selected paragraphs; or deleted */
static void styles(int del)
{
	int n = style_list(sty_idx, sty_names, MAXSTY), k, cur = 0, r;
	u32 a, b;
	for (k = 0; k < n; k++) {
		sty_ptr[k] = sty_names[k];
		if (sty_idx[k] == qd.doc->p[qd.caret.para]->pf.style)
			cur = k;
	}
	if ((r = pick(del ? "Delete Style" : "Styles", sty_ptr, n, cur, del ? "Delete" : "Apply", 1)) < 0)
		return;
	if (del) {
		if (!doc_delete_style(qd.doc, sty_idx[r])) {
			qm_alert(QA_STOP, "The style %s can't be deleted.", sty_names[r]);
			return;
		}
		settings_changed();
		return;
	}
	a = sel_lo().para;
	b = sel_hi().para;
	if (doc_apply_style(qd.doc, a, b, sty_idx[r])) {
		qm_typing_reset();
		qv_changed(qm_view(), 0);
	}
}

/* Format > New Style...: a paragraph style from the caret's formatting, given to its paragraph */
static void new_style(void)
{
	char mac[48], u[150];
	Style s;
	int based = qd.doc->p[qd.caret.para]->pf.style, k;
	mac[0] = 0;
	if (!ask_text("Name of the new style (from the paragraph's formatting):", "OK", mac, sizeof mac) || !mac[0])
		return;
	to_utf8(mac, u, sizeof u);
	if (doc_style_by_name(qd.doc, u) >= 0) {
		qm_alert(QA_STOP, "There is a style called %s already.", mac);
		return;
	}
	memset(&s, 0, sizeof s);
	doc_style_from(qd.doc, qd.caret, based, &s);
	strncpy(s.name, u, sizeof s.name - 1);
	s.type = ST_PARA;
	s.based = (u8)(based >= 0 && based < qd.doc->nstyles ? based : NO_STYLE);
	s.quick = 1;
	if ((k = doc_set_style(qd.doc, -1, &s)) < 0) {
		SysBeep(1);
		return;
	}
	doc_apply_style(qd.doc, sel_lo().para, sel_hi().para, k);
	qv_changed(qm_view(), 0);
}

/* Format > Update Style to Match: the caret's paragraph style takes its formatting (Word's Update to
   Match Selection) */
static void update_style(void)
{
	int k = qd.doc->p[qd.caret.para]->pf.style;
	Style s;
	if (k < 0 || k >= qd.doc->nstyles)
		return;
	s = qd.doc->styles[k];
	doc_style_from(qd.doc, qd.caret, s.based == NO_STYLE ? -1 : s.based, &s);
	strncpy(s.name, qd.doc->styles[k].name, sizeof s.name - 1);
	strncpy(s.id, qd.doc->styles[k].id, sizeof s.id - 1);
	if (doc_set_style(qd.doc, k, &s) < 0)
		SysBeep(1);
	else
		qv_changed(qm_view(), 0);
}

/* Format > Watermark...: words across each page (Word's text watermark), or none */
static void watermark(void)
{
	char mac[64];
	int diag = !qd.doc->wm.horizontal;
	DItem it[] = {
		{ DI_TEXT, 0, 0, 13, 13, 294, "Watermark" },
		{ DI_TEXT, 0, 0, 13, 41, 60, "Text:" },
		{ DI_EDIT, 0, 0, 80, 41, 224, NULL, mac, sizeof mac },
		{ DI_RADIO, 0, 0, 80, 69, 224, "Diagonal", NULL, 0, &diag, 1 },
		{ DI_RADIO, 0, 0, 80, 87, 224, "Horizontal", NULL, 0, &diag, 0 },
		{ DI_BUTTON, 0, 0, 237, 120, 70, "OK" },
		{ DI_BUTTON, 0, 0, 155, 120, 70, "_Cancel" },
		{ DI_BUTTON, 0, 0, 13, 120, 90, "Remove" },
	};
	int r;
	utf8_to_macroman(qd.doc->wm.text[0] ? qd.doc->wm.text : tr("CONFIDENTIAL"), mac, sizeof mac);
	r = qdlg_run(320, 153, it, 8, 5, 6);
	if (r == 7)
		mac[0] = 0;
	else if (r != 5)
		return;
	to_utf8(mac, qd.doc->wm.text, sizeof qd.doc->wm.text);
	free(qd.doc->wm.pic);
	qd.doc->wm.pic = NULL;
	qd.doc->wm.piclen = 0;
	qd.doc->wm.color = 0xC0C0C0;
	qd.doc->wm.horizontal = (u8)!diag;
	qd.doc->wm.font[0] = 0;
	settings_changed();
}

/* ---- Insert: headers and footers, objects ---- */

/* the caret's section's default header or footer */
static Story *caret_hf(int footer)
{
	u32 pg = 0;
	i32 x, y, h;
	int w, sect = 0;
	if (qd.lay && qd.lay->npages) {
		lay_caret(qd.lay, qd.caret, &pg, &x, &y, &h);
		lay_page_hf(qd.lay, pg, &w, &sect);
	}
	if (sect && !qd.doc->sects[sect - 1].hf)
		sect = 0;
	return sect ? &qd.doc->sects[sect - 1].hf[(footer ? HF_N : 0) + HF_DEFAULT] : footer ? &qd.doc->ftr[HF_DEFAULT] : &qd.doc->hdr[HF_DEFAULT];
}

/* Insert > Header... and Footer...: its text (one line; {page} and {pages} for the page numbers) and
   alignment; empty text: none */
static void header_footer(int footer)
{
	Story *st = caret_hf(footer);
	char mac[200], u[600], *t;
	int align = 0, k;
	DItem it[] = {
		{ DI_TEXT, 0, 0, 13, 13, 334, footer ? "Footer" : "Header" },
		{ DI_EDIT, 0, 0, 16, 40, 328, NULL, mac, sizeof mac },
		{ DI_TEXT, 0, 2, 13, 66, 334, "{page} and {pages} are the page number and the number of pages." },
		{ DI_RADIO, 0, 0, 20, 102, 100, "Left", NULL, 0, &align, 0 },
		{ DI_RADIO, 0, 0, 125, 102, 100, "Centre", NULL, 0, &align, 1 },
		{ DI_RADIO, 0, 0, 230, 102, 100, "Right", NULL, 0, &align, 2 },
		{ DI_BUTTON, 0, 0, 277, 135, 70, "OK" },
		{ DI_BUTTON, 0, 0, 195, 135, 70, "_Cancel" },
	};
	it[2].lines = 2;
	mac[0] = 0;
	if (st->np && (t = story_text(st))) {
		utf8_to_macroman(t, mac, sizeof mac);
		free(t);
		align = st->p[0]->pf.align == AL_CENTER ? 1 : st->p[0]->pf.align == AL_RIGHT ? 2 : 0;
	}
	if (qdlg_run(360, 168, it, 8, 6, 7) != 6)
		return;
	to_utf8(mac, u, sizeof u);
	k = doc_style(qd.doc, footer ? "Footer" : "Header");
	if (!story_set_text(qd.doc, st, u, k < 0 ? 0 : k, align == 1 ? AL_CENTER : align == 2 ? AL_RIGHT : AL_LEFT)) {
		SysBeep(1);
		return;
	}
	settings_changed();
}

/* an object (Doc.images[k]) put in at the caret, not wider than the column */
static void put_object(int k)
{
	ESel s = sel_now();
	char ref[8];
	Image *im;
	i32 w;
	if (k < 0) {
		SysBeep(1);
		return;
	}
	im = &qd.doc->images[k];
	w = ec_text_width(qd.doc, sel_lo().para);
	if (im->cx > w) {
		im->cy = (i32)((long)im->cy * w / im->cx);
		im->cx = w;
	}
	pic_utf8(ref, k);
	done(&s, qc_insert_text(&s, ref));
}

/* Insert > Text Box: a box 2 by 1 inches in front of the text, with words to type over */
static void text_box(void)
{
	char mac[200], u[600];
	int k, st;
	strcpy(mac, "");
	if (!ask_text("Text of the text box:", "Insert", mac, sizeof mac))
		return;
	to_utf8(mac[0] ? mac : " ", u, sizeof u);
	if ((k = doc_add_shape(qd.doc, -1, 2880, 1440)) < 0) {
		SysBeep(1);
		return;
	}
	st = doc_style(qd.doc, "Normal");
	if (qd.doc->images[k].text)
		story_set_text(qd.doc, qd.doc->images[k].text, u, st < 0 ? 0 : st, AL_LEFT);
	put_object(k);
}

/* Insert > Chart: Word's sample of the kind, 6 by 3.5 inches */
static void chart(int kind)
{
	Chart *c = chart_sample(kind);
	ObjPack *pk = c ? chart_pack_make(c, NULL) : NULL;
	chart_free(c);
	put_object(pk ? doc_add_graphic(qd.doc, pk, OBJ_CHART, 8640, 5040) : -1);
}

/* Insert > Equation...: typed in Word's linear format (a/b, x^2, \sqrt(x), \alpha...: math_from_linear) */
static void equation(void)
{
	static char mac[200] = "";
	char u[600];
	MathEq *e;
	Pos at;
	if (!ask_text("Equation (linear format, as Word's: a/b, x^2, (a+b)/c):", "Insert", mac, sizeof mac) || !mac[0])
		return;
	to_utf8(mac, u, sizeof u);
	if (!(e = math_from_linear(u, 0))) {
		SysBeep(1);
		return;
	}
	at = sel_hi();
	qd.anchor = qd.caret = at;
	if (doc_insert_math(qd.doc, &at, e, qm_typing_fmt()) < 0) {
		SysBeep(1);
		return;
	}
	qd.anchor = qd.caret = at;
	qv_changed(qm_view(), 1);
}

/* ---- Layout > Table ---- */

static void table_sort(void)
{
	char col[8];
	int down = 0, num = 0, head = 1, c;
	DItem it[] = {
		{ DI_TEXT, 0, 0, 13, 13, 274, "Sort" },
		{ DI_TEXT, 0, 0, 13, 41, 110, "By column:" },
		{ DI_EDIT, 0, 0, 130, 41, 40, NULL, col, sizeof col },
		{ DI_RADIO, 0, 0, 130, 67, 150, "Ascending", NULL, 0, &down, 0 },
		{ DI_RADIO, 0, 0, 130, 85, 150, "Descending", NULL, 0, &down, 1 },
		{ DI_CHECK, 0, 0, 13, 111, 274, "As numbers", NULL, 0, &num },
		{ DI_CHECK, 0, 0, 13, 129, 274, "The first row is a heading", NULL, 0, &head },
		{ DI_BUTTON, 0, 0, 217, 162, 70, "Sort" },
		{ DI_BUTTON, 0, 0, 135, 162, 70, "_Cancel" },
	};
	strcpy(col, "1");
	if (qdlg_run(300, 195, it, 9, 7, 8) != 7)
		return;
	if (!qdlg_number(col, 1, MAX_COLS, &c)) {
		SysBeep(1);
		return;
	}
	{
		ESel s = sel_now();
		done(&s, tbl_sort(qd.doc, &s.caret, c - 1, down, num, head));
	}
}

/* Layout > Table > Formula...: Word's =SUM(ABOVE) and the like, its result typed into the cell */
static void table_formula(void)
{
	static char mac[100] = "=SUM(ABOVE)";
	char u[300], out[100];
	ESel s = sel_now();
	if (!ask_text("Formula:", "OK", mac, sizeof mac))
		return;
	to_utf8(mac, u, sizeof u);
	if (!tbl_formula(qd.doc, qd.caret, u, out, sizeof out)) {
		char m[100];
		utf8_to_macroman(out, m, sizeof m);
		qm_alert(QA_STOP, "%s", m);
		return;
	}
	done(&s, qc_insert_text(&s, out));
}

static void table_borders(int none)
{
	Pos a = sel_lo(), b = sel_hi();
	if (pos_cmp(a, b) == 0) {
		/* the whole table */
		a.para = tbl_first(qd.doc, qd.caret.para);
		a.off = 0;
		b.para = tbl_end(qd.doc, qd.caret.para) - 1;
		b.off = qd.doc->p[b.para]->len;
	}
	if (tbl_borders(qd.doc, a, b, none ? TB_NONE : TB_ALL, none ? PB_NONE : PB_SINGLE, 4, COLOR_AUTO))
		qv_changed(qm_view(), 0);
	else
		SysBeep(1);
}

static void table_shading(void)
{
	int r = pick("Shading", shade_names, NSHADES, 0, "OK", 0);
	Pos a = sel_lo(), b = sel_hi();
	if (r < 0)
		return;
	if (tbl_cell_format(qd.doc, a, b, TF_SHADE, shade_vals[r]))
		qv_changed(qm_view(), 0);
	else
		SysBeep(1);
}

#define MAXTS 64
static void table_style(void)
{
	static char names[MAXTS][48];
	static const char *ptr[MAXTS];
	int n = tstyle_builtin_count(), k, r, ts;
	if (n > MAXTS)
		n = MAXTS;
	for (k = 0; k < n; k++) {
		utf8_to_macroman(tstyle_builtin(k)->name, names[k], 48);
		ptr[k] = names[k];
	}
	if ((r = pick("Table Style", ptr, n, 0, "Apply", 1)) < 0)
		return;
	if ((ts = tstyle_use_builtin(qd.doc, r)) <= 0) {
		SysBeep(1);
		return;
	}
	{
		ESel s = sel_now();
		done(&s, tbl_apply_style(qd.doc, &s.caret, ts, LK_FIRSTROW | LK_FIRSTCOL | LK_NOVBAND));
	}
}

static void table_header_row(void)
{
	Pos a = qd.caret, b = qd.caret;
	const Para *p = qd.doc->p[qd.caret.para];
	u32 on = !(p->pf.cell.header);
	if (tbl_cell_format(qd.doc, a, b, TF_HEADER, on))
		qv_changed(qm_view(), 0);
	else
		SysBeep(1);
}

static void text_to_table(void)
{
	ESel s = sel_now();
	u32 pa = sel_lo().para, pb = sel_hi().para;
	done(&s, tbl_from_text(qd.doc, pa, pb, '\t', ec_text_width(qd.doc, pa), &s.caret));
}

/* ---- References: citations, the index, tables of figures and authorities ---- */

/* References > Insert Citation...: a new source (author, title, year) cited at the caret, or one the
   document has */
static void citation(void)
{
	CiteDoc *cd = cite_doc(qd.doc);
	CiteList *l = cd ? &cd->list : NULL;
	char au[100], ti[150], yr[12], u[450], tag[64];
	DItem it[] = {
		{ DI_TEXT, 0, 0, 13, 13, 334, "New Source" },
		{ DI_TEXT, 0, 0, 13, 41, 80, "Author:" },
		{ DI_EDIT, 0, 0, 100, 41, 244, NULL, au, sizeof au },
		{ DI_TEXT, 0, 0, 13, 69, 80, "Title:" },
		{ DI_EDIT, 0, 0, 100, 69, 244, NULL, ti, sizeof ti },
		{ DI_TEXT, 0, 0, 13, 97, 80, "Year:" },
		{ DI_EDIT, 0, 0, 100, 97, 60, NULL, yr, sizeof yr },
		{ DI_BUTTON, 0, 0, 277, 130, 70, "Insert" },
		{ DI_BUTTON, 0, 0, 195, 130, 70, "_Cancel" },
		{ DI_BUTTON, 0, 0, 13, 130, 110, "Sources..." },
	};
	Pos at;
	int r;
	if (!l) {
		SysBeep(1);
		return;
	}
	au[0] = ti[0] = yr[0] = 0;
	r = qdlg_run(360, 163, it, 10, 7, 8);
	if (r == 9) {
		/* one the document has already */
		static char names[MAXSTY][48];
		static const char *ptr[MAXSTY];
		int k, n = l->n < MAXSTY ? l->n : MAXSTY;
		if (!n) {
			qm_alert(QA_NOTE, "This document has no sources yet.", NULL);
			return;
		}
		for (k = 0; k < n; k++) {
			char a[200], t2[200];
			cite_names_text(&l->s[k], CITE_AUTHOR, a, sizeof a);
			snprintf(t2, sizeof t2, "%s: %s", a, cite_get(&l->s[k], CITE_TITLE));
			utf8_to_macroman(t2, names[k], 48);
			ptr[k] = names[k];
		}
		if ((r = pick("Sources", ptr, n, 0, "Insert", 1)) < 0)
			return;
		strncpy(tag, cite_get(&l->s[r], CITE_TAG), sizeof tag - 1);
		tag[sizeof tag - 1] = 0;
	} else if (r == 7) {
		CiteSource s;
		if (!au[0] && !ti[0])
			return;
		memset(&s, 0, sizeof s);
		cite_set(&s, CITE_TYPE, CITE_BOOK);
		to_utf8(ti, u, sizeof u);
		cite_set(&s, CITE_TITLE, u);
		to_utf8(yr, u, sizeof u);
		cite_set(&s, CITE_YEAR, u);
		to_utf8(au, u, sizeof u);
		cite_set_names(&s, CITE_AUTHOR, u, 0);
		cite_make_tag(l, &s, tag, sizeof tag);
		cite_set(&s, CITE_TAG, tag);
		{
			char g[48];
			cite_make_guid(g);
			cite_set(&s, CITE_GUID, g);
		}
		cite_add(l, &s);
		cite_source_free(&s);
		cite_sync(qd.doc);
	} else
		return;
	at = sel_hi();
	if (cite_insert(qd.doc, &at, tag, NULL, 0, NULL, 0) < 0) {
		SysBeep(1);
		return;
	}
	qd.anchor = qd.caret = at;
	qv_changed(qm_view(), 1);
}

static void bibliography(void)
{
	Pos at = sel_hi();
	if (cite_insert_bib(qd.doc, &at, 1) < 0) {
		SysBeep(1);
		return;
	}
	qd.anchor = qd.caret = at;
	qv_changed(qm_view(), 1);
}

/* a field put in after the selection (marks: XE, TA) */
static void mark_field(const char *code)
{
	ESel s;
	s.anchor = s.caret = sel_hi();
	done(&s, ec_field(qd.doc, &s, code));
}

/* "text" in a field's code: its quotes and backslashes doubled as Word's are */
static void quoted(const char *u, char *out, int cap)
{
	int n = 0;
	for (; *u && n + 3 < cap; u++) {
		if (*u == '"' || *u == '\\')
			out[n++] = '\\';
		out[n++] = *u;
	}
	out[n] = 0;
}

/* References > Mark Entry...: the selected words (or the word at the caret) in the index */
static void mark_index(void)
{
	char u[200], mac[100], q[220], code[300];
	Pos a, b;
	mac[0] = 0;
	if (word_here(&a, &b, u, sizeof u))
		utf8_to_macroman(u, mac, sizeof mac);
	if (!ask_text("Index entry:", "Mark", mac, sizeof mac) || !mac[0])
		return;
	to_utf8(mac, u, sizeof u);
	quoted(u, q, sizeof q);
	snprintf(code, sizeof code, " XE \"%s\" ", q);
	mark_field(code);
}

/* References > Mark Citation...: the selection as a citation for the table of authorities (cases) */
static void mark_toa(void)
{
	char u[200], mac[100], q[220], code[300];
	Pos a, b;
	mac[0] = 0;
	if (word_here(&a, &b, u, sizeof u))
		utf8_to_macroman(u, mac, sizeof mac);
	if (!ask_text("Citation (as the table of authorities lists it):", "Mark", mac, sizeof mac) || !mac[0])
		return;
	to_utf8(mac, u, sizeof u);
	quoted(u, q, sizeof q);
	snprintf(code, sizeof code, " TA \\l \"%s\" \\s \"%s\" \\c 1 ", q, q);
	mark_field(code);
}

/* a table (index, figures, authorities) put in at the caret, or the one there brought up to date */
static void put_block(int kind, const char *code)
{
	Pos st, en, c = sel_lo();
	/* (WordCraft #3670) not a second index beside one in a text box, header or footer */
	if (kind == BK_INDEX && refs_block_find(qd.doc, kind, 0, &st, &en) < 0 && refs_block_elsewhere(qd.doc, kind)) {
		qm_alert(QA_NOTE, "The document already has an index, in a text box, header or footer: update it there.", NULL);
		return;
	}
	doc_begin(qd.doc, c);
	if (refs_block_find(qd.doc, kind, 0, &st, &en) >= 0) {
		refs_block_update(qd.doc, st, NULL, qd.lay, 1);
		if (kind == BK_INDEX && refs_block_find(qd.doc, kind, 0, &st, &en) >= 0)
			refs_block_update(qd.doc, st, NULL, qd.lay, 1);
	} else if (refs_block_insert(qd.doc, &c, code, NULL, qd.lay, 1) < 0)
		SysBeep(1);
	else if (kind == BK_INDEX && refs_block_find(qd.doc, kind, 0, &st, &en) >= 0)
		refs_block_update(qd.doc, st, NULL, qd.lay, 1);
	doc_end(qd.doc, c);
	qd.anchor = qd.caret = pos_clamp(qd.doc, c);
	qv_changed(qm_view(), 1);
}

/* References > Update Tables: the contents, figures, index, authorities and citations brought up to date */
static void update_tables(void)
{
	Pos c = qd.caret;
	int n = 0, k;
	doc_begin(qd.doc, c);
	for (k = BK_TOC; k <= BK_TOA; k++)
		n += refs_update_kind(qd.doc, k, qd.lay);
	n += refs_update_kind(qd.doc, BK_INDEX, qd.lay);
	n += cite_update_all(qd.doc);
	doc_end(qd.doc, c);
	qd.anchor = qd.caret = pos_clamp(qd.doc, c);
	if (!n)
		SysBeep(1);
	qv_changed(qm_view(), 0);
}

/* ---- Review ---- */

static Thes *thes;
static int thes_tried;

/* Review > Thesaurus...: words meaning the same as the selected one (or the caret's), one put in its
   place. The thesaurus is dict:th_en.dat beside Octavo, as the Amiga's Dict/th_en.dat */
static void thesaurus(void)
{
	char u[100], mac[64], path[300];
	static char names[THES_MEANINGS * THES_TERMS][48];
	static const char *ptr[THES_MEANINGS * THES_TERMS];
	ThesResult r;
	Pos a, b;
	int n = 0, i, j, k;
	if (!thes && !thes_tried) {
		thes_tried = 1;
		qm_dict_path("th_en.dat", path, (int)sizeof path);
		set_watch_cursor(1);
		thes = thes_open(path);
		set_watch_cursor(0);
	}
	if (!thes) {
		qm_alert(QA_STOP, "The thesaurus (dict:th_en.dat beside Octavo) couldn't be read.", NULL);
		return;
	}
	if (!word_here(&a, &b, u, sizeof u)) {
		SysBeep(1);
		return;
	}
	memset(&r, 0, sizeof r);
	utf8_to_macroman(u, mac, sizeof mac);
	if (!thes_lookup(thes, u, (u32)strlen(u), &r) || !r.n) {
		thes_result_free(&r);
		qm_alert(QA_NOTE, "No words were found for %s.", mac);
		return;
	}
	for (i = 0; i < r.n; i++)
		for (j = 0; j < r.m[i].nterms && n < THES_MEANINGS * THES_TERMS; j++) {
			for (k = 0; k < n && strcmp(names[k], r.m[i].terms[j]); k++)
				;
			utf8_to_macroman(r.m[i].terms[j], names[n], 48);
			for (k = 0; k < n && strcmp(names[k], names[n]); k++)
				;
			if (k == n)
				ptr[n] = names[n], n++;
		}
	thes_result_free(&r);
	if ((k = pick(mac, ptr, n, 0, "Replace", 1)) < 0)
		return;
	{
		ESel s;
		char rep[150];
		s.anchor = a;
		s.caret = b;
		int ok;
		to_utf8(names[k], rep, sizeof rep);
		ok = qc_insert_text(&s, rep);
		done(&s, ok);
	}
}

/* Review > Compare...: another file's differences from this document as tracked changes, in a new window */
static void compare(void)
{
	char path[300], err[200];
	unsigned lost = 0;
	Doc *rev;
	CompareOpts o;
	int n;
	if (!qm_get_file(path, sizeof path))
		return;
	set_watch_cursor(1);
	rev = doc_load_file(path, &lost, err, sizeof err);
	if (!rev) {
		set_watch_cursor(0);
		qm_alert(QA_STOP, "%s couldn't be read.", path);
		return;
	}
	compare_defaults(&o);
	strncpy(o.author, qm_author(), sizeof o.author - 1);
	ec_now(o.date);
	n = doc_compare(qd.doc, rev, &o);
	set_watch_cursor(0);
	if (n < 0) {
		doc_free(rev);
		qm_alert(QA_STOP, "There is not enough memory to compare the documents.", NULL);
		return;
	}
	qm_open_doc(rev);
}

/* Review > Restrict Editing...: what others may do (nothing, comments, tracked changes, forms), with a
   password; or, when it is restricted, the password to stop */
static void restrict_editing(void)
{
	char pw[64], u[200];
	int kind = PR_READONLY;
	if (prot_enforced(qd.doc) != PR_NONE) {
		pw[0] = 0;
		if (!ask_text("Password to stop the restriction (empty if none):", "Stop", pw, sizeof pw))
			return;
		to_utf8(pw, u, sizeof u);
		{
			int r = prot_stop(qd.doc, u);
			if (r != PC_NOPASSWORD && r != PC_CORRECT) {
				qm_alert(QA_STOP, "The password is not right.", NULL);
				return;
			}
		}
		qd.doc->dirty = 1;
		qm_status();
		return;
	}
	{
		DItem it[] = {
			{ DI_TEXT, 0, 0, 13, 13, 314, "Restrict Editing" },
			{ DI_TEXT, 0, 0, 13, 39, 314, "Allow only:" },
			{ DI_RADIO, 0, 0, 20, 59, 300, "No changes (read only)", NULL, 0, &kind, PR_READONLY },
			{ DI_RADIO, 0, 0, 20, 77, 300, "Comments", NULL, 0, &kind, PR_COMMENTS },
			{ DI_RADIO, 0, 0, 20, 95, 300, "Tracked changes", NULL, 0, &kind, PR_TRACKED },
			{ DI_RADIO, 0, 0, 20, 113, 300, "Filling in forms", NULL, 0, &kind, PR_FORMS },
			{ DI_TEXT, 0, 0, 13, 141, 100, "Password:" },
			{ DI_EDIT, 0, 0, 120, 141, 204, NULL, pw, sizeof pw },
			{ DI_BUTTON, 0, 0, 227, 174, 100, "Start" },
			{ DI_BUTTON, 0, 0, 145, 174, 70, "_Cancel" },
		};
		pw[0] = 0;
		if (qdlg_run(340, 207, it, 10, 8, 9) != 8)
			return;
	}
	to_utf8(pw, u, sizeof u);
	prot_set_kind(qd.doc, kind, 0);
	if (!prot_start(qd.doc, u)) {
		SysBeep(1);
		return;
	}
	qd.doc->dirty = 1;
	qm_status();
}

/* ---- File > Mail Merge ---- */

static void recipients(void)
{
	char path[300], err[200];
	MergeData *m;
	MergeInfo *mi = merge_info(qd.doc);
	if (!mi || !qm_get_file(path, sizeof path))
		return;
	set_watch_cursor(1);
	m = md_load_file(path, err, sizeof err);
	set_watch_cursor(0);
	if (!m) {
		qm_alert(QA_STOP, "%s couldn't be read.", path);
		return;
	}
	merge_set_data(qd.doc, m);
	strncpy(mi->src, path, sizeof mi->src - 1);
	if (!mi->type)
		mi->type = MT_LETTERS;
	merge_apply_view(mi);
	qd.doc->dirty = 1;
	qm_status();
}

static void merge_field(void)
{
	MergeInfo *mi = merge_info(qd.doc);
	static char names[MAXSTY][48];
	static const char *ptr[MAXSTY];
	int n, k, r;
	char code[120], u[100];
	if (!mi || !mi->data) {
		qm_alert(QA_NOTE, "Choose the recipients first (Mail Merge > Select Recipients...).", NULL);
		return;
	}
	n = mi->data->ncols < MAXSTY ? mi->data->ncols : MAXSTY;
	for (k = 0; k < n; k++) {
		utf8_to_macroman(mi->data->cols[k], names[k], 48);
		ptr[k] = names[k];
	}
	if ((r = pick("Insert Merge Field", ptr, n, 0, "Insert", 1)) < 0)
		return;
	to_utf8(names[r], u, sizeof u);
	{
		int i;
		for (i = 0; u[i]; i++)
			if (u[i] == ' ')
				u[i] = '_';
	}
	snprintf(code, sizeof code, " MERGEFIELD %s ", u);
	{
		ESel s = sel_now();
		done(&s, ec_field(qd.doc, &s, code));
	}
}

static void merge_preview_toggle(void)
{
	MergeInfo *mi = merge_info(qd.doc);
	if (!mi || !mi->data) {
		SysBeep(1);
		return;
	}
	mi->viewmerged = !mi->viewmerged;
	merge_preview(qd.doc, mi->viewmerged);
	qv_changed(qm_view(), 0);
	qm_status();
}

static void merge_new(void)
{
	MergeInfo *mi = merge_info(qd.doc);
	Doc *out;
	int n = 0;
	if (!mi || !mi->data || !merge_count(mi)) {
		qm_alert(QA_NOTE, "Choose the recipients first (Mail Merge > Select Recipients...).", NULL);
		return;
	}
	set_watch_cursor(1);
	out = merge_build(qd.doc, 0, merge_count(mi) - 1, NULL, NULL, &n, NULL);
	set_watch_cursor(0);
	if (!out) {
		SysBeep(1);
		return;
	}
	qm_open_doc(out);
}

/* ---- the commands ---- */

unsigned qx_state(unsigned long id, int *mine)
{
	int tbl = in_table_now();
	*mine = 1;
	if (id >= ID_X_THEME0 && id < ID_X_THEME0 + TH_N) return QS_ENABLED;
	if (id >= ID_X_SSET0 && id < ID_X_SSET0 + SS_N) return QS_ENABLED;
	if (id >= ID_X_CSET0 && id < ID_X_CSET0 + CS_N) return QS_ENABLED;
	if (id >= ID_X_TFONT0 && id < ID_X_TFONT0 + TF_N) return QS_ENABLED;
	if (id >= ID_X_SPACE0 && id < ID_X_SPACE0 + PS_N) return QS_ENABLED;
	if (id >= ID_X_PAGECOL0 && id < ID_X_PAGECOL0 + NPAGECOL)
		return QS_ENABLED | ((qd.doc->pagecolor & 0xFFFFFF) == pagecol_vals[id - ID_X_PAGECOL0] &&
		                     (!pagecol_vals[id - ID_X_PAGECOL0]) == !qd.doc->pagecolor ? QS_CHECKED : 0);
	if (id >= ID_X_PBORDER0 && id < ID_X_PBORDER0 + NPBORDER)
		return QS_ENABLED | (qd.doc->border.style == pborder_kinds[id - ID_X_PBORDER0] ? QS_CHECKED : 0);
	if (id >= ID_X_SHAPE0 && id < ID_X_SHAPE0 + NSHAPES) return QS_ENABLED;
	if (id >= ID_X_CHART0 && id < ID_X_CHART0 + NCHARTS) return QS_ENABLED;
	switch (id) {
	case ID_X_STYLES: case ID_X_NEWSTYLE: case ID_X_UPDSTYLE: case ID_X_DELSTYLE: case ID_X_WATERMARK:
	case ID_X_HEADER: case ID_X_FOOTER: case ID_X_TEXTBOX: case ID_X_EQUATION:
	case ID_X_CITATION: case ID_X_BIBLIO: case ID_X_MARKINDEX: case ID_X_INDEX: case ID_X_TOF:
	case ID_X_MARKTOA: case ID_X_TOA: case ID_X_UPDATE:
	case ID_X_THESAURUS: case ID_X_COMPARE: case ID_X_RESTRICT:
	case ID_X_RECIPIENTS:
		return QS_ENABLED;
	case ID_X_HYPHEN:
		return QS_ENABLED | (qd.doc->hyphenate ? QS_CHECKED : 0);
	case ID_X_DELALLCOMM: case ID_X_DELRESCOMM:
		return qd.doc->ncomments ? QS_ENABLED : 0;
	case ID_X_MERGEFIELD: case ID_X_MERGENEW: {
		MergeInfo *mi = qd.doc->merge;
		return mi && mi->data ? QS_ENABLED : 0;
	}
	case ID_X_PREVIEW: {
		MergeInfo *mi = qd.doc->merge;
		return mi && mi->data ? QS_ENABLED | (mi->viewmerged ? QS_CHECKED : 0) : 0;
	}
	case ID_X_TEXT2TABLE:
		return tbl ? 0 : QS_ENABLED;
	case ID_X_HEADERROW:
		return tbl ? QS_ENABLED | (qd.doc->p[qd.caret.para]->pf.cell.header ? QS_CHECKED : 0) : 0;
	case ID_X_SORT: case ID_X_FORMULA: case ID_X_ALLBORDERS: case ID_X_NOBORDERS: case ID_X_SHADING:
	case ID_X_TSTYLE: case ID_X_TABLE2TEXT: case ID_X_SPLITTABLE:
		return tbl ? QS_ENABLED : 0;
	}
	*mine = 0;
	return 0;
}

int qx_command(unsigned long id)
{
	ESel s = sel_now();
	if (id >= ID_X_THEME0 && id < ID_X_THEME0 + TH_N) { if (doc_theme(qd.doc, (int)(id - ID_X_THEME0))) qv_changed(qm_view(), 0); return 1; }
	if (id >= ID_X_SSET0 && id < ID_X_SSET0 + SS_N) { if (doc_style_set(qd.doc, (int)(id - ID_X_SSET0))) qv_changed(qm_view(), 0); return 1; }
	if (id >= ID_X_CSET0 && id < ID_X_CSET0 + CS_N) { if (doc_color_set(qd.doc, (int)(id - ID_X_CSET0))) qv_changed(qm_view(), 0); return 1; }
	if (id >= ID_X_TFONT0 && id < ID_X_TFONT0 + TF_N) { if (doc_theme_fonts(qd.doc, (int)(id - ID_X_TFONT0))) qv_changed(qm_view(), 0); return 1; }
	if (id >= ID_X_SPACE0 && id < ID_X_SPACE0 + PS_N) { if (doc_para_spacing(qd.doc, (int)(id - ID_X_SPACE0))) qv_changed(qm_view(), 0); return 1; }
	if (id >= ID_X_PAGECOL0 && id < ID_X_PAGECOL0 + NPAGECOL) {
		u32 v = pagecol_vals[id - ID_X_PAGECOL0];
		qd.doc->pagecolor = v ? HL_ON | v : 0;
		settings_changed();
		return 1;
	}
	if (id >= ID_X_PBORDER0 && id < ID_X_PBORDER0 + NPBORDER) {
		u8 st = pborder_kinds[id - ID_X_PBORDER0];
		memset(&qd.doc->border, 0, sizeof qd.doc->border);
		if (st != PB_NONE) {
			qd.doc->border.style = st;
			qd.doc->border.width = (u8)(st == PB_THICK ? 18 : 4);
			qd.doc->border.color = COLOR_AUTO;
			qd.doc->border.frompage = 1;
			qd.doc->border.space = 480;
		}
		settings_changed();
		return 1;
	}
	if (id >= ID_X_SHAPE0 && id < ID_X_SHAPE0 + NSHAPES) { put_object(doc_add_shape(qd.doc, shape_kinds[id - ID_X_SHAPE0], 1440, 1440)); return 1; }
	if (id >= ID_X_CHART0 && id < ID_X_CHART0 + NCHARTS) { chart(chart_kinds[id - ID_X_CHART0]); return 1; }
	switch (id) {
	case ID_X_STYLES: styles(0); return 1;
	case ID_X_NEWSTYLE: new_style(); return 1;
	case ID_X_UPDSTYLE: update_style(); return 1;
	case ID_X_DELSTYLE: styles(1); return 1;
	case ID_X_WATERMARK: watermark(); return 1;
	case ID_X_HEADER: case ID_X_FOOTER: header_footer(id == ID_X_FOOTER); return 1;
	case ID_X_TEXTBOX: text_box(); return 1;
	case ID_X_EQUATION: equation(); return 1;
	case ID_X_SORT: table_sort(); return 1;
	case ID_X_FORMULA: table_formula(); return 1;
	case ID_X_ALLBORDERS: case ID_X_NOBORDERS: table_borders(id == ID_X_NOBORDERS); return 1;
	case ID_X_SHADING: table_shading(); return 1;
	case ID_X_TSTYLE: table_style(); return 1;
	case ID_X_HEADERROW: table_header_row(); return 1;
	case ID_X_TEXT2TABLE: text_to_table(); return 1;
	case ID_X_TABLE2TEXT: done(&s, tbl_to_text(qd.doc, &s.caret, '\t')); return 1;
	case ID_X_SPLITTABLE: done(&s, tbl_split_table(qd.doc, &s.caret)); return 1;
	case ID_X_CITATION: citation(); return 1;
	case ID_X_BIBLIO: bibliography(); return 1;
	case ID_X_MARKINDEX: mark_index(); return 1;
	case ID_X_INDEX: put_block(BK_INDEX, " INDEX \\c \"2\" "); return 1;
	case ID_X_TOF: put_block(BK_TOF, " TOC \\h \\z \\c \"Figure\" "); return 1;
	case ID_X_MARKTOA: mark_toa(); return 1;
	case ID_X_TOA: put_block(BK_TOA, " TOA \\h \\c \"1\" \\p "); return 1;
	case ID_X_UPDATE: update_tables(); return 1;
	case ID_X_THESAURUS: thesaurus(); return 1;
	case ID_X_COMPARE: compare(); return 1;
	case ID_X_RESTRICT: restrict_editing(); return 1;
	case ID_X_RECIPIENTS: recipients(); return 1;
	case ID_X_MERGEFIELD: merge_field(); return 1;
	case ID_X_PREVIEW: merge_preview_toggle(); return 1;
	case ID_X_MERGENEW: merge_new(); return 1;
	case ID_X_DELALLCOMM: case ID_X_DELRESCOMM:
		/* Review > Delete All Comments in Document, Delete All Resolved Comments (WordCraft #7818:
		   each resolved comment with its replies): one undo step, so no alert first */
		done(&s, id == ID_X_DELRESCOMM ? rv_delete_resolved_comments(qd.doc) : rv_delete_all_comments(qd.doc));
		return 1;
	case ID_X_HYPHEN:
		/* Layout > Hyphenation: the document's automatic hyphenation (Word's setting), the patterns
		   dict:hyph_en_GB.dic beside Octavo read the first time */
		if (!hyph_ready()) {
			char path[300];
			qm_dict_path("hyph_en_GB.dic", path, (int)sizeof path);
			if (!hyph_load(path)) {
				qm_alert(QA_STOP, "The hyphenation patterns (dict:hyph_en_GB.dic beside Octavo) couldn't be read.", NULL);
				return 1;
			}
		}
		qd.doc->hyphenate = !qd.doc->hyphenate;
		settings_changed();
		qm_status();
		return 1;
	}
	return 0;
}

const char *qx_label(unsigned long id)
{
	if (id >= ID_X_THEME0 && id < ID_X_THEME0 + TH_N) return tr(theme_names[id - ID_X_THEME0]);
	if (id >= ID_X_SSET0 && id < ID_X_SSET0 + SS_N) return tr(styleset_names[id - ID_X_SSET0]);
	if (id >= ID_X_CSET0 && id < ID_X_CSET0 + CS_N) return tr(colorset_names[id - ID_X_CSET0]);
	if (id >= ID_X_TFONT0 && id < ID_X_TFONT0 + TF_N) return tr(tfont_names[id - ID_X_TFONT0]);
	if (id >= ID_X_SPACE0 && id < ID_X_SPACE0 + PS_N) return tr(spacing_names[id - ID_X_SPACE0]);
	if (id >= ID_X_PAGECOL0 && id < ID_X_PAGECOL0 + NPAGECOL) return tr(pagecol_names[id - ID_X_PAGECOL0]);
	if (id >= ID_X_PBORDER0 && id < ID_X_PBORDER0 + NPBORDER) return tr(pborder_names[id - ID_X_PBORDER0]);
	if (id >= ID_X_SHAPE0 && id < ID_X_SHAPE0 + NSHAPES) return tr(shape_names[id - ID_X_SHAPE0]);
	if (id >= ID_X_CHART0 && id < ID_X_CHART0 + NCHARTS) return tr(chart_names[id - ID_X_CHART0]);
	return NULL;
}

/* ---- the menus ---- */

typedef void (*QxAdd)(int type, const char *label, const char *key, int flags, unsigned long id);
#define BAR(add) add(NM_ITEM, (const char *)NM_BARLABEL, NULL, 0, 0)
#define SUBS(add, title, names, n, id0, flags) do { int i_; add(NM_ITEM, title, NULL, 0, 0); \
	for (i_ = 0; i_ < (n); i_++) add(NM_SUB, (names)[i_], NULL, flags, (id0) + (unsigned long)i_); } while (0)

/* Format: the styles, then the Design tab's */
void qx_menu_format(QxAdd add)
{
	BAR(add);
	add(NM_ITEM, "Styles...", NULL, 0, ID_X_STYLES);
	add(NM_ITEM, "New Style...", NULL, 0, ID_X_NEWSTYLE);
	add(NM_ITEM, "Update Style to Match", NULL, 0, ID_X_UPDSTYLE);
	add(NM_ITEM, "Delete Style...", NULL, 0, ID_X_DELSTYLE);
	BAR(add);
	SUBS(add, "Theme", theme_names, TH_N, ID_X_THEME0, 0);
	SUBS(add, "Style Set", styleset_names, SS_N, ID_X_SSET0, 0);
	SUBS(add, "Colours", colorset_names, CS_N, ID_X_CSET0, 0);
	SUBS(add, "Fonts", tfont_names, TF_N, ID_X_TFONT0, 0);
	SUBS(add, "Paragraph Spacing", spacing_names, PS_N, ID_X_SPACE0, 0);
	add(NM_ITEM, "Watermark...", NULL, 0, ID_X_WATERMARK);
	SUBS(add, "Page Colour", pagecol_names, NPAGECOL, ID_X_PAGECOL0, CHECKIT);
	SUBS(add, "Page Borders", pborder_names, NPBORDER, ID_X_PBORDER0, CHECKIT);
}

/* Insert: headers and footers, objects */
void qx_menu_insert(QxAdd add)
{
	BAR(add);
	add(NM_ITEM, "Header...", NULL, 0, ID_X_HEADER);
	add(NM_ITEM, "Footer...", NULL, 0, ID_X_FOOTER);
	BAR(add);
	add(NM_ITEM, "Text Box...", NULL, 0, ID_X_TEXTBOX);
	SUBS(add, "Shapes", shape_names, NSHAPES, ID_X_SHAPE0, 0);
	SUBS(add, "Chart", chart_names, NCHARTS, ID_X_CHART0, 0);
	add(NM_ITEM, "Equation...", NULL, 0, ID_X_EQUATION);
}

/* Layout > Table's submenu: after its rows, columns, merge and split */
void qx_menu_table(QxAdd add)
{
	add(NM_SUB, (const char *)NM_BARLABEL, NULL, 0, 0);
	add(NM_SUB, "Sort...", NULL, 0, ID_X_SORT);
	add(NM_SUB, "Formula...", NULL, 0, ID_X_FORMULA);
	add(NM_SUB, "All Borders", NULL, 0, ID_X_ALLBORDERS);
	add(NM_SUB, "No Border", NULL, 0, ID_X_NOBORDERS);
	add(NM_SUB, "Shading...", NULL, 0, ID_X_SHADING);
	add(NM_SUB, "Table Style...", NULL, 0, ID_X_TSTYLE);
	add(NM_SUB, "Repeat as Header Row", NULL, CHECKIT, ID_X_HEADERROW);
	add(NM_SUB, (const char *)NM_BARLABEL, NULL, 0, 0);
	add(NM_SUB, "Convert Text to Table", NULL, 0, ID_X_TEXT2TABLE);
	add(NM_SUB, "Convert Table to Text", NULL, 0, ID_X_TABLE2TEXT);
	add(NM_SUB, "Split Table", NULL, 0, ID_X_SPLITTABLE);
}

/* References: citations, the index, tables of figures and authorities */
void qx_menu_refs(QxAdd add)
{
	BAR(add);
	add(NM_ITEM, "Insert Citation...", NULL, 0, ID_X_CITATION);
	add(NM_ITEM, "Bibliography", NULL, 0, ID_X_BIBLIO);
	add(NM_ITEM, "Mark Entry...", NULL, 0, ID_X_MARKINDEX);
	add(NM_ITEM, "Insert Index", NULL, 0, ID_X_INDEX);
	add(NM_ITEM, "Table of Figures", NULL, 0, ID_X_TOF);
	add(NM_ITEM, "Mark Citation...", NULL, 0, ID_X_MARKTOA);
	add(NM_ITEM, "Table of Authorities", NULL, 0, ID_X_TOA);
	add(NM_ITEM, "Update Tables", NULL, 0, ID_X_UPDATE);
}

/* Layout: automatic hyphenation */
void qx_menu_layout(QxAdd add)
{
	add(NM_ITEM, "Hyphenation", NULL, CHECKIT, ID_X_HYPHEN);
}

/* Review: the thesaurus, Compare, Restrict Editing */
void qx_menu_review(QxAdd add)
{
	BAR(add);
	add(NM_ITEM, "Thesaurus...", NULL, 0, ID_X_THESAURUS);
	add(NM_ITEM, "Compare...", NULL, 0, ID_X_COMPARE);
	add(NM_ITEM, "Restrict Editing...", NULL, 0, ID_X_RESTRICT);
}

/* File: Mail Merge (Word 5 had Print Merge... in its File menu) */
void qx_menu_file(QxAdd add)
{
	add(NM_ITEM, "Mail Merge", NULL, 0, 0);
	add(NM_SUB, "Select Recipients...", NULL, 0, ID_X_RECIPIENTS);
	add(NM_SUB, "Insert Merge Field...", NULL, 0, ID_X_MERGEFIELD);
	add(NM_SUB, "Preview Results", NULL, CHECKIT, ID_X_PREVIEW);
	add(NM_SUB, "Merge to New Document", NULL, 0, ID_X_MERGENEW);
}
