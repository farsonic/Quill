/*
 * rexx.h - Quill's ARexx commands, done on the document natively. The Amiga side (amiga/main.c's
 * MUIA_Application_RexxHook) hands each command line here with an RxHost that reaches the window
 * (the view's caret and selection, opening and saving, the menus' commands, the layout); the tests
 * (tests/test_wp_arexx.c) hand it the same lines with a host made of the core alone. Everything a
 * script can do is in this file's table, documented command by command in docs/arexx.md.
 *
 * Arguments are parsed with AmigaDOS ReadArgs rules (rx_parse): a template of NAME=ALIAS/A/K/S/N/F/M
 * items, keywords in any case, "quoted strings" with *" *N *E escapes. Positions in the text are
 * paragraphs counted from 1 and characters counted from 0 within the paragraph (a picture, a note's
 * number or a field's mark is one character). Lengths are points unless they say cm, mm, in, pt or pi.
 * Commands that give a value put it in RESULT (OPTIONS RESULTS), or in the variable VAR names, or,
 * for lists and records, in the stem STEM names (STEM.COUNT and STEM.0 the count, STEM.1 ... the
 * entries; records as STEM.FIELD). Return codes: 0 done, 5 nothing found (FIND, GOTO ...), 10 an
 * error (LASTERROR says which), 20 a command or template Quill doesn't know.
 */
#ifndef QUILL_REXX_H
#define QUILL_REXX_H

#include "doc.h"

struct Layout;

/* ---- the ReadArgs-style parser */
enum { RXA_A = 1, RXA_K = 2, RXA_S = 4, RXA_N = 8, RXA_F = 16, RXA_M = 32 };
#define RX_MAXITEMS 24
#define RX_MAXMULTI 64
typedef struct {
  int n;                                 /* items in the template */
  struct {
    char name[24], alias[24];
    unsigned fl;                         /* RXA_ */
    int set;                             /* given (a switch: on) */
    const char *s;                       /* its text (in store) */
    long num;                            /* /N: its value */
    int nm; const char *m[RX_MAXMULTI];  /* /M: the values */
  } it[RX_MAXITEMS];
  char *store;                           /* the line's words, unquoted (malloc'd) */
} RxArgs;
/* 0 and a filled in, or an RC (10 a missing or bad argument, 20 a bad template) with err set;
   rx_args_free in both cases */
int  rx_parse(const char *tmpl, const char *line, RxArgs *a, char *err, size_t errcap);
void rx_args_free(RxArgs *a);
int  rx_has(const RxArgs *a, const char *name);              /* given (switches: on) */
const char *rx_str(const RxArgs *a, const char *name);       /* NULL if not given */
long rx_num(const RxArgs *a, const char *name, long def);

/* ---- the menus' and ribbon's commands by name (amiga/rexxnames.h, made by tools/mkrexx.py) */
typedef struct { const char *name; unsigned long id; const char *label; } RxName;

/* ---- what the commands reach beyond the document (any may be NULL: RC 10, "not available") */
typedef struct RxHost {
  void *u;
  Doc *(*doc)(void *u);                                      /* the document worked on (required) */
  void (*get_sel)(void *u, Pos *caret, Pos *anchor);         /* (required) */
  void (*set_sel)(void *u, Pos caret, Pos anchor);           /* selected and shown (required) */
  int  (*edit)(void *u, unsigned cmd, long arg);             /* a CMD_ (core/edit.h) at the selection: ED_ (required) */
  void (*changed)(void *u);                                  /* the document was changed here: laid out afresh */
  const char *(*path)(void *u);                              /* its file, "" none */
  int  (*modified)(void *u);
  int  (*tracking)(void *u);                                 /* changes are being tracked */
  int  (*newdoc)(void *u);                                   /* 1 if done (all of these) */
  int  (*open)(void *u, const char *path, char *err, size_t errcap);
  int  (*save)(void *u, const char *path, int keep);         /* written; keep: path becomes the document's */
  int  (*close)(void *u, int force);
  int  (*activate)(void *u);
  int  (*print)(void *u);
  int  (*nwindows)(void *u);
  int  (*curwindow)(void *u);                                /* from 1 */
  const char *(*window_path)(void *u, int i);                /* from 1 */
  int  (*window)(void *u, int i);                            /* window i's document becomes the one worked on */
  int  (*command)(void *u, unsigned long id, long value, int hasvalue);   /* a menu/ribbon command: an RC */
  struct Layout *(*layout)(void *u);                         /* the document laid out (pages, PDF) */
  struct FontSet *(*fonts)(void *u);                         /* for mail merge to PDF */
  const void *(*spell)(void *u);                             /* (a const Spell *, core/spell.h) */
  int  (*setvar)(void *u, const char *name, const char *value);   /* a script's variable: 0 if it couldn't */
  const RxName *names; int nnames;                           /* the menus' and ribbon's commands */
  int latin1;                                                /* lines come and results go in Latin-1 (the Amiga) */
  int  (*requesters)(void *u, int on);                       /* REQUESTERS: shown to the user while a command runs, or not */
} RxHost;

/* one command line: its RC; *result (may be NULL) gets RESULT, UTF-8 or Latin-1 as the host says */
int  rx_run(RxHost *h, const char *line, Buf *result);
const char *rx_last_error(void);
void rx_set_error(const char *text);                         /* (the host: what went wrong, for LASTERROR) */                             /* what the last RC 10 or 20 was about */
extern const char *rx_version;                               /* VERSION's answer (the front end sets it from its version string) */
/* the commands Quill's ARexx port knows (for COMMANDS, docs/arexx.md and the tests) */
int  rx_command_count(void);
const char *rx_command_name(int i, const char **tmpl);

/* positions as scripts see them: characters (code points) from a paragraph's start */
long rx_char_of(const Para *p, u32 off);
u32  rx_off_of(const Para *p, long ch);
/* a length with its unit ("2cm", "12pt", "0.5in", "3mm", "1pi"; plain: points) in twips; 0 if bad */
int  rx_length(const char *s, i32 *twips);

#endif
