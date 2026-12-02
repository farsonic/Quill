/*
 * mac/qm_view.c - Quill on the classic Mac OS: the page view, where a document is read and typed.
 * GPL-2.0-only, as Quill.
 *
 * The Amiga's page view (amiga/view.c) draws text itself with screen fonts made from Quill's
 * TrueType fonts. The Mac has neither those fonts nor graphics.library, but Quill's core can
 * draw a whole page exactly as its PDF export shows it (pdf_page_rgb: core/raster.c, integer
 * arithmetic only, so no FPU is needed). This view asks for each page it shows, at the zoom's
 * resolution, keeps the picture, and copies it to the window with CopyBits through an offscreen
 * 32-bit GWorld a band of rows at a time. CopyBits fits the colours to whatever the screen is,
 * 1-bit black and white to 32-bit millions; on 1-bit and indexed screens it dithers (ditherCopy).
 * Nothing is drawn a pixel at a time through the Toolbox.
 *
 * Everything the view shows goes through one routine, blit(): a rectangle of one page, its
 * pixels from the kept picture with the selection and the caret mixed in as they are converted.
 * So the caret blinks by copying a one-pixel column again, a selection that grows by a line is
 * redrawn by that line's rows, and an update event (a window uncovered) redraws what the Window
 * Manager says is invalid, no more. After an edit the page is drawn again in memory, compared
 * row by row with the picture it replaces, and only the rows that differ reach the screen.
 *
 * Geometry, in window pixels: at the top the tool strip (View > Ribbon, mac/qm_strip.c) and under it
 * the horizontal ruler, with the vertical ruler down the left and the tab kind box where they meet
 * (View > Ruler, mac/qm_ruler.c), as Word for the Mac had them; then the pages, stacked top to bottom
 * with GAP between them, centred across when narrower than their area; a vertical scroll bar on the
 * right, from under the ruler, and along the bottom the page number (in the place Word 5 for the
 * Mac gave it) beside the horizontal scroll bar, leaving the size box its corner (Human Interface
 * Guidelines, pp. 97 and 152-160: nothing of Quill's where the scroll bars and the close box are). A
 * page is drawn at dpi dots per inch: 72 at 100%, the Mac screen's own resolution, so a 12-point
 * letter is 12 pixels high. The strip and the rulers are drawn and clicked here, by the view, so its
 * one box keeps one geometry: scrolling, updates and the caret all keep to the pages' area.
 */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "mui/mm.h"
#include "../core/ruler.h"
#include "quill_mac.h"
#include "qm_mac.h"
#include "../core/pdf.h"
#include "../core/table.h"

#define GAP      12             /* desk between and around pages, pixels */
#define BARW     16             /* a scroll bar's width, the Toolbox's standard */
#define STATUSW  96             /* the page number box left of the horizontal scroll bar */
#define BAND     32             /* rows converted into the GWorld per CopyBits */
#define NCACHE   3              /* pages kept drawn: the one being typed in and its neighbours */
#define LINE     16             /* a scroll arrow moves this many pixels */
#define DESK     MM_RGB(0x88, 0x88, 0x88)   /* the desk around the pages (a 50% grey on 1-bit) */

enum { inUpButton = 20, inDownButton = 21, inPageUp = 22, inPageDown = 23, inThumb = 129 };
#define SCROLLBARPROC 16
#define DITHERCOPY    64        /* CopyBits mode: srcCopy with dithering (32-bit QuickDraw) */
#define SRCCOPY       0
#define IBEAM_CURSOR  1         /* the System's cursors ('CURS' resources) */
#define LM_HILITERGB  ((const unsigned short *)0xDA0)   /* the highlight colour (Color control panel) */

/* a page as drawn, kept: RGB, 3 bytes a pixel, rows top down (pdf_page_rgb's) */
typedef struct {
	unsigned char *rgb;
	u32 page, w, h;
	int dpi;
	unsigned long ver;          /* Doc.ver it shows */
	unsigned long used;         /* when last used, for choosing which to drop */
	int mono;                   /* drawn for a one-bit screen (the text black) */
	QtWords *words;             /* where its text was drawn (mac/qm_qdtext.c), NULL: drawn smooth */
} Drawn;

/* the selection in page pixels, for mixing it into a band: from (pa, xa, ya..ya+ha) to (pb, xb..)
   and the text column on each page between them */
typedef struct {
	int on;
	u32 pa, pb;
	long xa, ya, ha, xb, yb, hb;
} Sel;

/* the selection line by line, as each line's text has it (selection that hugs the text): kept in the
   view and worked out again when the selection, the document or the resolution changes */
typedef struct { u32 page; long y, h, x0, x1; } SelLine;

struct qv_data {
	struct MUI_EventHandlerNode ehn;
	struct MUI_InputHandlerNode ihn;
	int zoom;                   /* per cent; 0: the page's width fits the view */
	int dpi;
	long sx, sy;                /* scrolled: the view's top left in document pixels */
	Drawn cache[NCACHE];
	unsigned long clock;
	void *gw, **gwpm;           /* the 32-bit GWorld a band is converted into */
	int gw_w;
	void *vbar, *hbar;          /* ControlHandles */
	int bar_scale;              /* scroll bar value = pixels / bar_scale (controls are 16-bit) */
	int caret_on, blink_off;    /* drawn now; hidden until the next blink */
	int cdrawn;                 /* the caret as drawn: page cpage, column cx, rows cy..cy+ch-1 (page */
	u32 cpage;                  /* pixels), so it is taken away there even after the text under it */
	long cx, cy, ch;            /* has changed (a command from a menu or the strip) */
	unsigned long blink_at;
	int dragging;
	unsigned long last_click;
	Pos last_click_pos;
	int stale;                  /* the document changed since it was last drawn */
	unsigned long changed_at;
	int follow;                 /* bring the caret into view once laid out */
	long want_x;                /* up and down arrows keep to this x (twips), -1 none */
	int shown;
	u32 status_page, status_of;  /* what the page box says now (0: not drawn yet) */
	RulerGeom rgh, rgv;         /* what each ruler shows now, the page's left (top) edge in the */
	long rgh_x, rgv_y;          /* window and the resolution it was drawn at (0: not drawn yet) */
	int rgh_dpi, rgv_dpi;
	SelLine *sl;                /* the selection's lines (sel_lines), nsl of them, for sl_a..sl_b at sl_ver, sl_dpi */
	int nsl, capsl, sl_dpi, sl_hint;
	Pos sl_a, sl_b;
	unsigned long sl_ver;
	int hl_on;                  /* the selection as last drawn: from page hl_pa's row hl_y0 to page */
	u32 hl_pa, hl_pb;           /* hl_pb's row hl_y1, so that after a relayout its old rows are drawn */
	long hl_y0, hl_y1;          /* again even where the page's pixels did not change */
	int due_all;                /* the whole pages' area to be copied again from the pictures (the timer) */
	int mono;                   /* the window is on a one-bit screen: pages are drawn for it */
	int due;                    /* the rulers or the page box changed outside an update's area: the
	                               timer draws them (Riptide validates the whole window after an
	                               update, so an InvalRect made while drawing one is lost) */
};

static struct MUI_CustomClass *qv_mcc;
static unsigned char ink[256];  /* the levels on a 1-bit screen (blit) */
static int ink_ready;
static Object *qv_obj;          /* the view whose document qd is now (a window per document: qm_main.c swaps) */
static int show_strip = 1, show_ruler = 1;      /* View > Ribbon, View > Ruler */
static int smooth_text;                         /* View > Smooth Text: the text as the PDF draws it */
static void rulers_sync(struct qv_data *d, Object *obj, int force, const Rect *area);

/* ---- geometry ---- */

/* twips as pixels at dpi, rounded as core/raster.c does */
static long px(long tw, int dpi)
{
	return (tw * dpi + 720) / 1440;
}

static long page_w(u32 k, int dpi) { return px(lay_page(qd.lay, k)->width, dpi); }
static long page_h(u32 k, int dpi) { return px(lay_page(qd.lay, k)->height, dpi); }

static void set_rect(Rect *r, int l, int t, int rt, int b)
{
	r->left = (short)l; r->top = (short)t; r->right = (short)rt; r->bottom = (short)b;
}

/* the strip and the rulers in window coordinates (empty boxes when hidden); *left and *top: where
   the pages' area begins */
static void chrome(Object *obj, Rect *strip, Rect *corner, Rect *hrule, Rect *vrule, short *left, short *top)
{
	short l = _mleft(obj), t = _mtop(obj), r = _mleft(obj) + _mwidth(obj), b = _mtop(obj) + _mheight(obj);
	if (strip) set_rect(strip, 0, 0, 0, 0);
	if (corner) set_rect(corner, 0, 0, 0, 0);
	if (hrule) set_rect(hrule, 0, 0, 0, 0);
	if (vrule) set_rect(vrule, 0, 0, 0, 0);
	if (show_strip) {
		if (strip) set_rect(strip, l, t, r, t + QS_HEIGHT);
		t += QS_HEIGHT;
	}
	if (show_ruler) {
		if (corner) set_rect(corner, l, t, l + QR_WIDTH, t + QR_HEIGHT);
		if (hrule) set_rect(hrule, l + QR_WIDTH, t, r, t + QR_HEIGHT);
		t += QR_HEIGHT;
		if (vrule) set_rect(vrule, l, t, l + QR_WIDTH, b - (BARW - 1));
		l += QR_WIDTH;
	}
	if (left) *left = l;
	if (top) *top = t;
}

/* the view's parts in window coordinates (inclusive rectangles as Rects: right, bottom exclusive) */
static void parts(Object *obj, Rect *pages, Rect *vbar, Rect *hbar, Rect *status)
{
	short l, t, r = _mleft(obj) + _mwidth(obj), b = _mtop(obj) + _mheight(obj);
	chrome(obj, NULL, NULL, NULL, NULL, &l, &t);
	if (pages) { pages->left = l; pages->top = t; pages->right = r - (BARW - 1); pages->bottom = b - (BARW - 1); }
	/* the bars overlap the window's edge by a pixel, so their frames and the window's are one line;
	   the vertical one's top is the ruler's (or the strip's) bottom line */
	if (vbar) { vbar->left = r - BARW + 1; vbar->top = t - 1; vbar->right = r + 1; vbar->bottom = b - (BARW - 2); }
	if (hbar) { hbar->left = _mleft(obj) + STATUSW - 1; hbar->top = b - BARW + 1; hbar->right = r - (BARW - 2); hbar->bottom = b + 1; }
	if (status) { status->left = _mleft(obj); status->top = b - BARW + 2; status->right = _mleft(obj) + STATUSW - 1; status->bottom = b; }
}

static int zoom_dpi(struct qv_data *d, Object *obj)
{
	int dpi;
	if (d->zoom > 0)
		dpi = 72 * d->zoom / 100;
	else {
		/* fit: the widest page with the desk either side */
		long w = 0;
		u32 k;
		Rect pr;
		parts(obj, &pr, NULL, NULL, NULL);
		for (k = 0; k < qd.lay->npages; k++)
			if (lay_page(qd.lay, k)->width > w)
				w = lay_page(qd.lay, k)->width;
		dpi = w ? (int)((long)(pr.right - pr.left - 2 * GAP) * 1440 / w) : 72;
	}
	return dpi < 18 ? 18 : dpi > 288 ? 288 : dpi;
}

/* a page's top left in document pixels; the document's size */
static void page_at(struct qv_data *d, Object *obj, u32 k, long *x, long *y)
{
	Rect pr;
	long top = GAP, wide = 0;
	u32 i;
	parts(obj, &pr, NULL, NULL, NULL);
	for (i = 0; i < qd.lay->npages; i++)
		if (page_w(i, d->dpi) > wide)
			wide = page_w(i, d->dpi);
	for (i = 0; i < k && i < qd.lay->npages; i++)
		top += page_h(i, d->dpi) + GAP;
	*y = top;
	/* centred in the document's width, which is at least the view's */
	wide += 2 * GAP;
	if (wide < pr.right - pr.left)
		wide = pr.right - pr.left;
	*x = (wide - page_w(k, d->dpi)) / 2;
}

static void doc_size(struct qv_data *d, Object *obj, long *w, long *h)
{
	long x, y, wide = 0;
	u32 i, n = qd.lay->npages;
	for (i = 0; i < n; i++)
		if (page_w(i, d->dpi) > wide)
			wide = page_w(i, d->dpi);
	*w = wide + 2 * GAP;
	page_at(d, obj, n ? n - 1 : 0, &x, &y);
	*h = n ? y + page_h(n - 1, d->dpi) + GAP : GAP;
}

/* where the view shows document pixel (x, y): window coordinates (the pages' area starts below and
   right of the strip and rulers) */
static long win_x(struct qv_data *d, Object *obj, long x)
{
	short l;
	chrome(obj, NULL, NULL, NULL, NULL, &l, NULL);
	return l + x - d->sx;
}

static long win_y(struct qv_data *d, Object *obj, long y)
{
	short t;
	chrome(obj, NULL, NULL, NULL, NULL, NULL, &t);
	return t + y - d->sy;
}

/* ---- pages drawn ---- */

static void cache_drop(Drawn *c)
{
	free(c->rgb);
	c->rgb = NULL;
	qt_words_free(c->words);
	c->words = NULL;
}

static void cache_drop_all(struct qv_data *d)
{
	int i;
	for (i = 0; i < NCACHE; i++)
		cache_drop(&d->cache[i]);
}

/* the window's screen: one bit or more (it may have been dragged to the other screen). Pages drawn
   for the other kind are dropped */
static void mono_check(struct qv_data *d, Object *obj)
{
	int mono;
	if (!mm_win_of(obj) || !mm_win_of(obj)->macwin)
		return;
	mono = qm_port_depth(mm_win_of(obj)->macwin) == 1;
	if (mono != d->mono) {
		d->mono = mono;
		cache_drop_all(d);
	}
}

/* the kept picture of page k at the view's resolution, NULL if none */
static Drawn *cache_find(struct qv_data *d, u32 k)
{
	int i;
	for (i = 0; i < NCACHE; i++)
		if (d->cache[i].rgb && d->cache[i].page == k && d->cache[i].dpi == d->dpi && d->cache[i].mono == d->mono) {
			d->cache[i].used = ++d->clock;
			return &d->cache[i];
		}
	return NULL;
}

/* a point inside the view's box */
static int inside(Object *obj, int x, int y)
{
	return x >= _mleft(obj) && x < _mleft(obj) + _mwidth(obj) && y >= _mtop(obj) && y < _mtop(obj) + _mheight(obj);
}

/* Page k drawn now if its picture is missing or older than the document; the rows that changed
   (for a picture that was already there) in *y0..*y1, all of them for a new one. NULL if out of
   memory. Drawing a page takes long on a 68030 (a second or so), so the watch shows meanwhile. */
static Drawn *page_drawn(struct qv_data *d, u32 k, long *y0, long *y1)
{
	Drawn *c = cache_find(d, k), *old = c;
	unsigned char *rgb;
	unsigned long t0;
	u32 w, h;
	int i;
	QtWords *words = NULL;
	if (y0) { *y0 = 0; *y1 = -1; }
	if (c && c->ver == qd.doc->ver)
		return c;
	d->nsl = -1;                /* (the selection's lines are placed by where the page's words are drawn) */
	set_watch_cursor(1);
	t0 = qm_ticks();
	/* the text in the Mac's screen fonts (mac/qm_qdtext.c), or smooth as the PDF has it */
	rgb = smooth_text ? pdf_page_rgb(qd.lay, k, d->dpi, &w, &h) : qt_page_rgb(qd.lay, k, d->dpi, d->mono, &w, &h, &words);
	set_watch_cursor(0);
	/* the log says how long a page takes: the measure of whether a Mac is fast enough */
	mm_log("page %lu drawn at %d dpi in %lu ticks%s", (unsigned long)k + 1, d->dpi, qm_ticks() - t0, rgb ? "" : " (out of memory)");
	if (!rgb) {
		/* out of memory: give the others' room to this one and try once more */
		for (i = 0; i < NCACHE; i++)
			if (&d->cache[i] != c)
				cache_drop(&d->cache[i]);
		rgb = smooth_text ? pdf_page_rgb(qd.lay, k, d->dpi, &w, &h) : qt_page_rgb(qd.lay, k, d->dpi, d->mono, &w, &h, &words);
		if (!rgb)
			return NULL;
	}
	if (old && old->w == w && old->h == h) {
		/* the rows that differ, so only they are copied to the screen */
		long row = (long)w * 3, a = 0, b = (long)h - 1;
		while (a <= b && !memcmp(old->rgb + a * row, rgb + a * row, (size_t)row))
			a++;
		while (b >= a && !memcmp(old->rgb + b * row, rgb + b * row, (size_t)row))
			b--;
		if (y0) { *y0 = a; *y1 = b; }
	} else if (y0) {
		*y0 = 0;
		*y1 = (long)h - 1;
	}
	if (!c) {
		/* the least recently used place */
		c = &d->cache[0];
		for (i = 1; i < NCACHE; i++)
			if (!d->cache[i].rgb || (c->rgb && d->cache[i].used < c->used))
				c = &d->cache[i];
	}
	free(c->rgb);
	qt_words_free(c->words);
	c->rgb = rgb;
	c->words = words;
	c->mono = d->mono;
	c->page = k;
	c->w = w;
	c->h = h;
	c->dpi = d->dpi;
	c->ver = qd.doc->ver;
	c->used = ++d->clock;
	return c;
}

/* ---- the selection and the caret ---- */

static int has_sel(void)
{
	return pos_cmp(qd.anchor, qd.caret) != 0;
}

/* the kept picture of page k when it shows the document as it is now (not counted as a use) */
static Drawn *cache_now(struct qv_data *d, u32 k)
{
	int i;
	for (i = 0; i < NCACHE; i++)
		if (d->cache[i].rgb && d->cache[i].page == k && d->cache[i].dpi == d->dpi && d->cache[i].mono == d->mono &&
		    d->cache[i].ver == qd.doc->ver)
			return &d->cache[i];
	return NULL;
}

/* where the caret for p is: from the layout, then between the letters as QuickDraw drew them */
static void caret_px(struct qv_data *d, Pos p, u32 *page, long *x, long *y, long *h)
{
	i32 tx, ty, th;
	Drawn *c;
	lay_caret(qd.lay, p, page, &tx, &ty, &th);
	*x = px(tx, d->dpi);
	*y = px(ty, d->dpi);
	*h = px(th, d->dpi);
	if (*h < 1)
		*h = 1;
	if ((c = cache_now(d, *page)) && c->words)
		*x = qt_map_x(c->words, *x, *y, *h);
}

static void sel_now(struct qv_data *d, Sel *s)
{
	Pos a = qd.anchor, b = qd.caret;
	s->on = has_sel();
	if (!s->on)
		return;
	if (pos_cmp(a, b) > 0) {
		Pos t = a;
		a = b;
		b = t;
	}
	caret_px(d, a, &s->pa, &s->xa, &s->ya, &s->ha);
	caret_px(d, b, &s->pb, &s->xb, &s->yb, &s->hb);
}

/* the selection's lines from a to b: each line's part, from its first selected character to its last
   (a paragraph's end shown as a little more, as Word and MacWrite do); a line whose end can't be placed
   (a soft break: its end is the next line's start) goes to the column's right edge */
#define MAXSELLINES 4000
#define MAXSPANS 16                 /* selected parts on one row (a table's cells side by side) */
static void sel_lines(struct qv_data *d, Pos a, Pos b)
{
	Pos p = a;
	const PageSetup *ps;
	int guard = 0;
	if (d->nsl >= 0 && !pos_cmp(a, d->sl_a) && !pos_cmp(b, d->sl_b) && d->sl_ver == qd.doc->ver && d->sl_dpi == d->dpi)
		return;
	d->sl_a = a;
	d->sl_b = b;
	d->sl_ver = qd.doc->ver;
	d->sl_dpi = d->dpi;
	d->nsl = 0;
	d->sl_hint = 0;
	lay_update(qd.lay);
	while (pos_cmp(p, b) < 0 && guard++ < MAXSELLINES) {
		Pos ls = lay_line_start(qd.lay, p), le = lay_line_end(qd.lay, p), from, to, next;
		u32 pg, pg2;
		long x, y, h, x2, y2, h2;
		SelLine *l;
		int para_end;
		from = pos_cmp(p, ls) > 0 ? p : ls;
		to = pos_cmp(le, b) < 0 ? le : b;
		if (d->nsl == d->capsl) {
			int nc = d->capsl ? d->capsl * 2 : 64;
			SelLine *n = realloc(d->sl, (size_t)nc * sizeof *n);
			if (!n)
				break;
			d->sl = n;
			d->capsl = nc;
		}
		caret_px(d, from, &pg, &x, &y, &h);
		caret_px(d, to, &pg2, &x2, &y2, &h2);
		l = &d->sl[d->nsl++];
		l->page = pg;
		l->y = y;
		l->h = h;
		l->x0 = x;
		para_end = to.off >= qd.doc->p[to.para]->len && pos_cmp(to, b) < 0;
		if (pg2 != pg || y2 != y) {
			ps = lay_page(qd.lay, pg);
			l->x1 = px(ps->width - ps->right, d->dpi);
		} else
			l->x1 = x2 + (para_end ? h / 3 + 1 : 0);
		if (l->x1 < l->x0)
			l->x1 = l->x0;
		/* the next line */
		if (le.off >= qd.doc->p[le.para]->len) {
			if (le.para + 1 >= qd.doc->np)
				break;
			next.para = le.para + 1;
			next.off = 0;
		} else {
			next = le;
			if (!pos_cmp(lay_line_start(qd.lay, next), ls))
				next = pos_right(qd.doc, next);      /* (the end is still this line's: one on) */
		}
		if (pos_cmp(next, p) <= 0)
			break;
		p = next;
	}
}

/* the parts of row y of page k the selection covers: [x0[i], x1[i]), how many (at most max): a table's
   cells or a page's columns put several lines side by side */
static int sel_span(struct qv_data *d, const Sel *s, u32 k, long y, long *x0, long *x1, int max)
{
	int i, n, m = 0, at = -1;
	if (!s->on || k < s->pa || k > s->pb)
		return 0;
	{
		Pos a = qd.anchor, b = qd.caret;
		if (pos_cmp(a, b) > 0) {
			Pos t = a;
			a = b;
			b = t;
		}
		sel_lines(d, a, b);
	}
	n = d->nsl;
#define ON_ROW(l) ((l)->page == k && y >= (l)->y && y < (l)->y + (l)->h && (l)->x1 > (l)->x0)
	if (n <= 400) {
		/* (a selection of a few pages: every line looked at) */
		for (i = 0; i < n && m < max; i++)
			if (ON_ROW(&d->sl[i])) {
				x0[m] = d->sl[i].x0;
				x1[m++] = d->sl[i].x1;
			}
		return m;
	}
	/* a long one: rows come in order, so the search starts where the last one ended; the lines next
	   to the one found in the document's order that share its row come with it (a table's cells) */
	if (d->sl_hint >= n)
		d->sl_hint = 0;
	for (i = 0; i < n; i++)
		if (ON_ROW(&d->sl[(d->sl_hint + i) % n])) {
			at = (d->sl_hint + i) % n;
			break;
		}
	if (at < 0)
		return 0;
	d->sl_hint = at;
	while (at > 0 && ON_ROW(&d->sl[at - 1]))
		at--;
	for (; at < n && m < max && ON_ROW(&d->sl[at]); at++) {
		x0[m] = d->sl[at].x0;
		x1[m++] = d->sl[at].x1;
	}
	return m;
#undef ON_ROW
}

/* ---- copying to the window ---- */

int qm_port_depth(void *port)
{
	/* a CGrafPort's portVersion (offset 6) has its two top bits set; its pixel map's pixelSize
	   (offset 32 of the PixMap) is the depth */
	if ((*(unsigned short *)((char *)port + 6) & 0xC000) == 0xC000) {
		char **pm = *(char ***)((char *)port + 2);
		return *(short *)(*pm + 32);
	}
	return 1;
}

static int gw_ready(struct qv_data *d, int w)
{
	Rect b;
	if (d->gw && d->gw_w >= w)
		return 1;
	if (d->gw)
		qm_disposegworld(d->gw);
	d->gw = NULL;
	/* made once, wide enough for a screen's width (a band of 1280 pixels is 160 KB), so that it
	   is not made again for every page width and the heap is not cut up by it */
	if (w < 1280)
		w = 1280;
	b.left = 0; b.top = 0; b.right = (short)w; b.bottom = BAND;
	if (qm_newgworld(&d->gw, 32, &b) != 0 || !d->gw) {
		mm_log("no offscreen GWorld %d pixels wide (32-bit QuickDraw missing, or memory)", w);
		d->gw = NULL;
		return 0;
	}
	d->gwpm = qm_gworldpixmap(d->gw);
	d->gw_w = w;
	return 1;
}

/* Rows y0..y1 (inclusive) and columns x0..x1 of page k, as drawn now, to the window: converted
   into the GWorld a band at a time (the selection and the caret mixed in) and copied. The port
   is the window's, its clip the page area. */
static void blit(struct qv_data *d, Object *obj, u32 k, long x0, long x1, long y0, long y1)
{
	Drawn *c = cache_find(d, k);
	void *port = mm_win_of(obj)->macwin;
	int depth = qm_port_depth(port), invert;
	unsigned short hr, hg, hb;
	long px0, py0, y;
	Sel s;
	u32 ck = 0;
	long cx = 0, cy = 0, ch = 0;
	int caret = 0;
	if (!c)
		return;
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 >= (long)c->w) x1 = (long)c->w - 1;
	if (y1 >= (long)c->h) y1 = (long)c->h - 1;
	if (x0 > x1 || y0 > y1 || !gw_ready(d, (int)(x1 - x0 + 1)))
		return;
	page_at(d, obj, k, &px0, &py0);
	sel_now(d, &s);
	if (!s.on && d->caret_on) {
		caret_px(d, qd.caret, &ck, &cx, &cy, &ch);
		caret = ck == k;
	}
	/* the selection: in the highlight colour (multiplied in, so black text stays black), or
	   inverted where the highlight is black or white or the screen has one bit */
	hr = LM_HILITERGB[0] >> 8; hg = LM_HILITERGB[1] >> 8; hb = LM_HILITERGB[2] >> 8;
	invert = depth == 1 || (hr + hg + hb < 0x60) || (hr > 0xF0 && hg > 0xF0 && hb > 0xF0);
	/* One bit per pixel: the greys of smoothed text edges, dithered as they are, make letters
	   speckled and thin. Each level is stretched first (up to 72 black, from 200 white, the
	   rest spread between), so text comes out solid and pictures keep their dithered shades. */
	if (depth == 1 && !ink_ready) {
		int v;
		for (v = 0; v < 256; v++)
			ink[v] = (unsigned char)(v <= 72 ? 0 : v >= 200 ? 255 : (v - 72) * 255 / (200 - 72));
		ink_ready = 1;
	}
	ForeColor(33);              /* blackColor, whiteColor: CopyBits colours by them */
	BackColor(30);
	for (y = y0; y <= y1; y += BAND) {
		long n = y1 - y + 1 > BAND ? BAND : y1 - y + 1, r, i;
		unsigned char *base;
		long rowb;
		Rect sr, dr;
		if (!qm_lockpixels(d->gwpm)) {
			mm_log("the GWorld's pixels could not be locked");
			return;
		}
		base = qm_pixbaseaddr(d->gwpm);
		rowb = *(unsigned short *)((char *)*d->gwpm + 4) & 0x3FFF;
		for (r = 0; r < n; r++) {
			const unsigned char *sp = c->rgb + ((y + r) * (long)c->w + x0) * 3;
			unsigned long *dp = (unsigned long *)(base + r * rowb);
			long sx0[MAXSPANS], sx1[MAXSPANS];
			int sel = sel_span(d, &s, k, y + r, sx0, sx1, MAXSPANS), j, in;
			for (i = x0; i <= x1; i++, sp += 3) {
				unsigned long R = sp[0], G = sp[1], B = sp[2];
				if (depth == 1) {
					R = ink[R]; G = ink[G]; B = ink[B];
				}
				for (j = in = 0; j < sel && !in; j++)
					in = i >= sx0[j] && i < sx1[j];
				if (in) {
					if (invert) {
						R ^= 0xFF; G ^= 0xFF; B ^= 0xFF;
					} else {
						R = R * hr / 255; G = G * hg / 255; B = B * hb / 255;
					}
				}
				*dp++ = (R << 16) | (G << 8) | B;
			}
			if (caret && cx >= x0 && cx <= x1 && y + r >= cy && y + r < cy + ch)
				((unsigned long *)(base + r * rowb))[cx - x0] = 0;
		}
		sr.left = 0; sr.top = 0; sr.right = (short)(x1 - x0 + 1); sr.bottom = (short)n;
		dr.left = (short)win_x(d, obj, px0 + x0); dr.top = (short)win_y(d, obj, py0 + y);
		dr.right = (short)(dr.left + sr.right); dr.bottom = (short)(dr.top + n);
		CopyBits(*d->gwpm, (char *)port + 2, &sr, &dr, depth <= 8 ? DITHERCOPY : SRCCOPY, NULL);
		qm_unlockpixels(d->gwpm);
	}
}

/* the clip: the page area only (the scroll bars and the page box are drawn apart); restored with
   clip_end */
static void *clip_pages(Object *obj)
{
	void *save = NewRgn();
	Rect pr;
	SetPort(mm_win_of(obj)->macwin);
	GetClip(save);
	parts(obj, &pr, NULL, NULL, NULL);
	ClipRect(&pr);
	return save;
}

static void clip_end(void *save)
{
	SetClip(save);
	DisposeRgn(save);
}

/* the desk and the pages inside window rectangle area (window coordinates): pages drawn first
   where their pictures are missing or old */
static void draw_area(struct qv_data *d, Object *obj, const Rect *area)
{
	void *port = mm_win_of(obj)->macwin;
	Rect pr, r;
	u32 k;
	parts(obj, &pr, NULL, NULL, NULL);
	r = *area;
	if (r.left < pr.left) r.left = pr.left;
	if (r.top < pr.top) r.top = pr.top;
	if (r.right > pr.right) r.right = pr.right;
	if (r.bottom > pr.bottom) r.bottom = pr.bottom;
	if (r.left >= r.right || r.top >= r.bottom)
		return;
	for (k = 0; k < qd.lay->npages; k++) {
		long x, y, w = page_w(k, d->dpi), h = page_h(k, d->dpi), wx, wy;
		Rect pg, part;
		page_at(d, obj, k, &x, &y);
		wx = win_x(d, obj, x);
		wy = win_y(d, obj, y);
		if (wy > r.bottom)
			break;
		if (wy + h < r.top || wx > r.right || wx + w < r.left)
			continue;
		pg.left = (short)wx; pg.top = (short)wy; pg.right = (short)(wx + w); pg.bottom = (short)(wy + h);
		part.left = pg.left > r.left ? pg.left : r.left;
		part.top = pg.top > r.top ? pg.top : r.top;
		part.right = pg.right < r.right ? pg.right : r.right;
		part.bottom = pg.bottom < r.bottom ? pg.bottom : r.bottom;
		if (part.left < part.right && part.top < part.bottom) {
			if (!page_drawn(d, k, NULL, NULL))
				mm_fill(port, &part, MM_RGB(0xFF, 0xFF, 0xFF));
			blit(d, obj, k, part.left - wx, part.right - 1 - wx, part.top - wy, part.bottom - 1 - wy);
		}
	}
	/* the desk: what is left of r around the pages, a band at a time between their tops */
	{
		Rect band;
		long top = r.top;
		for (k = 0; k <= qd.lay->npages && top < r.bottom; k++) {
			long x, y, wy, bottom;
			if (k < qd.lay->npages) {
				page_at(d, obj, k, &x, &y);
				wy = win_y(d, obj, y);
				bottom = wy;
			} else {
				x = 0;
				wy = r.bottom;
				bottom = r.bottom;
			}
			if (bottom > top) {
				band.left = r.left; band.right = r.right;
				band.top = (short)top; band.bottom = (short)(bottom < r.bottom ? bottom : r.bottom);
				mm_fill(port, &band, DESK);
			}
			if (k < qd.lay->npages) {
				long wx = win_x(d, obj, x), w = page_w(k, d->dpi), pb = wy + page_h(k, d->dpi);
				long t = wy > r.top ? wy : r.top, b = pb < r.bottom ? pb : r.bottom;
				if (b > t) {
					band.top = (short)t; band.bottom = (short)b;
					band.left = r.left; band.right = (short)(wx < r.right ? wx : r.right);
					if (band.right > band.left)
						mm_fill(port, &band, DESK);
					band.left = (short)(wx + w > r.left ? wx + w : r.left); band.right = r.right;
					if (band.right > band.left)
						mm_fill(port, &band, DESK);
				}
				top = pb > top ? pb : top;
			}
		}
	}
}

/* the page box: "Page 2 of 5" (Guidelines p. 160: status beside the horizontal scroll bar). As in
   Word for the Mac, the page is the one at the top of the window, so it follows the scroll bar. */
static u32 page_in_view(struct qv_data *d, Object *obj)
{
	u32 k;
	long x, y;
	for (k = 0; k + 1 < qd.lay->npages; k++) {
		page_at(d, obj, k, &x, &y);
		if (y + page_h(k, d->dpi) + GAP / 2 > d->sy)
			break;
	}
	return k + 1;
}

static void draw_status(struct qv_data *d, Object *obj)
{
	void *port = mm_win_of(obj)->macwin;
	Rect st;
	char t[64];
	u32 n = qd.lay->npages ? qd.lay->npages : 1;
	u32 k = page_in_view(d, obj);
	parts(obj, NULL, NULL, NULL, &st);
	mm_fill(port, &st, MM_RGB(0xFF, 0xFF, 0xFF));
	mm_line(port, st.left, st.top - 1, st.right, st.top - 1, 0);            /* the line above it */
	mm_line(port, st.right, st.top - 1, st.right, st.bottom, 0);            /* and the bar's left edge */
	snprintf(t, sizeof t, tr("Page %lu of %lu%s"), (unsigned long)k, (unsigned long)n, "");
	mm_text(port, st.left + 6, st.bottom - 3, t, (int)strlen(t), 0, 0);
	d->status_page = k;
	d->status_of = n;
}

/* after a scroll or a new layout: the page box again if what it says has changed. Called while an
   update is being drawn, drawing outside the updated area would be clipped away; the timer draws
   the box instead, once the update is over (d->due). */
static void status_check(struct qv_data *d, Object *obj, int in_update)
{
	u32 n = qd.lay->npages ? qd.lay->npages : 1;
	if (page_in_view(d, obj) == d->status_page && n == d->status_of)
		return;
	if (!in_update) {
		draw_status(d, obj);
		return;
	}
	d->due = 1;
}

/* ---- scroll bars ---- */

static void bars_set(struct qv_data *d, Object *obj)
{
	long w, h;
	Rect pr;
	int vmax, hmax;
	if (!d->vbar)
		return;
	parts(obj, &pr, NULL, NULL, NULL);
	doc_size(d, obj, &w, &h);
	d->bar_scale = h / 30000 + 1;
	if (d->sy > h - (pr.bottom - pr.top)) d->sy = h - (pr.bottom - pr.top);
	if (d->sy < 0) d->sy = 0;
	if (d->sx > w - (pr.right - pr.left)) d->sx = w - (pr.right - pr.left);
	if (d->sx < 0) d->sx = 0;
	vmax = (int)((h - (pr.bottom - pr.top)) / d->bar_scale);
	hmax = (int)((w - (pr.right - pr.left)) / d->bar_scale);
	SetCtlMax(d->vbar, vmax > 0 ? vmax : 0);
	SetCtlValue(d->vbar, (int)(d->sy / d->bar_scale));
	SetCtlMax(d->hbar, hmax > 0 ? hmax : 0);
	SetCtlValue(d->hbar, (int)(d->sx / d->bar_scale));
}

/* a control where r says, if it is not there already (a ControlRecord's contrlRect is at 8) */
static void place_bar(void *ctl, const Rect *r)
{
	const Rect *now = (const Rect *)(*(char **)ctl + 8);
	if (now->left != r->left || now->top != r->top)
		MoveControl(ctl, r->left, r->top);
	if (now->right - now->left != r->right - r->left || now->bottom - now->top != r->bottom - r->top)
		SizeControl(ctl, r->right - r->left, r->bottom - r->top);
}

static void bars_place(struct qv_data *d, Object *obj)
{
	void *win = mm_win_of(obj)->macwin;
	Rect vr, hr;
	unsigned char e[1] = { 0 };
	parts(obj, NULL, &vr, &hr, NULL);
	if (!d->vbar) {
		d->vbar = NewControl(win, &vr, e, 1, 0, 0, 0, SCROLLBARPROC, 1);
		d->hbar = NewControl(win, &hr, e, 1, 0, 0, 0, SCROLLBARPROC, 2);
	} else {
		/* only when the window's size changed: moving a control hides it first, which adds its
		   place to the update region, and drawing again from that update would never end */
		place_bar(d->vbar, &vr);
		place_bar(d->hbar, &hr);
	}
	bars_set(d, obj);
}

/* scrolled to (nx, ny): the pixels still shown moved with ScrollRect, the rest drawn */
static void scroll_to(struct qv_data *d, Object *obj, long nx, long ny)
{
	long w, h, dx, dy;
	Rect pr;
	void *save, *upd;
	parts(obj, &pr, NULL, NULL, NULL);
	doc_size(d, obj, &w, &h);
	if (ny > h - (pr.bottom - pr.top)) ny = h - (pr.bottom - pr.top);
	if (ny < 0) ny = 0;
	if (nx > w - (pr.right - pr.left)) nx = w - (pr.right - pr.left);
	if (nx < 0) nx = 0;
	dx = d->sx - nx;
	dy = d->sy - ny;
	if (!dx && !dy)
		return;
	d->sx = nx;
	d->sy = ny;
	save = clip_pages(obj);
	if (dx > -(pr.right - pr.left) && dx < pr.right - pr.left && dy > -(pr.bottom - pr.top) && dy < pr.bottom - pr.top) {
		upd = NewRgn();
		ScrollRect(&pr, (int)dx, (int)dy, upd);
		draw_area(d, obj, RGN_BBOX((void **)upd));
		DisposeRgn(upd);
	} else
		draw_area(d, obj, &pr);
	clip_end(save);
	SetCtlValue(d->vbar, (int)(d->sy / d->bar_scale));
	SetCtlValue(d->hbar, (int)(d->sx / d->bar_scale));
	status_check(d, obj, 0);
	rulers_sync(d, obj, 0, NULL);
}

/* TrackControl's action (mm_ctl_action): the arrows and the grey parts scroll while held */
static void bar_action(void *ctl, int part)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, qv_obj);
	Rect pr;
	long step;
	int vert = ctl == d->vbar;
	parts(qv_obj, &pr, NULL, NULL, NULL);
	switch (part) {
	case inUpButton: step = -LINE; break;
	case inDownButton: step = LINE; break;
	case inPageUp: step = -((vert ? pr.bottom - pr.top : pr.right - pr.left) - LINE); break;
	case inPageDown: step = (vert ? pr.bottom - pr.top : pr.right - pr.left) - LINE; break;
	default: return;
	}
	if (vert)
		scroll_to(d, qv_obj, d->sx, d->sy + step);
	else
		scroll_to(d, qv_obj, d->sx + step, d->sy);
}

/* the caret into view: scrolled the least that shows its line with a little room */
static void follow_caret(struct qv_data *d, Object *obj)
{
	u32 k;
	long x, y, h, ppx, ppy, nx = d->sx, ny = d->sy;
	Rect pr;
	parts(obj, &pr, NULL, NULL, NULL);
	caret_px(d, qd.caret, &k, &x, &y, &h);
	page_at(d, obj, k, &ppx, &ppy);
	x += ppx;
	y += ppy;
	if (y < d->sy + LINE)
		ny = y - LINE * 2;
	else if (y + h > d->sy + (pr.bottom - pr.top) - LINE)
		ny = y + h - (pr.bottom - pr.top) + LINE * 2;
	if (x < d->sx + LINE)
		nx = x - LINE * 4;
	else if (x > d->sx + (pr.right - pr.left) - LINE)
		nx = x - (pr.right - pr.left) + LINE * 4;
	scroll_to(d, obj, nx, ny);
}

/* ---- the strip and the rulers ---- */

static void refresh(struct qv_data *d, Object *obj);
static void caret_show(struct qv_data *d, Object *obj, int on);

static int meets(const Rect *a, const Rect *b)
{
	return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

/* a wholly inside b */
static int inside_rect(const Rect *a, const Rect *b)
{
	return a->left >= b->left && a->right <= b->right && a->top >= b->top && a->bottom <= b->bottom;
}

/* The rulers for the caret now, each drawn again if it differs from what it shows (or force), as the
   caret moves, the text changes or the pages scroll. In an update (area: what it draws) a ruler in
   the area is drawn whatever it showed, and one outside it that has changed is marked for the next
   update instead: drawn now it would be clipped away and thought shown. The layout must be current:
   not while typing waits to be laid out (refresh calls this when it has). */
static void rulers_sync(struct qv_data *d, Object *obj, int force, const Rect *area)
{
	void *port;
	RulerGeom g;
	Rect h, v;
	long x, y;
	int hneed, vneed;
	if (!show_ruler || !d->shown || d->stale || !qd.lay || !mm_win_of(obj) || !(port = mm_win_of(obj)->macwin))
		return;
	lay_update(qd.lay);
	ruler_geom(qd.doc, qd.lay, qd.caret, qm_unit_pref(), &g);
	page_at(d, obj, g.page, &x, &y);
	x = win_x(d, obj, x);
	y = win_y(d, obj, y);
	chrome(obj, NULL, NULL, &h, &v, NULL, NULL);
	hneed = force || d->rgh_dpi != d->dpi || x != d->rgh_x || memcmp(&g, &d->rgh, sizeof g);
	vneed = force || d->rgv_dpi != d->dpi || y != d->rgv_y || g.page != d->rgv.page || g.pageh != d->rgv.pageh ||
	        g.mtop != d->rgv.mtop || g.mbottom != d->rgv.mbottom || g.metric != d->rgv.metric;
	SetPort(port);
	/* (a changed ruler not wholly in the update's area: all of it again from the timer) */
	if (area && hneed && !inside_rect(&h, area))
		d->due = 1;
	if (area ? meets(&h, area) : hneed) {
		qr_draw_h(port, &h, &g, x, d->dpi);
		d->rgh = g;
		d->rgh_x = x;
		d->rgh_dpi = d->dpi;
	}
	if (area && vneed && !inside_rect(&v, area))
		d->due = 1;
	if (area ? meets(&v, area) : vneed) {
		qr_draw_v(port, &v, &g, y, d->dpi);
		d->rgv = g;
		d->rgv_y = y;
		d->rgv_dpi = d->dpi;
	}
}

/* the strip and the rulers where they meet area (window coordinates), in an update or a redraw */
static void chrome_draw(struct qv_data *d, Object *obj, const Rect *area)
{
	void *port = mm_win_of(obj)->macwin;
	Rect s, c;
	chrome(obj, &s, &c, NULL, NULL, NULL, NULL);
	if (show_strip) {
		qs_layout(s.left, s.top, s.right);
		qs_draw(port, area);
	}
	if (show_ruler) {
		if (meets(&c, area))
			qr_draw_corner(port, &c);
		rulers_sync(d, obj, 0, area);
	}
}

/* a press on the horizontal ruler: the marker dragged, the change made when it is let go */
static void ruler_press(struct qv_data *d, Object *obj, int x, int y)
{
	void *port = mm_win_of(obj)->macwin;
	RulerGeom g;
	Rect h, pr;
	long px0, py0;
	int part;
	if (d->stale)
		refresh(d, obj);
	lay_update(qd.lay);
	ruler_geom(qd.doc, qd.lay, qd.caret, qm_unit_pref(), &g);
	page_at(d, obj, g.page, &px0, &py0);
	chrome(obj, NULL, NULL, &h, NULL, NULL, NULL);
	parts(obj, &pr, NULL, NULL, NULL);
	caret_show(d, obj, 0);
	part = qr_track_h(port, &h, &pr, &g, win_x(d, obj, px0), d->dpi, x, y);
	if (part && ruler_apply(qd.doc, qd.anchor.para, qd.caret.para, &qd.caret, &g, part)) {
		qd.anchor = pos_clamp(qd.doc, qd.anchor);
		mm_log("Octavo: the ruler changed the paragraph (part %d)", part);
		qv_changed(obj, 0);
	} else
		rulers_sync(d, obj, 1, NULL);       /* back to what the paragraph has */
}

/* ---- redrawing after a change ---- */

/* rows y0..y1 of page k again, in the window (clip: the pages) */
static void redraw_rows(struct qv_data *d, Object *obj, u32 k, long y0, long y1)
{
	long x, y;
	Rect r, pr;
	if (y1 < y0)
		return;
	page_at(d, obj, k, &x, &y);
	parts(obj, &pr, NULL, NULL, NULL);
	r.left = pr.left; r.right = pr.right;
	r.top = (short)(win_y(d, obj, y + y0) < pr.top ? pr.top : win_y(d, obj, y + y0));
	r.bottom = (short)(win_y(d, obj, y + y1 + 1) > pr.bottom ? pr.bottom : win_y(d, obj, y + y1 + 1));
	if (r.top < r.bottom)
		blit(d, obj, k, pr.left - win_x(d, obj, x), pr.right - 1 - win_x(d, obj, x), r.top - win_y(d, obj, y), r.bottom - 1 - win_y(d, obj, y));
}

/* the rows between two positions' lines (both lines too), on every page they cross */
static void redraw_between(struct qv_data *d, Object *obj, Pos a, Pos b)
{
	u32 ka, kb, k;
	long xa, ya, ha, xb, yb, hb;
	caret_px(d, a, &ka, &xa, &ya, &ha);
	caret_px(d, b, &kb, &xb, &yb, &hb);
	if (ka > kb || (ka == kb && ya > yb)) {
		u32 t = ka; long ty = ya, th = ha;
		ka = kb; ya = yb; ha = hb;
		kb = t; yb = ty; hb = th;
	}
	for (k = ka; k <= kb; k++)
		redraw_rows(d, obj, k, k == ka ? ya : 0, k == kb ? yb + hb - 1 : page_h(k, d->dpi) - 1);
}

/* where the selection is drawn now, noted (hl_) */
static void hl_note(struct qv_data *d)
{
	Sel s;
	sel_now(d, &s);
	d->hl_on = s.on;
	if (s.on) {
		d->hl_pa = s.pa;
		d->hl_y0 = s.ya;
		d->hl_pb = s.pb;
		d->hl_y1 = s.yb + s.hb - 1;
	}
}

/* After a relayout with a selection: its rows where it was drawn and where it is now, drawn again.
   A format change (Bold, an alignment) moves the text under a selection, but rows of the page that
   are blank before and after do not change, and would keep the old highlight. */
static void hl_redraw(struct qv_data *d, Object *obj)
{
	u32 k;
	if (d->hl_on)
		for (k = d->hl_pa; k <= d->hl_pb && k < qd.lay->npages; k++)
			redraw_rows(d, obj, k, k == d->hl_pa ? d->hl_y0 : 0, k == d->hl_pb ? d->hl_y1 : page_h(k, d->dpi) - 1);
	if (has_sel())
		redraw_between(d, obj, qd.anchor, qd.caret);
	hl_note(d);
}

/* The document changed (or only the selection): laid out, the visible pages drawn again, the
   rows that changed copied. Typing calls this once the keys stop coming (the timer), so a burst
   of typing costs one drawing of the page, not one per key. */
static void refresh(struct qv_data *d, Object *obj)
{
	Rect pr;
	void *save;
	u32 k;
	int dpi;
	if (!d->shown || !mm_win_of(obj) || !mm_win_of(obj)->macwin)
		return;
	lay_update(qd.lay);
	mono_check(d, obj);
	dpi = zoom_dpi(d, obj);
	if (dpi != d->dpi) {
		d->dpi = dpi;
		cache_drop_all(d);
	}
	bars_set(d, obj);
	if (d->follow)
		follow_caret(d, obj);
	d->follow = 0;
	parts(obj, &pr, NULL, NULL, NULL);
	save = clip_pages(obj);
	for (k = 0; k < qd.lay->npages; k++) {
		long x, y, y0, y1;
		page_at(d, obj, k, &x, &y);
		if (win_y(d, obj, y) > pr.bottom)
			break;
		if (win_y(d, obj, y + page_h(k, d->dpi)) < pr.top)
			continue;
		{
			Drawn *had = cache_find(d, k);
			int same = had && had->ver == qd.doc->ver;
			if (!same && page_drawn(d, k, &y0, &y1))
				redraw_rows(d, obj, k, y0, y1);
		}
	}
	/* pages that went (the document got shorter) leave desk behind */
	{
		long w, h;
		doc_size(d, obj, &w, &h);
		if (win_y(d, obj, h) < pr.bottom) {
			Rect r = pr;
			r.top = (short)(win_y(d, obj, h) > pr.top ? win_y(d, obj, h) : pr.top);
			mm_fill(mm_win_of(obj)->macwin, &r, DESK);
		}
	}
	if (d->hl_on || has_sel())
		hl_redraw(d, obj);
	clip_end(save);
	status_check(d, obj, 0);
	d->stale = 0;
	rulers_sync(d, obj, 0, NULL);
}

/* the caret shown or hidden: its column copied again */
/* the caret taken away where it was drawn: its column copied again from the page as kept (which,
   after an edit, is still the picture the caret was drawn over) */
static void caret_erase(struct qv_data *d, Object *obj)
{
	void *save;
	d->caret_on = 0;
	if (!d->cdrawn)
		return;
	d->cdrawn = 0;
	if (!d->shown || !cache_find(d, d->cpage))
		return;
	save = clip_pages(obj);
	blit(d, obj, d->cpage, d->cx, d->cx, d->cy, d->cy + d->ch - 1);
	clip_end(save);
}

static void caret_show(struct qv_data *d, Object *obj, int on)
{
	void *save;
	if (d->caret_on == on || !d->shown)
		return;
	if (!on) {
		caret_erase(d, obj);
		return;
	}
	if (has_sel() || d->stale)
		return;
	d->caret_on = 1;
	caret_px(d, qd.caret, &d->cpage, &d->cx, &d->cy, &d->ch);
	if (!cache_find(d, d->cpage))
		return;
	d->cdrawn = 1;
	save = clip_pages(obj);
	blit(d, obj, d->cpage, d->cx, d->cx, d->cy, d->cy + d->ch - 1);
	clip_end(save);
}

/* ---- editing ---- */

static void sel_order(Pos *a, Pos *b)
{
	*a = qd.anchor;
	*b = qd.caret;
	if (pos_cmp(*a, *b) > 0) {
		Pos t = *a;
		*a = *b;
		*b = t;
	}
}

/* the selection's text gone (typing over it), the caret where it began */
static void delete_sel(void)
{
	Pos a, b;
	if (!has_sel())
		return;
	sel_order(&a, &b);
	qm_delete(a, b);                /* (marked deleted while changes are tracked) */
	qd.caret = qd.anchor = a;
}

/* the caret moved to p (shift: the selection extended to it); old: where it was, so the rows
   between are redrawn */
static void move_to(struct qv_data *d, Object *obj, Pos p, int extend)
{
	Pos oa = qd.anchor, oc = qd.caret;
	void *save;
	caret_show(d, obj, 0);
	qd.caret = p;
	if (!extend)
		qd.anchor = p;
	qm_typing_reset();
	save = clip_pages(obj);
	if (pos_cmp(oa, oc) != 0 || has_sel()) {
		/* what was selected and what is: the rows from the first of the four to the last */
		Pos lo = oa, hi = oa, all[3];
		int i;
		all[0] = oc; all[1] = qd.anchor; all[2] = qd.caret;
		for (i = 0; i < 3; i++) {
			if (pos_cmp(all[i], lo) < 0) lo = all[i];
			if (pos_cmp(all[i], hi) > 0) hi = all[i];
		}
		if (extend && pos_cmp(oa, qd.anchor) == 0)
			redraw_between(d, obj, oc, qd.caret);    /* only the end that moved */
		else
			redraw_between(d, obj, lo, hi);
	}
	clip_end(save);
	hl_note(d);
	d->blink_at = qm_ticks() + LM_CARETTIME;
	follow_caret(d, obj);
	caret_show(d, obj, 1);
	status_check(d, obj, 0);
	rulers_sync(d, obj, 0, NULL);
	qm_status();
}

void qv_changed(Object *view, int scroll_to_caret)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	caret_erase(d, view);
	d->stale = 1;
	d->changed_at = qm_ticks();
	if (scroll_to_caret)
		d->follow = 1;
	qm_status();
}

/* text typed: Mac Roman c as UTF-8, over the selection */
static void type_char(struct qv_data *d, Object *obj, unsigned char c)
{
	char u[4];
	int n = macroman_to_utf8(c, u);
	delete_sel();
	doc_insert(qd.doc, &qd.caret, u, (u32)n, qm_typing_fmt());
	qd.anchor = qd.caret;
	qv_changed(obj, 1);
}

static void key(struct qv_data *d, Object *obj, int c, UWORD qual)
{
	int shift = (qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0;
	int opt = (qual & IEQUALIFIER_LALT) != 0;
	Pos p = qd.caret;
	Rect pr;
	parts(obj, &pr, NULL, NULL, NULL);
	if (d->stale) {
		/* moving needs the lines where they are now */
		lay_update(qd.lay);
	}
	if (c != 0x1E && c != 0x1F)
		d->want_x = -1;
	switch (c) {
	case 0x1C:                              /* left arrow; Option: a word */
		if (has_sel() && !shift) {
			Pos a, b;
			sel_order(&a, &b);
			p = a;
		} else
			p = opt ? pos_word_left(qd.doc, p) : pos_left(qd.doc, p);
		break;
	case 0x1D:                              /* right */
		if (has_sel() && !shift) {
			Pos a, b;
			sel_order(&a, &b);
			p = b;
		} else
			p = opt ? pos_word_right(qd.doc, p) : pos_right(qd.doc, p);
		break;
	case 0x1E:                              /* up and down: on the same x; Option: the line's ends */
	case 0x1F: {
		u32 k;
		i32 x, y, h;
		if (opt) {
			p = c == 0x1E ? lay_line_start(qd.lay, p) : lay_line_end(qd.lay, p);
			break;
		}
		lay_caret(qd.lay, p, &k, &x, &y, &h);
		if (d->want_x < 0)
			d->want_x = x;
		p = lay_updown(qd.lay, p, (i32)d->want_x, c == 0x1E ? -1 : 1);
		break;
	}
	case 1:                                 /* Home and End (extended keyboard): the document's ends */
		p.para = 0;
		p.off = 0;
		break;
	case 4:
		p.para = qd.doc->np ? qd.doc->np - 1 : 0;
		p.off = qd.doc->np ? qd.doc->p[p.para]->len : 0;
		break;
	case 11:                                /* Page Up and Page Down: the view, not the caret (p. 159) */
	case 12:
		scroll_to(d, obj, d->sx, d->sy + (c == 11 ? -1 : 1) * ((pr.bottom - pr.top) - LINE));
		return;
	case 8:                                 /* Delete: the selection, or the character before */
	case 0x7F:                              /* forward delete (extended keyboard) */
	{
		CharFmt cf;
		int carry = 0;
		if (!has_sel()) {
			Pos q = c == 8 ? (opt ? pos_word_left(qd.doc, p) : pos_left(qd.doc, p))
			               : (opt ? pos_word_right(qd.doc, p) : pos_right(qd.doc, p));
			if (pos_cmp(q, p) == 0)
				return;
			/* (WordCraft #6518) Delete over one character: typing goes on in its format */
			carry = c == 8 && !opt && doc_carry_fmt(qd.doc, q, p, &cf);
			qd.anchor = q;
		}
		caret_show(d, obj, 0);
		delete_sel();
		if (carry)
			qm_typing_carry(&cf);
		qv_changed(obj, 1);
		return;
	}
	case 13:                                /* Return: a new paragraph; Shift-Return a line break */
	case 3:                                 /* Enter */
		if (has_sel() && doc_sel_picture(qd.doc, qd.anchor, qd.caret)) {
			/* (WordCraft #4126) a picture selected: Return leaves it be; Shift-Return's break goes in
			   front of it, the picture still selected */
			if (shift) {
				Pos lo = pos_cmp(qd.anchor, qd.caret) < 0 ? qd.anchor : qd.caret;
				caret_show(d, obj, 0);
				qd.caret = lo;
				doc_insert(qd.doc, &qd.caret, "\v", 1, qm_typing_fmt());
				qd.anchor = qd.caret;
				qd.caret.off += 4;
				qv_changed(obj, 1);
			}
			return;
		}
		caret_show(d, obj, 0);
		delete_sel();
		doc_insert(qd.doc, &qd.caret, shift ? "\v" : "\n", 1, qm_typing_fmt());
		qd.anchor = qd.caret;
		qv_changed(obj, 1);
		return;
	case 9:
		caret_show(d, obj, 0);
		/* in a table: to the next cell (Shift: the one before), a new row after the last, as Word does;
		   Option-Tab types a tab there */
		if (!opt && in_table(&qd.doc->p[qd.caret.para]->pf)) {
			Pos c = qd.caret;
			if (tbl_next_cell(qd.doc, &c, shift ? -1 : 1) ||
			    (!shift && tbl_row_insert(qd.doc, &c, 1) && tbl_next_cell(qd.doc, &c, 1))) {
				qd.caret = qd.anchor = c;
				qv_changed(obj, 1);
			} else
				SysBeep(1);
			return;
		}
		type_char(d, obj, '\t');
		return;
	case 27:
	case 16:                                /* Escape, function keys: nothing */
		return;
	default:
		if (c >= 0x20) {
			caret_show(d, obj, 0);
			type_char(d, obj, (unsigned char)c);
		}
		return;
	}
	move_to(d, obj, p, shift);
}

/* a click on the pages: the position under it, or -1 for the desk */
static int hit(struct qv_data *d, Object *obj, int mx, int my, Pos *p)
{
	u32 k;
	for (k = 0; k < qd.lay->npages; k++) {
		long x, y;
		page_at(d, obj, k, &x, &y);
		x = win_x(d, obj, x);
		y = win_y(d, obj, y);
		if (my >= y && my < y + page_h(k, d->dpi) + GAP) {
			Drawn *c = cache_now(d, k);
			long ux = mx - x;
			if (c && c->words)
				ux = qt_unmap_x(c->words, ux, my - y);      /* the letter as drawn, to the layout's place */
			*p = lay_hit(qd.lay, k, (i32)(ux * 1440 / d->dpi), (i32)((my - y) * 1440 / d->dpi));
			return 1;
		}
	}
	return 0;
}

/* a word's start and end around p: letters, digits and anything not ASCII (UTF-8 bytes) */
static void word_at(Pos p, Pos *a, Pos *b)
{
	const Para *pa = qd.doc->p[p.para];
	u32 s = p.off, e = p.off;
#define WORDCH(c) ((unsigned char)(c) >= 0x80 || ((c) >= '0' && (c) <= '9') || ((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z') || (c) == '\'')
	while (s > 0 && WORDCH(pa->t[s - 1]))
		s--;
	while (e < pa->len && WORDCH(pa->t[e]))
		e++;
#undef WORDCH
	a->para = b->para = p.para;
	a->off = s;
	b->off = e;
}

static void click(struct qv_data *d, Object *obj, struct IntuiMessage *im)
{
	void *win = mm_win_of(obj)->macwin, *ctl = NULL;
	Point pt;
	long lp;
	int part;
	Pos p;
	pt.h = im->MouseX;
	pt.v = im->MouseY;
	{
		/* the strip, the tab kind box, the rulers */
		Rect s, c, h, v;
		chrome(obj, &s, &c, &h, &v, NULL, NULL);
#define IN(r) (pt.h >= (r).left && pt.h < (r).right && pt.v >= (r).top && pt.v < (r).bottom)
		if (IN(s)) {
			if (d->stale)
				refresh(d, obj);
			qs_click(win, pt.h, pt.v);
			return;
		}
		if (IN(c)) {
			qr_click_corner(win, &c);
			return;
		}
		if (IN(h)) {
			ruler_press(d, obj, pt.h, pt.v);
			return;
		}
		if (IN(v))
			return;
#undef IN
	}
	lp = ((long)pt.v << 16) | (unsigned short)pt.h;
	part = FindControl(lp, win, &ctl);
	if (ctl && (ctl == d->vbar || ctl == d->hbar)) {
		if (part == inThumb) {
			if (TrackControl(ctl, lp, NULL)) {
				long v = (long)GetCtlValue(ctl) * d->bar_scale;
				if (ctl == d->vbar)
					scroll_to(d, obj, d->sx, v);
				else
					scroll_to(d, obj, v, d->sy);
			}
		} else if (part) {
			mm_ctl_action = bar_action;
			TrackControl(ctl, lp, (void *)pas_ctl_action);
			mm_ctl_action = NULL;
		}
		return;
	}
	if (d->stale)
		refresh(d, obj);
	if (!hit(d, obj, im->MouseX, im->MouseY, &p))
		return;
	/* a second click on the same place soon after: the word (Guidelines p. 236) */
	if (qm_ticks() - d->last_click < LM_DOUBLETIME && pos_cmp(p, d->last_click_pos) == 0) {
		Pos a, b;
		word_at(p, &a, &b);
		qd.anchor = a;
		move_to(d, obj, b, 1);
		d->last_click = 0;
		return;
	}
	d->last_click = qm_ticks();
	d->last_click_pos = p;
	move_to(d, obj, p, (im->Qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0);
	d->dragging = 1;
}

static void drag(struct qv_data *d, Object *obj, int mx, int my)
{
	Pos p;
	Rect pr;
	parts(obj, &pr, NULL, NULL, NULL);
	/* past the top or bottom: scrolled that way while the button is held */
	if (my < pr.top)
		scroll_to(d, obj, d->sx, d->sy - LINE);
	else if (my >= pr.bottom)
		scroll_to(d, obj, d->sx, d->sy + LINE);
	if (hit(d, obj, mx, my, &p) && pos_cmp(p, qd.caret) != 0)
		move_to(d, obj, p, 1);
}

/* ---- the class ---- */

/* the pages' area r drawn from the pictures kept (drawing any that are old), clipped to it */
static void save_clip_and_draw(struct qv_data *d, Object *obj, const Rect *r)
{
	void *save = clip_pages(obj);
	caret_erase(d, obj);
	draw_area(d, obj, r);
	clip_end(save);
	hl_note(d);
}

/* the timer, ten times a second: draws what typing changed once the keys pause, blinks the caret */
static void tick(struct qv_data *d, Object *obj)
{
	EventRecord ev;
	unsigned long now = qm_ticks();
	if (!d->shown)
		return;
	if (d->dragging) {
		Point m;
		if (!StillDown()) {
			d->dragging = 0;
		} else {
			SetPort(mm_win_of(obj)->macwin);
			GetMouse(&m);
			drag(d, obj, m.h, m.v);
		}
	}
	if (d->due_all && !d->stale) {
		Rect pr;
		d->due_all = 0;
		parts(obj, &pr, NULL, NULL, NULL);
		save_clip_and_draw(d, obj, &pr);
	}
	if (d->due && !d->stale) {
		d->due = 0;
		d->rgh_dpi = d->rgv_dpi = 0;
		rulers_sync(d, obj, 0, NULL);
		status_check(d, obj, 0);
	}
	if (d->stale) {
		/* keys still waiting: they are taken first, unless the page has not shown for a second */
		if (EventAvail(0x0028 /* keyDownMask | autoKeyMask */, &ev) && now - d->changed_at < 60)
			return;
		refresh(d, obj);
		d->blink_at = now + LM_CARETTIME;
		caret_show(d, obj, 1);
		return;
	}
	if ((long)(now - d->blink_at) >= 0) {
		caret_show(d, obj, !d->caret_on);
		d->blink_at = now + LM_CARETTIME;
	}
}

/* the Help Manager's HMGetBalloons (_Pack14, selector 3): Show Balloons chosen in the Help menu */
static int balloons_on(void)
{
	unsigned char r;
	__asm__ volatile("subq.l #2,%%sp\n\tmoveq #3,%%d0\n\t.short 0xA830\n\tmove.b (%%sp)+,%0"
	                 : "=d"(r) : : "d0", "d1", "d2", "a0", "a1", "cc", "memory");
	return r != 0;
}

/* the Help Manager (_Pack14): HMShowBalloon with a string (khmmString) at tip, alt the hot rectangle (global
   coordinates); HMRemoveBalloon */
static short hm_show(const void *msg, long tip, const Rect *alt)
{
	short r;
	__asm__ volatile("subq.l #2,%%sp\n\t"
	                 "move.l %1,-(%%sp)\n\t"          /* aHelpMsg */
	                 "move.l %2,-(%%sp)\n\t"          /* tip */
	                 "move.l %3,-(%%sp)\n\t"          /* alternateRect */
	                 "clr.l -(%%sp)\n\t"              /* tipProc */
	                 "clr.w -(%%sp)\n\t"              /* theProc */
	                 "clr.w -(%%sp)\n\t"              /* variant */
	                 "clr.w -(%%sp)\n\t"              /* method: kHMRegularWindow */
	                 "move.w #0x0B01,%%d0\n\t"
	                 ".short 0xA830\n\t"
	                 "move.w (%%sp)+,%0"
	                 : "=d"(r) : "d"(msg), "d"(tip), "d"(alt) : "d0", "d1", "d2", "a0", "a1", "cc", "memory");
	return r;
}
static void hm_remove(void)
{
	__asm__ volatile("subq.l #2,%%sp\n\tmove.w #0x0002,%%d0\n\t.short 0xA830\n\taddq.l #2,%%sp"
	                 : : : "d0", "d1", "d2", "a0", "a1", "cc", "memory");
}

/* Balloon Help over the strip (Guidelines pp. 316-325): while Show Balloons is on, the item under the
   pointer named in a balloon, taken away when the pointer leaves it */
static void strip_balloon(Object *obj, int x, int y)
{
	static Rect shown_box;
	static int shown;
	struct { short type; unsigned char s[256]; } msg;
	const char *t;
	Rect r;
	Point g;
	if (shown && x >= shown_box.left && x < shown_box.right && y >= shown_box.top && y < shown_box.bottom)
		return;                     /* (still over the same item) */
	if (shown) {
		hm_remove();
		shown = 0;
	}
	if (!show_strip || !balloons_on() || !(t = qs_help_at(x, y)))
		return;
	qs_help_box(&shown_box);
	msg.type = 1;                   /* khmmString */
	mac_pstr(msg.s, t);
	SetPort(mm_win_of(obj)->macwin);
	r = shown_box;
	LocalToGlobal((Point *)&r.top);
	LocalToGlobal((Point *)&r.bottom);
	g.h = (short)((r.left + r.right) / 2);
	g.v = (short)(r.bottom - 2);
	shown = hm_show(&msg, (long)g.v << 16 | (unsigned short)g.h, &r) == 0;
}

/* the pointer: the I-beam over the pages (Guidelines p. 286), the arrow elsewhere */
static void pointer(Object *obj, int x, int y)
{
	static int ibeam = -1;
	Rect pr;
	int want;
	strip_balloon(obj, x, y);
	parts(obj, &pr, NULL, NULL, NULL);
	want = x >= pr.left && x < pr.right && y >= pr.top && y < pr.bottom;
	if (want != ibeam) {
		if (want)
			SetCursor(*(void **)GetCursor(IBEAM_CURSOR));
		else
			InitCursor();
		ibeam = want;
	}
}

static ULONG qv_methods(struct IClass *cl, Object *obj, Msg msg);


/* A view's methods work on its own window's document: taken up for the method (an update of a window
   behind, a click), and the one that was current given back after it, so that a command whose dialog
   uncovered another window goes on with its own document (qm_main.c, "a window per document") */
DISPATCHER(qv_dispatch)
{
	Object *was = qv_obj;
	ULONG r;
	if (msg->MethodID == OM_NEW || msg->MethodID == OM_DISPOSE || obj == qv_obj)
		return qv_methods(cl, obj, msg);
	if (msg->MethodID == MUIM_QV_Tick && obj != qm_front_view())
		return 0;                   /* a window behind: no caret blinks there, nothing laid out */
	qm_view_enter(obj);
	r = qv_methods(cl, obj, msg);
	if (was && qv_obj != was)
		qm_view_enter(was);
	return r;
}

static ULONG qv_methods(struct IClass *cl, Object *obj, Msg msg)
{
	struct qv_data *d;
	switch (msg->MethodID) {
	case OM_NEW:
		if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg)))
			return 0;
		d = INST_DATA(cl, obj);
		memset(d, 0, sizeof *d);
		d->zoom = 100;
		d->dpi = 72;
		d->want_x = -1;
		d->nsl = -1;
		if (!qv_obj)
			qv_obj = obj;
		return (ULONG)obj;
	case OM_DISPOSE:
		d = INST_DATA(cl, obj);
		cache_drop_all(d);
		if (d->gw)
			qm_disposegworld(d->gw);
		free(d->sl);
		break;
	case MUIM_AskMinMax: {
		struct MUI_MinMax *mm;
		DoSuperMethodA(cl, obj, msg);
		mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
		/* room for the page number box, the bars, a little of a page; by default a US Letter
		   page's width at 100% and the screen's height (the window is clipped to the screen) */
		mm->MinWidth += STATUSW + 3 * BARW + QR_WIDTH;
		mm->MinHeight += 6 * BARW + QS_HEIGHT + QR_HEIGHT;
		mm->DefWidth += 612 + 2 * GAP + BARW + QR_WIDTH;
		mm->DefHeight += 2000;
		mm->MaxWidth += MUI_MAXMAX;
		mm->MaxHeight += MUI_MAXMAX;
		return 0;
	}
	case MUIM_Setup:
		if (!DoSuperMethodA(cl, obj, msg))
			return FALSE;
		d = INST_DATA(cl, obj);
		d->ehn.ehn_Priority = 0;
		d->ehn.ehn_Flags = 0;
		d->ehn.ehn_Object = obj;
		d->ehn.ehn_Class = cl;
		d->ehn.ehn_Events = IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_VANILLAKEY;
		mui_do(_win(obj), MUIM_Window_AddEventHandler, (ULONG)&d->ehn);
		d->ihn.ihn_Object = obj;
		d->ihn.ihn_Flags = MUIIHNF_TIMER;
		d->ihn.ihn_Method = MUIM_QV_Tick;
		d->ihn.ihn_millis = 100;
		mui_do(_app(obj), MUIM_Application_AddInputHandler, (ULONG)&d->ihn);
		return TRUE;
	case MUIM_Cleanup:
		d = INST_DATA(cl, obj);
		mui_do(_app(obj), MUIM_Application_RemInputHandler, (ULONG)&d->ihn);
		mui_do(_win(obj), MUIM_Window_RemEventHandler, (ULONG)&d->ehn);
		/* the window and its controls go with it */
		d->vbar = d->hbar = NULL;
		break;
	case MUIM_Show:
		d = INST_DATA(cl, obj);
		d->shown = 1;
		break;
	case MUIM_Hide:
		d = INST_DATA(cl, obj);
		d->shown = 0;
		break;
	case MUIM_Draw: {
		Rect pr, area;
		void *save, *port;
		DoSuperMethodA(cl, obj, msg);
		if (!(((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT))
			return 0;
		d = INST_DATA(cl, obj);
		port = mm_win_of(obj)->macwin;
		lay_update(qd.lay);
		mono_check(d, obj);
		if (zoom_dpi(d, obj) != d->dpi) {
			d->dpi = zoom_dpi(d, obj);
			cache_drop_all(d);
		}
		bars_place(d, obj);
		if (d->follow) {
			/* (scrolled without drawing: this draws everything anyway) */
			u32 k;
			long x, y, h, ppx, ppy;
			parts(obj, &pr, NULL, NULL, NULL);
			caret_px(d, qd.caret, &k, &x, &y, &h);
			page_at(d, obj, k, &ppx, &ppy);
			if (ppy + y < d->sy || ppy + y + h > d->sy + (pr.bottom - pr.top))
				d->sy = ppy + y - (pr.bottom - pr.top) / 3;
			bars_set(d, obj);
			d->follow = 0;
		}
		/* only what the update (or the caller) left drawable: the visible region's box */
		parts(obj, &pr, NULL, NULL, NULL);
		area = *RGN_BBOX(*(void ***)((char *)port + 24));      /* a GrafPort's visRgn is at 24 */
		save = clip_pages(obj);
		/* An update while an edit waited to be drawn (an alert over the window right after a command):
		   the page is drawn again into its picture here but copied only where the update is, so the
		   rest of the window is drawn from the new picture by the timer (due_all) */
		if (d->stale)
			d->due_all = 1;
		d->stale = 0;
		draw_area(d, obj, &area);
		clip_end(save);
		Draw1Control(d->vbar);
		Draw1Control(d->hbar);
		{
			Rect st;
			parts(obj, NULL, NULL, NULL, &st);
			if (st.left < area.right && area.left < st.right && st.top < area.bottom && area.top < st.bottom)
				draw_status(d, obj);
		}
		status_check(d, obj, 1);
		hl_note(d);
		chrome_draw(d, obj, &area);
		return 0;
	}
	case MUIM_HandleEvent: {
		struct IntuiMessage *im = ((struct MUIP_HandleEvent *)msg)->imsg;
		d = INST_DATA(cl, obj);
		if (!im || !d->shown)
			return 0;
		switch (im->Class) {
		case IDCMP_MOUSEBUTTONS:
			if (im->Code == 0x68 && inside(obj, im->MouseX, im->MouseY)) {
				click(d, obj, im);
				return MUI_EventHandlerRC_Eat;
			}
			if (im->Code == 0xE8)
				d->dragging = 0;
			return 0;
		case IDCMP_MOUSEMOVE:
			pointer(obj, im->MouseX, im->MouseY);
			if (d->dragging)
				drag(d, obj, im->MouseX, im->MouseY);
			return 0;
		case IDCMP_VANILLAKEY:
			ObscureCursor();
			key(d, obj, im->Code, im->Qualifier);
			return MUI_EventHandlerRC_Eat;
		}
		return 0;
	}
	case MUIM_QV_Tick:
		tick(INST_DATA(cl, obj), obj);
		return 0;

	}
	return DoSuperMethodA(cl, obj, msg);
}

struct MUI_CustomClass *qv_class(void)
{
	if (!qv_mcc)
		qv_mcc = MUI_CreateCustomClass(NULL, (CONST_STRPTR)MUIC_Area, NULL, sizeof(struct qv_data), DISPATCHER_REF(qv_dispatch));
	return qv_mcc;
}

void qv_zoom(Object *view, int percent)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	d->zoom = percent;
	d->follow = 1;
	d->caret_on = d->cdrawn = 0;    /* (everything is drawn again) */
	cache_drop_all(d);
	if (d->shown)
		MUI_Redraw(view, MADF_DRAWOBJECT);
}

/* see quill_mac.h */
void qv_current(Object *view) { qv_obj = view; }

void qv_deactivate(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	int i, keep = -1;
	if (d->caret_on && d->shown)
		caret_show(d, view, 0);
	/* the most recently used page kept, the others let go: each window's pages cost 1.4 MB at 100% */
	for (i = 0; i < NCACHE; i++)
		if (d->cache[i].rgb && (keep < 0 || d->cache[i].used > d->cache[keep].used))
			keep = i;
	for (i = 0; i < NCACHE; i++)
		if (i != keep)
			cache_drop(&d->cache[i]);
}

void qv_reset(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	cache_drop_all(d);
	qt_forget();
	d->sx = d->sy = 0;
	d->caret_on = d->cdrawn = 0;
	d->stale = 0;
	d->hl_on = 0;
	d->want_x = -1;
	if (d->shown) {
		void *port = mm_win_of(view)->macwin;
		Rect r;
		parts(view, &r, NULL, NULL, NULL);
		SetPort(port);
		InvalRect(&r);          /* the update event draws it */
		lay_update(qd.lay);     /* (laid out now, so the page box counts the pages) */
		d->status_page = 0;     /* a new document: the page box again */
		status_check(d, view, 0);
		bars_set(d, view);
	}
}

void qv_drop_caches(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	cache_drop_all(d);
}

void qv_redraw_all(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	if (d->shown) {
		Rect r;
		parts(view, &r, NULL, NULL, NULL);
		SetPort(mm_win_of(view)->macwin);
		InvalRect(&r);
	}
}

void qv_chrome(Object *view, int ribbon, int ruler)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	show_strip = ribbon;
	show_ruler = ruler;
	d->rgh_dpi = d->rgv_dpi = 0;
	if (d->shown && mm_win_of(view) && mm_win_of(view)->macwin) {
		/* the pages' area moved: the bars to their new places, and everything drawn again */
		Rect r;
		r.left = _mleft(view); r.top = _mtop(view);
		r.right = (short)(_mleft(view) + _mwidth(view)); r.bottom = (short)(_mtop(view) + _mheight(view));
		bars_place(d, view);
		SetPort(mm_win_of(view)->macwin);
		InvalRect(&r);
	}
}

void qv_smooth(Object *view, int on)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	if (smooth_text == on)
		return;
	smooth_text = on;
	cache_drop_all(d);
	if (d->shown && mm_win_of(view) && mm_win_of(view)->macwin) {
		Rect r;
		parts(view, &r, NULL, NULL, NULL);
		SetPort(mm_win_of(view)->macwin);
		InvalRect(&r);
	}
}

void qv_strip_changed(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	if (show_strip && d->shown && mm_win_of(view) && mm_win_of(view)->macwin)
		qs_update(mm_win_of(view)->macwin);
}

void qv_strip_switched(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	Rect s;
	if (!show_strip || !d->shown || !mm_win_of(view) || !mm_win_of(view)->macwin)
		return;
	chrome(view, &s, NULL, NULL, NULL, NULL, NULL);
	SetPort(mm_win_of(view)->macwin);
	InvalRect(&s);                  /* the update event draws the new strip */
}

void qv_refresh_now(Object *view)
{
	struct qv_data *d = INST_DATA(qv_mcc->mcc_Class, view);
	if (d->stale)
		refresh(d, view);
	caret_show(d, view, 1);
}
