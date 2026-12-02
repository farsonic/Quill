/*
 * tools/mkshowcase.c - the Octavo showcase: a .docx that uses every feature the Mac's Octavo has,
 * each section saying what it shows and which menu command makes it. GPL-2.0-only, as Quill.
 *
 * Built from Quill's core with the same calls Octavo's commands make (mac/qm_cmds.c, mac/qm_more.c,
 * core/edcmd.c), so the file is what Octavo itself would have written. Run from the repository's root
 * (it reads fonts/ for the tables of contents and index, tests/data/disc.png for the picture):
 *
 *   cc -std=c99 -O1 -Icore core/[a-z]*.c tools/mkshowcase.c -o /tmp/mkshowcase -lm && /tmp/mkshowcase docs/octavo-showcase.docx
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/doc.h"
#include "../core/docx.h"
#include "../core/edcmd.h"
#include "../core/layout.h"
#include "../core/fonts.h"
#include "../core/table.h"
#include "../core/tstyle.h"
#include "../core/refs.h"
#include "../core/cite.h"
#include "../core/math.h"
#include "../core/chart.h"
#include "../core/chartedit.h"
#include "../core/review.h"

static Doc *d;
static ESel s;
static FontSet fonts;
static int fails;

static void check(int ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "mkshowcase: %s failed\n", what);
		fails++;
	}
}

static void to_end(void) { s.anchor = s.caret = doc_end_pos(d); }

/* the last paragraph's style's own character formatting: what plain text there has (text typed after
   a formatted run would carry its formatting on, so every run is put in with its format given) */
static CharFmt base_fmt(void)
{
	const Para *p = d->p[d->np - 1];
	CharFmt b;
	if (p->pf.style < d->nstyles)
		b = d->styles[p->pf.style].cf;
	else
		memset(&b, 0, sizeof b);
	b.rev = 0;
	b.rid = 0;
	return b;
}

/* text at the end, the paragraph style's formatting changed by mask and cf */
static void run(const char *t, unsigned mask, const CharFmt *cf)
{
	CharFmt b = base_fmt();
	Pos at;
	if (mask)
		cf_apply(&b, mask, cf);
	at = doc_end_pos(d);
	check(doc_insert(d, &at, t, (u32)strlen(t), &b), "run");
	to_end();
}

/* a new paragraph at the end in style id (NULL: as the one before), its text t */
static void para(const char *style, const char *t)
{
	u32 pi;
	to_end();
	if (!(d->np == 1 && d->p[0]->len == 0))
		check(ec_text(d, &s, "\n"), "new paragraph");
	pi = d->np - 1;
	if (style) {
		int k = doc_style(d, style);
		if (k >= 0)
			doc_apply_style(d, pi, pi, k);
	}
	if (t && *t)
		run(t, 0, NULL);
	to_end();
}

static void plain(const char *t) { run(t, 0, NULL); }

static void flag(const char *t, u8 f)
{
	CharFmt cf;
	memset(&cf, 0, sizeof cf);
	cf.flags = f;
	run(t, f == CF_BOLD ? CM_BOLD : f == CF_ITALIC ? CM_ITALIC : f == CF_UNDERLINE ? CM_UNDERLINE :
	       f == CF_STRIKE ? CM_STRIKE : f == CF_SUPER ? CM_SUPER : CM_SUB, &cf);
}

static void align(u8 a)
{
	ParaFmt pf;
	memset(&pf, 0, sizeof pf);
	pf.align = a;
	doc_para_format(d, d->np - 1, d->np - 1, PM_ALIGN, &pf);
}

/* an object (Doc.images[k]) at the end, not wider than the column */
static void object(int k)
{
	char ref[8];
	i32 w;
	if (k < 0) {
		check(0, "object");
		return;
	}
	w = ec_text_width(d, d->np - 1);
	if (d->images[k].cx > w) {
		d->images[k].cy = (i32)((long)d->images[k].cy * w / d->images[k].cx);
		d->images[k].cx = w;
	}
	pic_utf8(ref, k);
	to_end();
	check(ec_text(d, &s, ref), "object reference");
	to_end();
}

/* the table the caret is in filled cell by cell from cells[] */
static void fill(const char *const *cells, int n)
{
	int i;
	for (i = 0; i < n; i++) {
		check(ec_text(d, &s, cells[i]), "cell");
		if (i + 1 < n)
			check(tbl_next_cell(d, &s.caret, 1), "next cell");
		s.anchor = s.caret;
	}
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "octavo-showcase.docx";
	Layout *L;
	CharFmt cf;
	ParaFmt pf;
	Pos a, tbl_at;
	int k, list, rid;
	char when[24];

	if (!fonts_init(&fonts, "fonts/")) {
		fprintf(stderr, "mkshowcase: run it from the repository's root (fonts/ not found)\n");
		return 1;
	}
	d = doc_new();
	ec_now(when);

	/* ---- the title page ---- */
	para("Title", "Octavo Showcase");
	para("Subtitle", "Every feature of Quill for the classic Mac OS, in one document");
	para("Normal", "This document was made with Octavo's own commands (the core Octavo runs on). Each section shows a "
	     "feature and names the menu command that makes it. Open it in Octavo on a compact Mac's 512 by 342 screen or "
	     "on a large one, print it, or save it again: everything here survives the round trip through Word's .docx.");
	/* the contents, made from the headings (References > Table of Contents) once they are all in: see below */
	para("Normal", "");
	tbl_at = doc_end_pos(d);

	/* ---- character formatting ---- */
	para("Heading1", "Character formatting");
	para("Normal", "The Style menu and the strip's buttons: ");
	flag("bold", CF_BOLD); plain(", ");
	flag("italic", CF_ITALIC); plain(", ");
	flag("underlined", CF_UNDERLINE); plain(", ");
	flag("struck through", CF_STRIKE); plain(", E = mc");
	flag("2", CF_SUPER); plain(" (superscript) and H");
	flag("2", CF_SUB); plain("O (subscript).");
	para("Normal", "The Font menu's families: ");
	{
		static const char *const fams[] = { "Liberation Serif", "Liberation Sans", "Liberation Mono", "Carlito", "Caladea" };
		for (k = 0; k < 5; k++) {
			memset(&cf, 0, sizeof cf);
			cf.font = (u8)doc_font(d, fams[k]);
			run(fams[k], CM_FONT, &cf);
			plain(k < 4 ? ", " : ".");
		}
	}
	para("Normal", "The Size menu: ");
	{
		static const int sizes[] = { 9, 12, 18, 24 };
		for (k = 0; k < 4; k++) {
			char t[16];
			memset(&cf, 0, sizeof cf);
			cf.size = (u16)(sizes[k] * 2);
			snprintf(t, sizeof t, "%d point", sizes[k]);
			run(t, CM_SIZE, &cf);
			plain(k < 3 ? ", " : ".");
		}
	}
	para("Normal", "Colour (Format > Font...): ");
	memset(&cf, 0, sizeof cf);
	cf.color = 0xC00000; run("red", CM_COLOR, &cf); plain(", ");
	cf.color = 0x007030; run("green", CM_COLOR, &cf); plain(" and ");
	cf.color = 0x2F5597; run("blue", CM_COLOR, &cf); plain(" text.");
	para("Normal", "Symbols from Insert > Symbol: \xC2\xA9 \xC2\xAE \xE2\x84\xA2 \xE2\x80\xA0 \xC2\xA7 \xC2\xB6 \xE2\x80\xA2 \xE2\x80\x94 \xE2\x80\x9Cquotes\xE2\x80\x9D.");

	/* ---- paragraphs ---- */
	para("Heading1", "Paragraphs");
	para("Normal", "Format > Align Left: the usual way, ragged on the right.");
	align(AL_LEFT);
	para("Normal", "Format > Centre.");
	align(AL_CENTER);
	para("Normal", "Format > Align Right.");
	align(AL_RIGHT);
	para("Normal", "Format > Justify: both edges straight, the spaces between the words stretched to fill each line "
	     "exactly, as in a book. With Layout > Hyphenation on, long words such as internationalisation, "
	     "incomprehensibility and characteristically are broken at their syllables.");
	align(AL_JUSTIFY);
	para("Normal", "Format > Increase Indent and Paragraph...: this paragraph is indented half an inch on both sides and "
	     "has a first line indent of its own, with 1.5 line spacing (Format > 1.5 Lines).");
	memset(&pf, 0, sizeof pf);
	pf.left = 720; pf.right = 720; pf.first = 360;
	doc_para_format(d, d->np - 1, d->np - 1, PM_INDENT, &pf);
	memset(&pf, 0, sizeof pf);
	pf.line = 360; pf.linerule = LS_AUTO;
	doc_para_format(d, d->np - 1, d->np - 1, PM_LINE, &pf);
	para("Quote", "The Quote paragraph style, from Format > Paragraph Style or the strip's first pop-up.");

	/* ---- lists ---- */
	para("Heading2", "Lists");
	para("ListParagraph", "Format > Bullets: a bulleted list");
	para("ListParagraph", "with a second item");
	list = doc_list_preset(d, LP_BULLETS);
	doc_list_apply(d, d->np - 2, d->np - 1, list);
	para("ListParagraph", "Format > Numbering: a numbered list");
	para("ListParagraph", "counted for you");
	para("ListParagraph", "however many items it has");
	list = doc_list_preset(d, LP_NUMBERS);
	doc_list_apply(d, d->np - 3, d->np - 1, list);

	/* ---- styles and themes ---- */
	para("Heading1", "Styles and the Design tab");
	para("Normal", "Format > Styles... applies any of the document's styles; New Style... makes one from a paragraph, "
	     "Update Style to Match changes a style to look like the paragraph, Delete Style... takes one away. The "
	     "paragraph below has a style of its own, \"Showcase Note\", made with New Style....");
	{
		Style st;
		int base = doc_style(d, "Normal");
		para("Normal", "A note in the Showcase Note style: grey, italic, indented.");
		memset(&cf, 0, sizeof cf);
		cf.flags = CF_ITALIC; cf.color = 0x595959;
		a.para = d->np - 1; a.off = 0;
		doc_format(d, a, doc_end_pos(d), CM_ITALIC | CM_COLOR, &cf);
		memset(&pf, 0, sizeof pf);
		pf.left = 720;
		doc_para_format(d, d->np - 1, d->np - 1, PM_INDENT, &pf);
		memset(&st, 0, sizeof st);
		doc_style_from(d, a, base, &st);
		strcpy(st.name, "Showcase Note");
		st.type = ST_PARA;
		st.based = (u8)base;
		st.quick = 1;
		k = doc_set_style(d, -1, &st);
		check(k >= 0, "new style");
		if (k >= 0)
			doc_apply_style(d, d->np - 1, d->np - 1, k);
	}
	para("Normal", "Format > Theme, Style Set, Colours, Fonts and Paragraph Spacing change the whole document's look at "
	     "once: this one uses the Paper theme. Format > Watermark... puts the word SHOWCASE across every page, "
	     "Page Colour a light cream behind it, and Page Borders a box round each page.");

	/* ---- tables ---- */
	para("Heading1", "Tables");
	para("Normal", "Insert > Table... made the table below; Layout > Table's commands gave it the Table Grid style, a "
	     "heading row repeated on every page, a shaded total row, and sorted it by name (Sort...). The total is a "
	     "formula, =SUM(ABOVE), worked out by Formula....");
	to_end();
	check(ec_text(d, &s, "\n"), "paragraph for the table");
	check(ec_table(d, &s, 5, 3), "table");
	{
		static const char *const cells[] = {
			"Program", "Machine", "Year",
			"Octavo", "Macintosh SE", "1987",
			"Quill", "Amiga 1200", "1992",
			"MacWrite", "Macintosh 128K", "1984",
			"Total of the years", "", "",
		};
		Pos first = s.caret, cell;
		fill(cells, 15);
		cell = s.caret;
		/* the formula in the last row's last cell (it is the caret's) */
		{
			char res[64];
			if (tbl_formula(d, cell, "=SUM(ABOVE)", res, sizeof res)) {
				ESel f = s;
				check(ec_text(d, &f, res), "formula's result");
			} else
				check(0, "formula");
		}
		k = tstyle_builtin_count() > 0 ? tstyle_use_builtin(d, 0) : 0;      /* Table Grid, the list's first */
		if (k > 0)
			tbl_apply_style(d, &first, k, LK_FIRSTROW | LK_FIRSTCOL | LK_NOVBAND);
		tbl_cell_format(d, first, first, TF_HEADER, 1);
		a = first;
		{
			Pos sp = first;
			check(tbl_sort(d, &sp, 0, 0, 0, 1), "sort");
		}
		/* the last row shaded: from its first cell to its last */
		{
			u32 e = tbl_end(d, first.para) - 1;
			Pos r0, r1;
			r1.para = e; r1.off = d->p[e]->len;
			r0.para = e - 2; r0.off = 0;
			tbl_cell_format(d, r0, r1, TF_SHADE, 0xFFF2CC);
		}
	}
	para("Normal", "");
	{
		/* a caption under the table, and a bookmark on it for the cross-reference further on */
		ESel c;
		to_end();
		c = s;
		check(ec_caption(d, &c, 1, " Programs, their machines and their years"), "table caption");
	}

	/* ---- pictures and objects ---- */
	para("Heading1", "Pictures and objects");
	para("Normal", "Insert > Picture... puts a PNG or JPEG in the text, as here:");
	{
		FILE *f = fopen("tests/data/disc.png", "rb");
		long n = 0;
		u8 *data = NULL;
		if (f) {
			fseek(f, 0, SEEK_END);
			n = ftell(f);
			fseek(f, 0, SEEK_SET);
			data = malloc((size_t)n);
			if (data && fread(data, 1, (size_t)n, f) != (size_t)n) {
				free(data);
				data = NULL;
			}
			fclose(f);
		}
		para("Normal", "");
		align(AL_CENTER);
		object(data ? doc_add_image(d, data, (u32)n, 1440, 1440) : -1);
	}
	{
		ESel c;
		para("Normal", "");
		align(AL_CENTER);
		c = s;
		check(ec_caption(d, &c, 0, " A disc, inserted with Insert > Picture..."), "figure caption");
		/* the figure's caption bookmarked for the cross-reference */
		a.para = d->np - 1; a.off = 0;
		c.anchor = a; c.caret = doc_end_pos(d);
		check(ec_bookmark(d, &c, "DiscFigure"), "bookmark");
	}
	para("Normal", "Insert > Shapes puts a shape in front of the text: a star and an oval float by this paragraph. ");
	{
		/* (placed at the paragraph's right, the text wrapping round them, so neither hides the words) */
		static const struct { int shape; i32 cx, cy, x; u32 fill; } sh[2] = {
			{ SH_STAR, 1080, 1080, 6300, 0xFFC000 }, { SH_ELLIPSE, 1440, 720, 7560, 0x5B9BD5 } };
		for (k = 0; k < 2; k++) {
			int n = doc_add_shape(d, sh[k].shape, sh[k].cx, sh[k].cy);
			if (n >= 0) {
				d->images[n].wrap = WRAP_SQUARE;
				d->images[n].hrel = POS_COLUMN;
				d->images[n].vrel = POS_PARA;
				d->images[n].x = sh[k].x;
				d->images[n].y = 0;
				d->images[n].fill = sh[k].fill;
			}
			object(n);
		}
	}
	para("Normal", "Insert > Text Box... gives words a box of their own: ");
	k = doc_add_shape(d, -1, 2880, 900);
	if (k >= 0 && d->images[k].text) {
		int st = doc_style(d, "Normal");
		story_set_text(d, d->images[k].text, "A text box, typed in its dialog.", st < 0 ? 0 : st, AL_CENTER);
	}
	object(k);
	para("Normal", "Insert > Chart makes a chart from Word's sample data, a column chart here:");
	{
		Chart *c = chart_sample(CK_COL);
		ObjPack *pk = c ? chart_pack_make(c, NULL) : NULL;
		chart_free(c);
		para("Normal", "");
		object(pk ? doc_add_graphic(d, pk, OBJ_CHART, 8640, 4320) : -1);
	}
	para("Normal", "Insert > Equation... builds an equation from Word's linear format, typed as (a+b)^2=a^2+2ab+b^2 "
	     "and x=(-b\xC2\xB1\xE2\x88\x9A(b^2-4ac))/2a:");
	{
		static const char *const eqs[] = { "(a+b)^2=a^2+2ab+b^2", "x=(-b\xC2\xB1\xE2\x88\x9A(b^2-4ac))/2a" };
		for (k = 0; k < 2; k++) {
			MathEq *e = math_from_linear(eqs[k], 0);
			Pos at;
			para("Normal", "");
			align(AL_CENTER);
			at = doc_end_pos(d);
			check(e && doc_insert_math(d, &at, e, NULL) >= 0, "equation");
		}
	}

	/* ---- references ---- */
	para("Heading1", "References");
	para("Normal", "References > Footnote... puts a numbered note at the foot of the page");
	to_end();
	check(ec_note(d, &s, 0, "This is the footnote, typed in its dialog.") >= 0, "footnote");
	plain(", and Endnote... one at the end of the document");
	to_end();
	check(ec_note(d, &s, 1, "This is the endnote.") >= 0, "endnote");
	plain(".");
	para("Normal", "References > Cross-reference... refers to a bookmark: the picture of the disc is ");
	to_end();
	check(ec_xref(d, &s, "DiscFigure"), "cross-reference");
	plain(".");
	{
		/* a citation of a new source, and the bibliography at the end */
		CiteDoc *cd = cite_doc(d);
		CiteSource src;
		char tag[64] = "", g[48];
		memset(&src, 0, sizeof src);
		cite_set(&src, CITE_TYPE, CITE_BOOK);
		cite_set(&src, CITE_TITLE, "Macintosh Human Interface Guidelines");
		cite_set(&src, CITE_YEAR, "1992");
		cite_set(&src, "Publisher", "Addison-Wesley");
		cite_set(&src, "City", "Reading, Massachusetts");
		cite_set_names(&src, CITE_AUTHOR, "Apple Computer", 1);
		if (cd) {
			cite_make_tag(&cd->list, &src, tag, sizeof tag);
			cite_set(&src, CITE_TAG, tag);
			cite_make_guid(g);
			cite_set(&src, CITE_GUID, g);
			cite_add(&cd->list, &src);
			cite_sync(d);
		}
		cite_source_free(&src);
		para("Normal", "References > Insert Citation... cites a source: Octavo follows the Guidelines ");
		to_end();
		a = s.caret;
		check(cd && cite_insert(d, &a, tag, NULL, 0, NULL, 0) >= 0, "citation");
		plain(".");
	}
	para("Normal", "References > Mark Entry... marks words for the index, as ");
	plain("typography");
	to_end();
	check(ec_field(d, &s, " XE \"typography\" "), "index entry");
	plain(", ");
	plain("Macintosh");
	to_end();
	check(ec_field(d, &s, " XE \"Macintosh\" "), "index entry");
	plain(" and ");
	plain("word processor");
	to_end();
	check(ec_field(d, &s, " XE \"word processor\" "), "index entry");
	plain(" here; Mark Citation... marks a case for the table of authorities: ");
	plain("Smith v. Jones (1990)");
	to_end();
	check(ec_field(d, &s, " TA \\l \"Smith v. Jones (1990)\" \\s \"Smith v. Jones\" \\c 1 "), "authority");
	plain(".");

	/* ---- review ---- */
	para("Heading1", "Review");
	para("Normal", "Review > New Comment... notes something about the text, as on this sentence.");
	a.para = d->np - 1; a.off = 0;
	check(doc_comment(d, a, doc_end_pos(d), "A comment, typed in its dialog.", "Octavo", "O", when) >= 0, "comment");
	para("Normal", "Review > Track Changes marks what is typed and deleted: ");
	rid = doc_add_rev(d, "Octavo", when);
	{
		CharFmt t;
		Pos at;
		plain("this word was deleted: ");
		to_end();
		a = s.caret;
		plain("superfluous");
		check(ec_delete(d, a, doc_end_pos(d), rid), "tracked deletion");
		plain(", and ");
		to_end();
		at = s.caret;
		t = base_fmt();
		ec_track_fmt(&t, rid);
		check(doc_insert(d, &at, "these words were inserted", 25, &t), "tracked insertion");
		plain(". Accept Change and Reject Change settle them.");
	}
	para("Normal", "Review > Spelling... checks the words against the British English list (Add keeps a word); "
	     "Thesaurus... offers others for the one at the caret; Word Count counts; Compare... shows another file's "
	     "differences as tracked changes; Restrict Editing... keeps others from changing a document.");

	/* ---- mail merge ---- */
	para("Heading1", "Mail merge");
	para("Normal", "File > Mail Merge > Insert Merge Field... puts in a field the recipients fill: Dear ");
	to_end();
	check(ec_field(d, &s, " MERGEFIELD Name "), "merge field");
	plain(", ... Select Recipients... reads the list, Preview Results shows each one, Merge to New Document "
	      "writes a letter for each.");

	/* ---- fields ---- */
	para("Heading1", "Fields");
	para("Normal", "Insert > Date puts in today's date, kept up to date: ");
	to_end();
	check(ec_field(d, &s, "DATE \\@ \"d MMMM yyyy\""), "date");
	plain(". Insert > Page Number gives the page: this is page ");
	to_end();
	check(ec_field(d, &s, "PAGE"), "page number");
	plain(".");

	/* ---- a landscape section in two columns, with line numbers ---- */
	para("Normal", "");
	to_end();
	check(ec_section(d, &s, SB_NEXT), "section break");
	{
		u32 first = d->np - 1, e;
		para("Heading1", "Sections, columns and line numbers");
		para("Normal", "Insert > Breaks > Section Break (Next Page) began this section; Layout > Document... with This "
		     "section only turned its page to landscape, and Layout > Columns > Two set it in two columns. "
		     "Layout > Line Numbers numbers the lines in the margin. The text flows down the first column and on "
		     "into the second, as in a newspaper. Octavo lays it out the way Word does, with the same fonts' "
		     "measurements, so a line breaks where Word breaks it.");
		para("Normal", "Insert > Breaks > Column Break moves on to the next column at once:");
		to_end();
		check(ec_break(d, &s, 1), "column break");
		para("Normal", "This paragraph begins the second column. Its words are here to fill the column, so that both "
		     "columns can be seen side by side on the landscape page. Paragraph spacing, indents and alignment work "
		     "in columns as anywhere else.");
		para("Normal", "");
		to_end();
		check(ec_section(d, &s, SB_NEXT), "section break back");
		/* the caret in the section, which is not the last now: its own columns, page and line numbers */
		s.anchor = s.caret = (Pos){ first + 1, 0 };
		check(ec_columns(d, &s, 2), "two columns");
		s.anchor = s.caret = (Pos){ first + 1, 0 };
		check(ec_sect_page_setup(d, &s, 15840, 12240, 1080, 1080, 1080, 1080), "landscape section");
		e = doc_sect_end(d, first + 1);
		if (d->p[e]->pf.sect)
			d->sects[d->p[e]->pf.sect - 1].linenum = LN_SECTION;      /* (ec_line_numbers numbers every section) */
		else
			check(0, "line numbers");
	}

	/* ---- the tables made from the document ---- */
	para("Heading1", "Index, figures and authorities");
	para("Normal", "References > Insert Index, Table of Figures and Table of Authorities build these from the marks and "
	     "captions above (Update Tables brings them up to date):");
	L = lay_new(d, &fonts);
	lay_update(L);
	to_end();
	a = s.caret;
	check(refs_block_insert(d, &a, " INDEX \\c \"2\" ", NULL, L, 1) >= 0, "index");
	{
		Pos st, en;
		if (refs_block_find(d, BK_INDEX, 0, &st, &en) >= 0)
			refs_block_update(d, st, NULL, L, 1);
	}
	para("Normal", "");
	a = doc_end_pos(d);
	check(refs_block_insert(d, &a, " TOC \\h \\z \\c \"Figure\" ", NULL, L, 1) >= 0, "table of figures");
	para("Normal", "");
	a = doc_end_pos(d);
	check(refs_block_insert(d, &a, " TOA \\h \\c \"1\" \\p ", NULL, L, 1) >= 0, "table of authorities");
	para("Heading1", "Bibliography");
	a = doc_end_pos(d);
	check(cite_insert_bib(d, &a, 0) >= 0, "bibliography");

	/* the contents at the top, now that the headings are all in */
	lay_free(L);
	L = lay_new(d, &fonts);
	lay_update(L);
	s.anchor = s.caret = tbl_at;
	check(ec_toc(d, L, &s), "table of contents");
	lay_free(L);
	/* every table brought up to date twice with the finished pages (the tables move pages themselves) */
	for (k = 0; k < 2; k++) {
		int kind;
		L = lay_new(d, &fonts);
		lay_update(L);
		for (kind = BK_TOC; kind <= BK_TOA; kind++)
			refs_update_kind(d, kind, L);
		lay_free(L);
	}

	/* ---- the page: header, footer, design ---- */
	{
		int st = doc_style(d, "Header");
		story_set_text(d, &d->hdr[HF_DEFAULT], "Octavo Showcase", st < 0 ? 0 : st, AL_RIGHT);
		st = doc_style(d, "Footer");
		story_set_text(d, &d->ftr[HF_DEFAULT], "Page {page} of {pages}", st < 0 ? 0 : st, AL_CENTER);
	}
	doc_theme(d, TH_PAPER);
	strcpy(d->wm.text, "SHOWCASE");
	d->wm.color = 0xC0C0C0;
	d->wm.horizontal = 0;
	d->pagecolor = HL_ON | 0xFFF8E7;
	memset(&d->border, 0, sizeof d->border);
	d->border.style = PB_SINGLE;
	d->border.width = 4;
	d->border.color = COLOR_AUTO;
	d->border.frompage = 1;
	d->border.space = 480;
	d->hyphenate = 1;
	d->ver++;

	if (!doc_save_file(d, out)) {
		fprintf(stderr, "mkshowcase: %s couldn't be written\n", out);
		return 1;
	}
	printf("mkshowcase: %s, %lu paragraphs, %d objects, %d problems\n", out, (unsigned long)d->np, d->nimages, fails);
	doc_free(d);
	return fails ? 2 : 0;
}
