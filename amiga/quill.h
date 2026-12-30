/*
 * quill.h - declarations shared by Quill's Amiga front end (MUI): the page view class, the
 * application, the clipboard.
 *
 * For newcomers to MUI: each custom class here is a BOOPSI class made with MUI_CreateCustomClass.
 * Its attributes (MUIA_) are tags read with get() and written with set(), and "notify" means
 * other objects can watch the attribute with MUIM_Notify. Its methods (MUIM_) are messages sent
 * with DoMethod(obj, MUIM_..., ...), the struct MUIP_ beside each one being the message's layout.
 * All of Quill's tags sit in the TAG_USER range at QTAG, away from MUI's own.
 */
#ifndef QUILL_AMIGA_H
#define QUILL_AMIGA_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/classusr.h>
#include <libraries/mui.h>
#include "../core/docx.h"
#include "../core/layout.h"
#include "ids.h"                       /* (WP_NPKG, for MUIP_Ribbon_State.wpon) */
#include "../core/edit.h"               /* the CMD_ commands, done by the core's ed_command */

extern struct Library *MUIMasterBase;

/* the page view's attributes and methods */
#define QTAG (TAG_USER | 0x51560000UL)
/* a colour list's "More Colours..." entry (main.c opens the colour window instead) */
#define COLOR_MORE 0xFE000000UL
#define COLOR_PICTURE 0xFE000001UL     /* (parity 2026-12-30) Page Color's Fill Effects: Picture... */
#define MUIA_Quill_Doc       (QTAG + 1)     /* Doc *: the document shown (the view owns its layout, not the document) */
#define MUIA_Quill_Toolbar   (QTAG + 2)     /* struct Toolbar *: controls the view keeps up to date */
#define MUIA_Quill_Fonts     (QTAG + 3)     /* FontSet * */
#define MUIA_Quill_Zoom      (QTAG + 4)     /* percent; 0: fit the page width, -1: a whole page, -2: two pages side by side */
#define MUIA_Quill_Scroll    (QTAG + 5)     /* pixels from the top */
#define MUIA_Quill_Changed   (QTAG + 6)     /* (get, notify) the document changed: the window title shows it */
#define MUIA_Quill_Layout    (QTAG + 7)     /* (get) Layout *, brought fully up to date */
#define MUIA_Quill_Caret     (QTAG + 8)     /* (get) Pos *: the caret; (set) Pos *: move it there */
#define MUIA_Quill_Anchor    (QTAG + 9)     /* (get) Pos *: the other end of the selection */
#define MUIA_Quill_Outline   (QTAG + 10)    /* (notify) typing paused after an edit: headings may have changed */
#define MUIA_Quill_InTable   (QTAG + 11)    /* (get, notify) the caret is in a table */
#define MUIA_Quill_ScrollX   (QTAG + 13)    /* pixels scrolled right (a page wider than the view) */
#define MUIA_Quill_LayoutNow (QTAG + 12)   /* (get) Layout * as it is (perhaps not complete), or NULL */
#define MUIA_Quill_ViewMode  (QTAG + 14)    /* (set, get, notify) VM_: how the document is shown */
#define MUIA_Quill_Grid      (QTAG + 15)    /* gridlines over the text */
#define MUIA_Quill_DarkPage  (QTAG + 16)    /* the page dark (colours' lightness inverted on screen) */
#define MUIA_Quill_Object    (QTAG + 17)    /* (get) the selected object's Doc.images index (picture, shape or text box), -1 if none */
#define MUIA_Quill_EditObject (QTAG + 18)   /* (notify) an object double-clicked: its Doc.images index */
#define MUIA_Quill_LinkInfo  (QTAG + 21)    /* (get) struct QLink *: the link at the caret (url "" if none) and its text, or the selected text */
#define MUIA_Quill_CtxPick   (QTAG + 20)    /* (get) the right-button menu's last choice for a ribbon list: (ID_ << 8) | entry (main.c runs it as if picked on the ribbon) */
#define MUIA_Quill_EditStory (QTAG + 19)    /* (notify) a header, footer, footnote or comment double-clicked (SK_ kind),
                                               or Esc while one is edited (0x100); (get) struct QStoryReq * */
struct QStoryReq { int kind, index; u32 page; };   /* index: the note or comment; page: the page clicked */
enum { VM_PRINT, VM_WEB, VM_DRAFT, VM_READ, VM_OUTLINE };    /* view modes: print layout, web layout, draft, read mode, (WP11) outline */
#define MUIM_Quill_Command   (QTAG + 0x100)   /* struct MUIP_Quill_Command: do a CMD_ (below) on the document */
#define MUIM_Quill_Blink     (QTAG + 0x101)   /* the view's own timer tick (an input handler): the caret blinks, idle work is done */
#define MUIM_Quill_Relayout  (QTAG + 0x102)   /* the document lays out afresh and is redrawn */
#define MUIM_Quill_Background (QTAG + 0x103)  /* lays out more of a long document while idle */
#define MUIM_Quill_Print     (QTAG + 0x104)    /* print pages through printer.device: returns 0 if fine, else a message */
struct MUIP_Quill_Print { ULONG MethodID; LONG from, to; LONG dpi; };

struct MUIP_Quill_Command { ULONG MethodID; ULONG cmd; LONG arg; };

/* the CMD_ commands and their argument structs are in ../core/edit.h (the editing done natively) */

struct QStoryView { Pos caret; LONG scroll; const char *label; };   /* scroll: -1 to show the caret; label: what is edited ("" the body) */

/* controls in the window the view updates as the caret moves (any may be NULL) */
struct Toolbar {
  Object *style, *size, *font, *bold, *italic, *underline, *align[4], *status, *prop, *bullets, *numbers;
  Object *strike, *super, *sub, *ruler;
  Object *ribbon;                          /* gets MUIM_Ribbon_State */
  Object *vruler;                          /* gets MUIM_Ruler_SetV */
  Object *nav, *statusbar;                 /* get MUIM_Nav_Update, MUIM_Status_Set */
  Object *hprop;                           /* the horizontal scroll bar (shown when needed) */
  int units;                               /* rulers and lengths: -1 as the page suggests (Letter: inches), 0 inches, 1 centimetres */
  const char *author, *revdate;            /* tracked changes are theirs (UTF-8), made then */
  void *spell;                             /* Spell * (../core/spell.h): words not in it are underlined, or NULL */
  ULONG uibits;                            /* RBIT()s the application keeps (ruler, navigation pane...): passed on to the ribbon */
  ULONG uibits2;                           /* and those 32 and up (RBIT(RB_ - 32)): a story edited and its options */
  const int *sizes; int nsizes;            /* half-points of each entry of the size cycle */
  const char *const *fonts; int nfonts;    /* families of the font cycle */
  int *style_map; int nstyle_map;          /* style index of each entry of the style cycle */
};

/* the page view class (view.c), a subclass of Area made on first call (NULL if MUI couldn't); free it
   at the end, once every view has been disposed of */
struct MUI_CustomClass *view_class(void);
/* (parity, Options > Display) formatting marks shown even while Show/Hide is off */
enum { MKA_TAB = 1, MKA_SPACE = 2, MKA_PARA = 4, MKA_HIDDEN = 8 };
extern int view_marks_always;
void view_class_free(void);

/* the ruler above the page: margins, indents and tab stops of the caret's paragraph, or a table's columns */
#define MUIM_Ruler_Set (QTAG + 0x200)
struct MUIP_Ruler_Set {
  ULONG MethodID;
  LONG x0;                  /* window x of the text area's (or cell's) left edge */
  LONG zoom;                /* as the view's: pixels = twips * zoom / 2000 */
  i32 width;                /* the text area's width, twips */
  i32 left, first, right;   /* the paragraph's indents */
  const i16 *tabs;          /* MAX_TABS, 0-terminated */
  const u8 *tabkind, *tablead;   /* theirs: TAB_, LEAD_ */
  LONG page0, pagew;        /* window x of the page's left edge, and its width in pixels */
  i32 mleft, mright;        /* the page margins, twips */
  int metric;               /* centimetres (else inches) */
  Object *view;             /* where indent and tab changes go (MUIM_Quill_Command) */
  int ncolx;                /* in a table: its column edges (0: none), twips from tblx0 */
  i32 colx[65];
  LONG tblx0;               /* window x of the table's left edge */
  u16 table;                /* its number */
};
/* the vertical ruler (made with MUIA_Ruler_Vertical TRUE): a page's top and bottom margins */
#define MUIA_Ruler_Vertical (QTAG + 0x201)
#define MUIM_Ruler_SetV (QTAG + 0x202)
struct MUIP_Ruler_SetV {
  ULONG MethodID;
  LONG y0;                  /* window y of the page's top edge */
  LONG zoom;
  i32 pageh, mtop, mbottom; /* twips */
  int metric;
};
/* the ruler class (ruler.c): made on first call, freed at the end */
struct MUI_CustomClass *ruler_class(void);
void ruler_class_free(void);

/* the ribbon (ribbon.c): WordCraft's tabs and groups, drawn by Quill. A button's click is a
   MUIM_Application_ReturnID of its ID_ (ids.h); a choice from a list or the styles gallery also sets
   MUIA_Ribbon_Value to the entry chosen */
#define MUIA_Ribbon_Value  (QTAG + 0x300)
#define MUIA_Ribbon_Tab    (QTAG + 0x301)     /* the tab shown */
#define MUIM_Ribbon_State  (QTAG + 0x310)
/* items' states 32 and up are in MUIP_Ribbon_State.on2 */
enum { RB_LK_FIRSTROW = 32, RB_LK_LASTROW, RB_LK_BANDROWS, RB_LK_FIRSTCOL, RB_LK_LASTCOL, RB_LK_BANDCOLS, RB_TGRID, RB_TSTYLED,
       RB_PICSEL, RB_SHAPESEL,           /* a picture selected; a shape or text box selected */
       RB_HFEDIT, RB_STORYEDIT,          /* a header or footer edited; a note, comment or text box's text */
       RB_FIRSTPG, RB_EVENODD, RB_OWNHF, RB_SECTHF,     /* the edited header's section: a first page of its own, odd and even pages
                                                            (the document's), headers of its own; it can have its own (not the last) */
       RB_GROUPSEL, RB_MULTISEL,         /* a group selected; floating objects chosen together (Shift-click) */
       RB_ONESHAPE,                      /* a shape or text box selected, not a group */
       RB_CANREDO,                       /* there is something to redo */
       RB_FLOATSEL };                    /* a floating object selected, or several chosen together */
enum {
  RB_BOLD = 1, RB_ITALIC, RB_UNDERLINE, RB_STRIKE, RB_SUB, RB_SUPER, RB_BULLETS, RB_NUMBERS, RB_MARKS, RB_INTABLE,
  RB_TRACK, RB_RULER, RB_NAVPANE, RB_SHOWCOMMENTS, RB_HEADROW, RB_CANUNDO, RB_GRID, RB_PICTURE, RB_SELECTION,
  RB_ALIGN0, RB_ALIGN1, RB_ALIGN2, RB_ALIGN3, RB_VALIGN0, RB_VALIGN1, RB_VALIGN2, RB_COMMENTS, RB_CHANGES, RB_DARKPAGE, RB_BRUSH
};
#define RBIT(b) (1UL << (b))
struct MUIP_Ribbon_State {
  ULONG MethodID;
  ULONG on;                 /* RBIT(RB_...) */
  const char *font;         /* the font at the caret (UTF-8), its size in half-points */
  int size;
  int style;                /* the paragraph style (Doc.styles index) */
  i32 left, right, before, after;           /* the paragraph's indents and spacing (twips) */
  int metric;               /* show lengths in cm (else inches) */
  Doc *doc;                 /* for the styles gallery */
  FontSet *fs;
  int vmode;                /* VM_ */
  ULONG on2;                /* RBIT(RB_... - 32) */
  i32 rowh, colw;           /* the caret's table row: its height (Cell.rowh), its cell's width (twips) */
  u32 stylesig;             /* the styles as they look (changes when any does: the gallery is drawn again) */
  ULONG wpon[WP_NPKG];      /* each work package's own 32 state bits (RB_WP, ribbondef.h), from its wpN_state() */
};
/* the ribbon class: made on first call (NULL if MUI couldn't), freed at the end */
struct MUI_CustomClass *ribbon_class(void);
void ribbon_class_free(void);
/* the font family list of the font field */
extern const char *const ribbon_fonts[];
/* the font list: Word's usual families, then the installed ones (made once); one of them by number */
const char *const *ribbon_font_names(FontSet *fs);
const char *ribbon_font_name(int i);
/* what the table lists' entries stand for: pen widths (eighths of a point), row heights and column widths (twips) */
extern const u8 ribbon_penwidths[];
extern const i32 ribbon_rowheights[], ribbon_colwidths[];

/* the navigation pane and the status bar (panes.c) */
#define MUIA_Nav_View    (QTAG + 0x400)     /* the page view: where clicks go, and its layout for the page pictures */
#define MUIM_Nav_Update  (QTAG + 0x410)
struct MUIP_Nav_Update {
  ULONG MethodID;
  Doc *doc;
  int headings;             /* 1: look for changed headings, 2: a new document (the search done again too), 0: only the caret moved */
  u32 caretpara, page, npages;
};
#define MUIA_Status_Zoom (QTAG + 0x420)     /* (get) the zoom chosen on the slider, after ID_ZOOMSET */
#define MUIM_Status_Hint (QTAG + 0x431)     /* (text): a line shown on the bar's left (Latin-1, copied), "" or NULL: none */
struct MUIP_Status_Hint { ULONG MethodID; const char *text; };
#define MUIM_Status_Set  (QTAG + 0x430)
struct MUIP_Status_Set {
  ULONG MethodID;
  u32 page, pages;          /* the caret's page (from 0), of how many */
  int complete;             /* 0: more pages to come (still being laid out) */
  ULONG words;              /* ~0: not counted yet */
  LONG zoom;
  int vmode;                /* VM_ */
};
/* an object typing goes to instead of the page (the search box while active), or NULL */
extern Object *key_grab;
/* the public screen Quill's windows open on ("": the default one); QWindowObject is a window on it */
extern char pub_screen[64];
/* a dialog's contents in Quill's font and colours (after a group's opening: VGroup, QDLG, ...) */
#define QDLG (ULONG)(theme_dialog_font() ? MUIA_Font : TAG_IGNORE), (ULONG)theme_dialog_font(), \
             (ULONG)(theme_dialog_back() ? MUIA_Background : TAG_IGNORE), (ULONG)theme_dialog_back()
/* (theme.c) the dialogs' font, NULL for MUI's own; the ribbon's colour as an MUI image spec */
struct TextFont *theme_dialog_font(void);
const char *theme_dialog_back(void);
/* (qbutton.c) a dialog button, a label and a section title drawn in Quill's theme (MUI's own
   objects when the classes can't be made) */
Object *QButton(const char *label);
Object *QLabel(const char *label, ULONG flags);   /* (main.c's Label1()... make these) */
Object *QTitleObject(const char *t);
/* the button class (its label class made with it), and both freed at the end */
struct MUI_CustomClass *qbutton_class(void);
void qbutton_class_free(void);
#define QWindowObject WindowObject, (ULONG)(pub_screen[0] ? MUIA_Window_PublicScreen : TAG_IGNORE), (ULONG)pub_screen
/* the navigation pane's and status bar's classes, made on first call (NULL if MUI couldn't) */
struct MUI_CustomClass *nav_class(void);
struct MUI_CustomClass *status_class(void);
#define MUIA_FlatScroll_Horiz (QTAG + 0x440)  /* (init) across instead of up and down */
struct MUI_CustomClass *flatscroll_class(void);   /* a flat scroll bar: MUIA_Prop_Entries, _Visible, _First */
void panes_free(void);                            /* the three classes above freed, at the end */

/* the File page (backstage.c) */
#define MUIA_Back_Value    (QTAG + 0x500)   /* (get) the template or recent document chosen */
#define MUIA_Back_Page     (QTAG + 0x501)   /* (set) the page shown: 0 Home, 1 New, 2 Open, 3 Info, 4 Export, 5 Options, 6 About */
#define MUIA_Back_Metric   (QTAG + 0x502)   /* (get) the units chosen in Options: centimetres (else inches) */
#define MUIA_Back_UserName (QTAG + 0x503)   /* (get) the name given in Options (Latin-1) */
#define MUIA_Back_Dark     (QTAG + 0x504)   /* (get) the interface theme chosen: dark (else light) */
#define MUIA_Back_Language (QTAG + 0x505)   /* (get) the interface language chosen (LANG_) */
#define MUIA_Back_Large    (QTAG + 0x506)   /* (get) the interface's text large */
#define MUIM_Back_Set      (QTAG + 0x510)
struct MUIP_Back_Set {
  ULONG MethodID;
  const char *const *recent; int nrecent;   /* paths, the latest first */
  const char *info;                          /* the Info page: "label\tvalue" lines */
  const char *username;
  int metric, dark, lang, large;
};
/* the File page's class: made on first call, freed at the end */
struct MUI_CustomClass *backstage_class(void);
void backstage_class_free(void);

/* the clipboard (unit 0): FTXT text, Latin-1 */
/* clip_write: 1 if written, else 0. clip_read: the clipboard's text, malloc()ed and 0-terminated
   (the caller frees it), its length in *len; NULL if there is none */
int   clip_write(const char *s, long len);
char *clip_read(long *len);
unsigned char *clip_read_form(long *len);   /* (parity 2026-12-30) a picture clip (an ILBM FORM), malloc()ed; NULL if none */

#endif
