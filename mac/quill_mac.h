/*
 * mac/quill_mac.h - Quill on the classic Mac OS: what the Mac front end's files share.
 * GPL-2.0-only, as Quill.
 *
 * The Mac build is Quill's core (core/, unchanged) with a front end of its own written in MUI,
 * which runs on the Mac through Riptide's MUI for the Mac (riptide src/mac/mui: Application,
 * Window, menus from a NewMenu strip, requesters and Standard File, all following the 1992
 * Human Interface Guidelines). The Amiga front end (amiga/) draws pages with Amiga bitmap fonts,
 * layers and graphics.library; the Mac's page view (qm_view.c) instead asks the core to draw each
 * page exactly as its PDF looks (pdf_page_rgb) and copies it to the window with CopyBits, which
 * fits it to the screen's depth, 1 to 32 bits. docs/mac.md tells the whole story.
 */
#ifndef QUILL_MAC_H
#define QUILL_MAC_H
#include "../core/doc.h"
#include "../core/layout.h"
#include "../core/fonts.h"

/* the document being edited: one window, one document */
typedef struct {
	Doc *doc;
	FontSet *fonts;             /* Quill's fonts (malloc'd: 230 KB the application file need not carry) */
	Layout *lay;
	char path[256];             /* where it was read from or last saved, Mac path; "" untitled */
	char name[64];              /* its name for the window title, Mac Roman */
	Pos caret, anchor;          /* the selection is anchor..caret (equal: none) */
	unsigned long saved_ver;    /* Doc.ver when last saved */
	short vref; long dirid;     /* the folder it was opened from or saved to by Standard File (dirid 0: not known) */
} QDoc;
extern QDoc qd;
extern char qm_appdir[256];     /* the folder Octavo is in ("Disk:Apps:Octavo:"): its Fonts and dict folders are there */

/* The commands: the menus' items and the tool strip's (mac/qm_strip.c), one number each. The strip
   never has a command of its own: every item is a menu item's number (Cornerstone, chapter 3) */
enum {
	ID_NEW = 1, ID_OPEN, ID_SAVE, ID_SAVEAS, ID_PDF, ID_ABOUT, ID_QUIT,
	ID_REDO, ID_SELALL,
	ID_PLAIN, ID_BOLD, ID_ITALIC, ID_UNDERLINE, ID_STRIKE, ID_SUPER, ID_SUB,
	ID_GROW, ID_SHRINK,
	ID_LEFT, ID_CENTER, ID_RIGHT, ID_JUSTIFY, ID_SINGLE, ID_ONEHALF, ID_DOUBLE,
	ID_ZOOMFIT, ID_ZOOM50, ID_ZOOM75, ID_ZOOM100, ID_ZOOM150, ID_ZOOM200,
	ID_CLOSEWIN,
	ID_BULLETS, ID_NUMBERS, ID_OUTDENT, ID_INDENT, ID_RIBBON, ID_RULER, ID_REVERT,
	/* Insert (mac/qm_cmds.c) */
	ID_TABLE, ID_PICTURE, ID_FOOTNOTE, ID_ENDNOTE, ID_DATE, ID_PAGENUM,
	/* Layout > Table, in core/edcmd.h's ET_ order */
	ID_ROW_ABOVE, ID_ROW_BELOW, ID_COL_LEFT, ID_COL_RIGHT, ID_DEL_ROW, ID_DEL_COL, ID_DEL_TABLE, ID_MERGE, ID_SPLIT,
	/* Layout */
	ID_PAGESETUP, ID_PORTRAIT, ID_LANDSCAPE, ID_PARAGRAPH,
	/* Edit > Find, Format > Font... */
	ID_FIND, ID_FINDAGAIN, ID_REPLACE, ID_FONTDLG,
	/* References */
	ID_TOC, ID_NEXTNOTE, ID_CAPTION, ID_BOOKMARK, ID_XREF,
	/* Review */
	ID_SPELL, ID_WORDCOUNT, ID_COMMENT, ID_PREVCOMMENT, ID_NEXTCOMMENT, ID_DELCOMMENT,
	ID_TRACK, ID_PREVCHANGE, ID_NEXTCHANGE, ID_ACCEPT, ID_REJECT, ID_ACCEPTALL, ID_REJECTALL,
	/* View > Smooth Text */
	ID_SMOOTH,
	/* File > Page Setup... (the printer's) and Print... (mac/qm_print.c) */
	ID_PRSETUP, ID_PRINT,
	ID_BREAK0 = 120,            /* + Insert > Breaks' row (NBREAKS): page, column, section next page, continuous */
	ID_SYM0 = 130,              /* + Insert > Symbol's row */
	ID_COLS0 = 160,             /* + Layout > Columns' row: one, two, three */
	ID_LINENUM0 = 165,          /* + Layout > Line Numbers' row: LN_ */
	ID_SIZE0 = 200,             /* + the Size menu's row */
	ID_FONT0 = 220,             /* + the Font menu's family (24) */
	ID_STYLE0 = 250,            /* + the Paragraph Style submenu's row */
	ID_STRIP0 = 270,            /* + View > Tool Strip's row: the strip shown (QS_) */
	/* mac/qm_more.c: the rest of the ribbon */
	ID_X_STYLES = 280, ID_X_NEWSTYLE, ID_X_UPDSTYLE, ID_X_DELSTYLE, ID_X_WATERMARK,
	ID_X_HEADER, ID_X_FOOTER, ID_X_TEXTBOX, ID_X_EQUATION,
	ID_X_SORT, ID_X_FORMULA, ID_X_ALLBORDERS, ID_X_NOBORDERS, ID_X_SHADING, ID_X_TSTYLE, ID_X_HEADERROW,
	ID_X_TEXT2TABLE, ID_X_TABLE2TEXT, ID_X_SPLITTABLE,
	ID_X_CITATION, ID_X_BIBLIO, ID_X_MARKINDEX, ID_X_INDEX, ID_X_TOF, ID_X_MARKTOA, ID_X_TOA, ID_X_UPDATE,
	ID_X_THESAURUS, ID_X_COMPARE, ID_X_RESTRICT,
	ID_X_RECIPIENTS, ID_X_MERGEFIELD, ID_X_PREVIEW, ID_X_MERGENEW, ID_X_HYPHEN,
	ID_X_DELALLCOMM, ID_X_DELRESCOMM,     /* (315, 316: Review > Delete's list, WordCraft #7818) */
	ID_X_THEME0 = 320,          /* + TH_ (8) */
	ID_X_SSET0 = 328,           /* + SS_ (6) */
	ID_X_CSET0 = 334,           /* + CS_ (8) */
	ID_X_TFONT0 = 342,          /* + TF_ (6) */
	ID_X_SPACE0 = 348,          /* + PS_ (6) */
	ID_X_PAGECOL0 = 354,        /* + 8 page colours */
	ID_X_PBORDER0 = 362,        /* + 4 page borders */
	ID_X_SHAPE0 = 366,          /* + 10 shapes */
	ID_X_CHART0 = 376,          /* + 4 charts */
	ID_UNIT0 = 380,             /* + View > Units' row: as the page, inches, centimetres */
	ID_WIN0 = 390,              /* + View > Windows' row: the open documents (MAXWIN, qm_main.c) */
	ID_LAST = 400
};
#define NBREAKS 4
/* the tool strips, one per tab of the Amiga's ribbon that the Mac has commands for */
enum { QS_HOME, QS_INSERT, QS_LAYOUT, QS_REFERENCES, QS_REVIEW, QS_NSTRIPS };

/* qm_main.c: the one answer to "can it be chosen now, is it on" that the menus' check marks and
   dimming and the strip's items all take, so they never disagree */
#define QS_ENABLED 1
#define QS_CHECKED 2
unsigned qm_state(unsigned long id);
int  qm_wcnotes_pref(void);                            /* Word Count takes in text boxes and notes (remembered) */
void qm_set_wcnotes_pref(int on);
void qm_command(unsigned long id);                     /* a menu item's command, from the strip */
#ifdef RT_PREFS_MUI_H
Object *qm_view(void);                                 /* the page view */
#endif
/* the strip's pop-up menus show the Paragraph Style, Font and Size menus' items: their first command
   and how many, and what the box shows now (the caret's style, font or size, even one not listed) */
enum { QP_STYLE, QP_FONT, QP_SIZE, QP_STRIP, QP_BREAKS, QP_SYMBOL, QP_COLUMNS, QP_LINENUM };
int  qm_popup(int which, unsigned long *first, char *now, int cap);
const char *qm_label(unsigned long id);                /* a menu item's words as the menu shows them (Mac Roman) */

/* alerts at their level (Guidelines pp. 193-196): a note informs, a caution warns before something
   that can't be undone, a stop says it can't be done. fmt has at most one %s, arg (Mac Roman) */
enum { QA_STOP, QA_NOTE, QA_CAUTION };
void qm_alert(int level, const char *fmt, const char *arg);
int  qm_get_file(char *path, int cap);                 /* Standard File's Open dialog: a full Mac path, 0 if cancelled */
int  mac_alert(int icon, const char *text, const char *const *btn, int n, int def, int cancel);   /* riptide mac_alert.c */

#ifdef QUILL_EDCMD_H
int  qc_insert_text(ESel *s, const char *text);       /* qm_cmds.c: text over the selection, tracked while changes are */
#endif
/* qm_more.c: the rest of the ribbon (styles, Design, headers and footers, objects, table tools,
   citations and indexes, thesaurus, Compare, Restrict Editing, mail merge), as qc_ for qm_cmds.c */
unsigned qx_state(unsigned long id, int *mine);
int  qx_command(unsigned long id);
const char *qx_label(unsigned long id);
void qx_menu_format(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qx_menu_insert(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qx_menu_table(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qx_menu_refs(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qx_menu_layout(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qx_menu_review(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qx_menu_file(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id));
void qm_open_doc(Doc *d);
void qm_find_window(void);                             /* qm_main.c: Edit > Find... and Replace...: the modeless window */
void qc_find(int how, const char *what_mac, const char *with_mac, int mcase, int word);   /* qm_cmds.c: 0 next, 1 replace, 2 all */
const char *qc_find_last(int with, int *mcase, int *word);
void qm_dict_path(const char *name, char *out, int cap);   /* qm_cmds.c: dict:name beside Octavo ('_' or ' ') */
int  qm_unit_pref(void);                               /* View > Units: -1 as the page, 0 inches, 1 centimetres */                              /* qm_main.c: a document made by a command, in a window of its own */

/* qm_cmds.c: the Insert, Layout, References and Review menus' commands */
unsigned qc_state(unsigned long id, int *mine);        /* qm_state for its commands (*mine: it is one of them) */
int  qc_command(unsigned long id);                     /* 1 if it was one of its commands */
int  qc_popup(int which, unsigned long *first);        /* a strip pop-up button's submenu: its first command, how many */
const char *qc_label(unsigned long id);                /* a submenu item's words, NULL if not its */
/* the menus Insert, Layout, References and Review; on a narrow menu bar References' commands in Insert's
   menu (refs_in_insert) and Layout's left to the caller, who puts them in Format's (qc_menu_layout, untitled) */
void qc_menus(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id), int refs_in_insert, int layout_in_format);
void qc_menu_layout(void (*add)(int type, const char *label, const char *key, int flags, unsigned long id), int titled);

/* qm_view.c: the page view, a MUI Area subclass (for the files that include MUI) */
#ifdef RT_PREFS_MUI_H
struct MUI_CustomClass *qv_class(void);
void qv_changed(Object *view, int scroll_to_caret);   /* the document or the selection changed: lay out, redraw */
void qv_zoom(Object *view, int percent);
void qv_reset(Object *view);                          /* a new document: back to the top, caches dropped */

/* the page view's own method: its timer (MUIM_Application_AddInputHandler), ten times a second */
#define MUIM_QV_Tick 0xFECA0001UL
void qv_redraw_all(Object *view);                     /* everything again, by an update event */
void qv_drop_caches(Object *view);                    /* the pages kept as drawn let go (memory for printing) */
void qv_current(Object *view);                        /* qd is now this view's document (qm_main.c) */
void qv_deactivate(Object *view);                     /* its window went behind: caret hidden, pages but one let go */
Object *qm_front_view(void);                          /* qm_main.c: the front document window's view */
void qm_view_enter(Object *view);                     /* qm_main.c: qd made that view's document */
void qv_chrome(Object *view, int ribbon, int ruler);   /* the tool strip and the rulers shown or not */
void qv_smooth(Object *view, int on);                 /* View > Smooth Text: the text as the PDF draws it, or QuickDraw's */
int  qm_port_depth(void *port);                       /* the bits per pixel a window is drawn in */
void qv_strip_changed(Object *view);                  /* the commands' states changed: the strip follows */
void qv_strip_switched(Object *view);                 /* another strip chosen: drawn afresh */
void qv_refresh_now(Object *view);                    /* the document laid out and drawn now (before a dialog shows it) */
#endif

/* qm_qdtext.c: a page's picture with its text drawn by QuickDraw in the Mac's screen fonts (the core
   draws the rest), as pdf_page_rgb's; mono: for a one-bit screen (all text black or white). *words:
   where each run's letters were drawn, for the caret (qt_words_free); NULL when none were */
typedef struct QtWords QtWords;
unsigned char *qt_page_rgb(Layout *L, u32 page, int dpi, int mono, u32 *w, u32 *h, QtWords **words);
void qt_words_free(QtWords *q);
/* x (page pixels) of a place in the text, on the line whose baseline is in y..y+h-1: from the
   layout's to where it is drawn (qt_map_x), and back (qt_unmap_x: a click at x, y) */
long qt_map_x(QtWords *q, long x, long y, long h);
long qt_unmap_x(QtWords *q, long x, long y);
void qt_forget(void);                                  /* a new document: the sizes chosen forgotten */
/* printing (mac/qm_print.c): the page's picture without its text to pic, then its text drawn with
   QuickDraw into the current port, the paper's top-left corner at ox, oy, dpi the port's; 0, -1 */
int qt_page_print(Layout *L, u32 page, int dpi, short ox, short oy,
                  void (*pic)(const unsigned char *rgb, u32 w, u32 h, short ox, short oy));
/* qm_print.c: File > Page Setup... (the printer's: paper, orientation) and Print... */
void qm_print_setup(void);
void qm_print(void);

/* qm_strip.c: the tool strip (View > Ribbon), drawn and clicked inside the page view's box */
#define QS_HEIGHT 24                                   /* its height with the line under it */
void qs_layout(short left, short top, short right);    /* its items placed in that width */
void qs_draw(void *port, const void *area);            /* the items in area (a Rect) */
void qs_update(void *port);                            /* the items whose state changed drawn again */
int  qs_click(void *port, int x, int y);               /* a click on it: tracked, the command run; 1 if taken */
void qs_select(int strip);                             /* the strip shown (QS_): laid out again when next drawn */
/* each document window's strip as laid out and drawn: saved when another window's document is taken up */
const char *qs_help_at(int x, int y);                 /* the strip item's words at x, y (a balloon's), NULL none */
void qs_help_box(void *rect);                         /* the box (a Rect) of the item qs_help_at named last */
unsigned qs_state_size(void);
void qs_save(void *buf);
void qs_load(const void *buf);

/* qm_ruler.c: the horizontal and vertical rulers (View > Ruler) and the tab kind box between them */
#define QR_HEIGHT 20                                   /* the horizontal ruler, with its line */
#define QR_WIDTH  17                                   /* the vertical one */
#ifdef QUILL_RULER_H
/* r: the ruler's box; pagex (pagey): where the page's left (top) edge is in the window; dpi */
void qr_draw_h(void *port, const void *r, const RulerGeom *g, long pagex, int dpi);
void qr_draw_v(void *port, const void *r, const RulerGeom *g, long pagey, int dpi);
/* a press at x, y on the horizontal ruler: the marker under it dragged until the button goes up,
   the ruler drawn as it goes and a dotted line over the pages (guide: their box) showing where; the
   part dragged (RP_), g as it ended, or RP_NONE */
int  qr_track_h(void *port, const void *r, const void *guide, RulerGeom *g, long pagex, int dpi, int x, int y);
#endif
void qr_draw_corner(void *port, const void *r);        /* the box choosing the kind of tab stop a click makes */
void qr_click_corner(void *port, const void *r);       /* ... the next kind */

/* qm_main.c */
void qm_status(void);                                  /* the menus' check marks after the caret moved */
const CharFmt *qm_typing_fmt(void);                    /* what typing continues with (NULL: the text's) */
void qm_typing_reset(void);                            /* the caret moved: typing takes the text's format again */
#ifdef QUILL_DOC_H
void qm_typing_carry(const CharFmt *f);                /* typing takes this format (a character deleted with Delete) */
#endif
void qm_delete(Pos a, Pos b);                          /* a..b deleted, or marked deleted while tracking changes */
int  qm_tracking(void);                                /* Review > Track Changes is on */
int  qm_track_rid(void);                               /* this document's revision for the author while tracking, else -1 */
void qm_track_toggle(void);
const char *qm_author(void);                           /* the System's owner name (UTF-8), else "Octavo" */
void set_watch_cursor(int on);                         /* the watch while busy, else the arrow */

/* qm_text.c: Mac Roman, Latin-1 and UTF-8 */
unsigned char qm_roman_of(unsigned long u);           /* a Unicode character's Mac Roman byte, 0 if none */
int  macroman_to_utf8(unsigned char c, char *out);    /* bytes written (1-3) */
void utf8_to_macroman(const char *s, char *out, int cap);
void latin1_to_macroman(const char *s, char *out, int cap);

/* qm_lang.c: Quill's interface words (amiga/lang_table.h), Latin-1 */
const char *tr(const char *english);
void lang_set(int lang);
int  lang_mac_system(void);                           /* the language the Mac's System speaks, if Quill has it */
const char *tr_ctx(const char *ctx, const char *english);
int  lang_current(void);
#endif
