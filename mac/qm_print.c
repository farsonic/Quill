/*
 * mac/qm_print.c - Octavo on the classic Mac OS: File > Page Setup... and Print... GPL-2.0-only, as Quill.
 *
 * Until December 2026 Octavo left printing out (docs/mac.md "Not done yet"): it drew pages for the
 * screen and for PDF only. This is the Printing Manager's way (Inside Macintosh: Imaging With
 * QuickDraw, "Printing Manager"): PrOpen; the print record (a THPrint, kept for the session so that
 * Page Setup's choices last) filled by PrintDefault and checked by PrValidate; the job dialog;
 * PrOpenDoc, then each page between PrOpenPage and PrClosePage drawn into the printer's port with
 * QuickDraw; PrCloseDoc, and PrPicFile when the driver spooled the pages (a spooling ImageWriter);
 * PrClose. The trap's glue is mac/qm_print.S.
 *
 * A page is drawn as the screen draws it, but into the printer's port: the core draws the page's
 * picture without its text (pictures, shapes, borders, shading) at the port's resolution, copied with
 * CopyBits a band at a time and only where it is not white; then each run of text is drawn with
 * QuickDraw in the Mac family that stands for the document's font, at its own size (qt_page_print,
 * mac/qm_qdtext.c), so a PostScript printer draws outlines and an ImageWriter its best bitmaps. The
 * paper's corner is the print record's rPaper (relative to the printable rectangle rPage).
 */
#include <string.h>
#include <stdlib.h>
#include "mui/mm.h"
#include "quill_mac.h"
#include "qm_mac.h"

/* the Printing Manager (mac/qm_print.S) */
void qp_open(void);
void qp_close(void);
short qp_error(void);
void qp_default(void **h);
int qp_validate(void **h);
int qp_stldialog(void **h);
int qp_jobdialog(void **h);
void *qp_opendoc(void **h, void *port, void *iobuf);
void qp_closedoc(void *port);
void qp_openpage(void *port, void *frame);
void qp_closepage(void *port);
void qp_picfile(void **h, void *port, void *iobuf, void *devbuf, void *status);
void **mac_newhandle(long size);                       /* riptide ostraps.S: NewHandleClear */

/* the print record, TPrint (120 bytes): the offsets used */
#define TP_SIZE      120
#define TP_VRES      4           /* prInfo.iVRes, iHRes: the port's dots per inch */
#define TP_HRES      6
#define TP_RPAGE     8           /* prInfo.rPage: top, left, bottom, right */
#define TP_RPAPER    16          /* rPaper, relative to rPage's origin */
#define TP_FSTPAGE   62          /* prJob.iFstPage, iLstPage: the pages asked for (1 up) */
#define TP_LSTPAGE   64
#define TP_DOCLOOP   68          /* prJob.bJDocLoop: 1 bSpoolLoop (PrPicFile prints the spool) */
#define BSPOOLLOOP   1
#define IPRABORT     128         /* the user stopped it (Command-period, or Cancel) */
#define TPRSTATUS    26          /* sizeof TPrStatus, PrPicFile's last argument */

#define BAND 32                  /* rows per CopyBits, as the page view */

void qv_drop_caches_now(void);

static void **hprint;           /* the print record, for the session */
static short tp_word(int off) { return *(short *)((char *)*hprint + off); }

static int open_printer(void)
{
	short err;
	qp_open();
	if ((err = qp_error()) != 0) {
		/* no PrClose after a PrOpen that failed: the Printing Manager has no driver file of its own
		   open then, and PrClose would close whatever resource file it names (in the testbed, after
		   a first Print with no printer chosen, the next Print took Octavo down in PrOpenPage) */
		mm_log("print: PrOpen gave %d", err);
		qm_alert(QA_STOP, "No printer is chosen. Choose one with the Chooser in the Apple menu.", NULL);
		return 0;
	}
	if (!hprint) {
		if (!(hprint = mac_newhandle(TP_SIZE))) {
			qp_close();
			qm_alert(QA_STOP, "There is not enough memory to print.", NULL);
			return 0;
		}
		qp_default(hprint);
	} else
		qp_validate(hprint);
	return 1;
}

/* see quill_mac.h */
void qm_print_setup(void)
{
	if (!open_printer())
		return;
	qp_stldialog(hprint);
	qp_close();
}

/* the picture of a page without its text: copied a band at a time through a 32-bit GWorld, only the
   rows and columns that are not white (most of a text page is), at the port's resolution */
static void *pic_port;
static void **gw_pm;
static void *gw;
static int gw_w;

static void put_picture(const unsigned char *rgb, u32 w, u32 h, short ox, short oy)
{
	long x0 = w, x1 = -1, y0 = h, y1 = -1, x, y;
	for (y = 0; y < (long)h; y++) {
		const unsigned char *p = rgb + (size_t)y * w * 3;
		for (x = 0; x < (long)w; x++, p += 3)
			if ((p[0] & p[1] & p[2]) != 255) {
				if (x < x0) x0 = x;
				if (x > x1) x1 = x;
				if (y < y0) y0 = y;
				if (y > y1) y1 = y;
			}
	}
	if (x1 < 0)
		return;                 /* nothing but text on the page */
	if (!gw || gw_w < x1 - x0 + 1) {
		Rect b;
		if (gw)
			qm_disposegworld(gw);
		gw = NULL;
		b.left = 0; b.top = 0; b.right = (short)(x1 - x0 + 1); b.bottom = BAND;
		if (qm_newgworld(&gw, 32, &b) != 0 || !gw) {
			mm_log("print: no offscreen GWorld %ld pixels wide: the page's pictures left out", x1 - x0 + 1);
			gw = NULL;
			return;
		}
		gw_pm = qm_gworldpixmap(gw);
		gw_w = (int)(x1 - x0 + 1);
	}
	ForeColor(33);              /* blackColor, whiteColor: CopyBits colours by them */
	BackColor(30);
	for (y = y0; y <= y1; y += BAND) {
		long n = y1 - y + 1 > BAND ? BAND : y1 - y + 1, r, rowb;
		unsigned char *base;
		Rect sr, dr;
		if (!qm_lockpixels(gw_pm))
			return;
		base = qm_pixbaseaddr(gw_pm);
		rowb = *(unsigned short *)((char *)*gw_pm + 4) & 0x3FFF;
		for (r = 0; r < n; r++) {
			const unsigned char *sp = rgb + ((size_t)(y + r) * w + x0) * 3;
			unsigned long *dp = (unsigned long *)(base + r * rowb);
			for (x = x0; x <= x1; x++, sp += 3)
				*dp++ = (unsigned long)sp[0] << 16 | (unsigned long)sp[1] << 8 | sp[2];
		}
		sr.left = 0; sr.top = 0; sr.right = (short)(x1 - x0 + 1); sr.bottom = (short)n;
		dr.left = (short)(ox + x0); dr.top = (short)(oy + y);
		dr.right = (short)(dr.left + sr.right); dr.bottom = (short)(dr.top + n);
		CopyBits(*gw_pm, (char *)pic_port + 2, &sr, &dr, 0, NULL);
		qm_unlockpixels(gw_pm);
	}
}

/* see quill_mac.h */
void qm_print(void)
{
	void *port;
	short err, dpi, ox, oy;
	long first, last, npages, k, done = 0;
	unsigned char status[TPRSTATUS + 2];
	void *save;
	if (!qd.lay || !qd.lay->npages)
		return;
	if (!open_printer())
		return;
	if (!qp_jobdialog(hprint)) {
		qp_close();
		return;
	}
	npages = qd.lay->npages;
	first = tp_word(TP_FSTPAGE);
	last = tp_word(TP_LSTPAGE);
	if (first < 1) first = 1;
	if (last > npages) last = npages;
	dpi = tp_word(TP_HRES) < tp_word(TP_VRES) ? tp_word(TP_HRES) : tp_word(TP_VRES);
	if (dpi < 36 || dpi > 1200)
		dpi = 72;
	ox = tp_word(TP_RPAPER + 2);      /* rPaper.left, .top: the paper's corner in the port */
	oy = tp_word(TP_RPAPER);
	mm_log("print: pages %ld to %ld of %ld at %d dpi, paper corner %d,%d, printable %d,%d-%d,%d",
	       first, last, npages, dpi, ox, oy, tp_word(TP_RPAGE + 2), tp_word(TP_RPAGE), tp_word(TP_RPAGE + 6), tp_word(TP_RPAGE + 4));
	set_watch_cursor(1);
	/* the pages the view keeps as drawn (1.4 MB each at 100%) let go: the driver's code and buffers and
	   the page being printed need the room; the view draws again what it shows */
	qv_drop_caches_now();
	GetPort(&save);
	SetPort(*(void **)0x9DE);   /* WMgrPort: a plain GrafPort current when the printer's port is made */
	port = qp_opendoc(hprint, NULL, NULL);
	if (!qp_error()) {
		for (k = first; k <= last; k++) {
			qp_openpage(port, NULL);
			if (!qp_error()) {
				SetPort(port);
				pic_port = port;
				if (qt_page_print(qd.lay, (u32)(k - 1), dpi, ox, oy, put_picture) == 0)
					done++;
			}
			qp_closepage(port);
			if (qp_error())
				break;
		}
	}
	qp_closedoc(port);
	if (*((unsigned char *)*hprint + TP_DOCLOOP) == BSPOOLLOOP && !qp_error())
		qp_picfile(hprint, NULL, NULL, NULL, status);
	err = qp_error();
	qp_close();
	SetPort(save);
	if (gw) {
		qm_disposegworld(gw);
		gw = NULL;
		gw_w = 0;
	}
	set_watch_cursor(0);
	mm_log("print: %ld pages drawn, PrError %d", done, err);
	/* the driver's own codes (below -1000: "the printer is not responding", Cancel) it has told the user
	   about already; Command-period is iPrAbort */
	if (err && err != IPRABORT && err > -1000)
		qm_alert(QA_STOP, "The document couldn't be printed.", NULL);
}
