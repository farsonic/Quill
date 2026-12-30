/* test_wp_arexx.c - the ARexx port's commands (core/rexx.c) run natively, as a script would send them
   through RexxMast: a host made of the core alone stands in for the window (the caret and selection
   in an Ed, edits through ed_command, documents opened and saved with doc_load_file/doc_save_file,
   the layout from the test fonts, the script's variables in a table). Checks the ReadArgs parser,
   every command of the table with its results, RC 5 and 10 cases, VAR and STEM, Latin-1 lines, and
   that the menus' and ribbon's names (amiga/rexxnames.h, tools/mkrexx.py) are unique and reach the
   host with the right id. coretest.c's main() calls test_wp_arexx() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/rexx.h"
#include "../core/edit.h"
#include "../core/layout.h"
#include "../core/spell.h"
#include "../core/field.h"
#include "../core/info.h"
#include "../amiga/rexxnames.h"
#include "../amiga/version.h"
#include "../core/refs.h"
#include "../core/docx.h"

#define NVARS 2000
typedef struct {
  Doc *docs[3]; char paths[3][256]; int ndocs, cur;
  Ed e;
  Layout *L; u32 lver; Doc *ldoc;
  char vname[NVARS][64]; char *vval[NVARS]; int nv;
  unsigned long lastid; long lastval; int lasthas, ncmds;
  int track;
  Spell sp;
} TH;
static TH th;

static Doc *h_doc(void *u) { TH *t = (TH *)u; return t->docs[t->cur]; }
static void h_get_sel(void *u, Pos *c, Pos *a) { TH *t = (TH *)u; *c = t->e.caret; *a = t->e.anchor; }
static void h_set_sel(void *u, Pos c, Pos a) { TH *t = (TH *)u; t->e.caret = pos_clamp(t->e.doc, c); t->e.anchor = pos_clamp(t->e.doc, a); }
static int h_edit(void *u, unsigned cmd, long arg) { TH *t = (TH *)u; t->e.track = t->track; return ed_command(&t->e, cmd, arg); }
static const char *h_path(void *u) { TH *t = (TH *)u; return t->paths[t->cur]; }
static int h_tracking(void *u) { return ((TH *)u)->track; }
static void switch_to(TH *t, int i)
{
  t->cur = i;
  memset(&t->e, 0, sizeof t->e);
  t->e.doc = t->docs[i]; t->e.author = "Test"; t->e.date = "2026-12-30T00:00:00Z";
}
static int h_newdoc(void *u)
{
  TH *t = (TH *)u;
  if (t->ndocs >= 3) return 0;
  t->docs[t->ndocs] = doc_new(); t->paths[t->ndocs][0] = 0;
  switch_to(t, t->ndocs++);
  return 1;
}
static int h_open(void *u, const char *path, char *err, size_t cap)
{
  TH *t = (TH *)u;
  unsigned lost = 0;
  Doc *d;
  if (t->ndocs >= 3) return 0;
  if (!(d = doc_load_file(path, &lost, err, cap))) return 0;
  t->docs[t->ndocs] = d; snprintf(t->paths[t->ndocs], sizeof t->paths[0], "%s", path);
  switch_to(t, t->ndocs++);
  return 1;
}
static int h_save(void *u, const char *path, int keep)
{
  TH *t = (TH *)u;
  if (!doc_save_file(t->docs[t->cur], path)) return 0;
  if (keep && path != t->paths[t->cur]) snprintf(t->paths[t->cur], sizeof t->paths[0], "%s", path);
  return 1;
}
static int h_close(void *u, int force)
{
  TH *t = (TH *)u;
  int i;
  if (t->ndocs <= 1) return 0;
  if (t->L && t->ldoc == t->docs[t->cur]) { lay_free(t->L); t->L = NULL; }
  doc_free(t->docs[t->cur]);
  for (i = t->cur; i + 1 < t->ndocs; i++) { t->docs[i] = t->docs[i + 1]; strcpy(t->paths[i], t->paths[i + 1]); }
  t->ndocs--;
  switch_to(t, 0);
  return 1;
}
static int h_nwindows(void *u) { return ((TH *)u)->ndocs; }
static int h_curwindow(void *u) { return ((TH *)u)->cur + 1; }
static const char *h_window_path(void *u, int i) { TH *t = (TH *)u; return i >= 1 && i <= t->ndocs ? t->paths[i - 1] : NULL; }
static int h_window(void *u, int i) { TH *t = (TH *)u; if (i < 1 || i > t->ndocs) return 0; switch_to(t, i - 1); return 1; }
static int h_command(void *u, unsigned long id, long v, int hasv)
{
  TH *t = (TH *)u;
  t->lastid = id; t->lastval = v; t->lasthas = hasv; t->ncmds++;
  if (id == 111) t->track = !t->track;       /* (ID_TRACK: what the window does) */
  return 0;
}
static Layout *h_layout(void *u)
{
  TH *t = (TH *)u;
  Doc *d = t->docs[t->cur];
  if (t->L && t->ldoc == d) return t->L;
  if (t->L) lay_free(t->L);
  t->L = lay_new(d, &fs); t->ldoc = d;
  return t->L;
}
static struct FontSet *h_fonts(void *u) { return &fs; }
static const void *h_spell(void *u) { return &((TH *)u)->sp; }
static int h_setvar(void *u, const char *name, const char *value)
{
  TH *t = (TH *)u;
  int i;
  char n[64];
  size_t k;
  for (k = 0; name[k] && k < 63; k++) n[k] = (char)(name[k] >= 'a' && name[k] <= 'z' ? name[k] - 32 : name[k]);
  n[k] = 0;
  for (i = 0; i < t->nv; i++) if (!strcmp(t->vname[i], n)) break;
  if (i == t->nv) { if (t->nv >= NVARS) return 0; strcpy(t->vname[t->nv++], n); t->vval[i] = NULL; }
  free(t->vval[i]);
  t->vval[i] = str_dup(value);
  return 1;
}
static const char *var(const char *name)
{
  int i;
  for (i = 0; i < th.nv; i++) if (!strcmp(th.vname[i], name)) return th.vval[i];
  return NULL;
}
static int var_is(const char *name, const char *want)
{
  const char *v = var(name);
  if (v && !strcmp(v, want)) return 1;
  printf("  %s is \"%s\", not \"%s\"\n", name, v ? v : "(unset)", want);
  return 0;
}
static int reqs = 0;
static int h_requesters(void *u, int on) { reqs = on; return 1; }
static RxHost host = { &th, h_doc, h_get_sel, h_set_sel, h_edit, NULL, h_path, NULL, h_tracking, h_newdoc, h_open, h_save, h_close,
                       NULL, NULL, h_nwindows, h_curwindow, h_window_path, h_window, h_command, h_layout, h_fonts, h_spell, h_setvar,
                       rx_ui_names, RX_NUI_NAMES, 0, h_requesters };
static Buf res;
/* a line run: its RC */
static int rx(const char *line) { return rx_run(&host, line, &res); }
static int rx_is(const char *line, const char *want)
{
  int rc = rx(line);
  if (!rc && res.data && !strcmp(res.data, want)) return 1;
  printf("  %s: rc %d result \"%s\" (%s), not \"%s\"\n", line, rc, res.data ? res.data : "", rx_last_error(), want);
  return 0;
}
static int rx_ok(const char *line)
{
  int rc = rx(line);
  if (rc) printf("  %s: rc %d (%s)\n", line, rc, rx_last_error());
  return rc == 0;
}

static void parser(void)
{
  RxArgs a;
  char err[120];
  ok("arexx parse: positional and keyword", !rx_parse("FILE/A,FORMAT/K", "Work:a.docx FORMAT=odt", &a, err, sizeof err) &&
     !strcmp(rx_str(&a, "FILE"), "Work:a.docx") && !strcmp(rx_str(&a, "FORMAT"), "odt"));
  rx_args_free(&a);
  ok("arexx parse: keyword with a space, in any case", !rx_parse("FILE/A,FORMAT/K", "format rtf \"RAM:my file.rtf\"", &a, err, sizeof err) &&
     !strcmp(rx_str(&a, "FILE"), "RAM:my file.rtf") && !strcmp(rx_str(&a, "FORMAT"), "rtf"));
  rx_args_free(&a);
  ok("arexx parse: missing /A", rx_parse("FILE/A", "", &a, err, sizeof err) == 10 && strstr(err, "FILE"));
  rx_args_free(&a);
  ok("arexx parse: /N", !rx_parse("ROWS/A/N,COLUMNS/A/N", "3 -4", &a, err, sizeof err) && rx_num(&a, "ROWS", 0) == 3 && rx_num(&a, "COLUMNS", 0) == -4);
  rx_args_free(&a);
  ok("arexx parse: /N refuses a word", rx_parse("ROWS/A/N", "three", &a, err, sizeof err) == 10);
  rx_args_free(&a);
  ok("arexx parse: /S and alias", !rx_parse("ALL/S,COLOR=COLOUR/K", "all colour=FF0000", &a, err, sizeof err) && rx_has(&a, "ALL") &&
     !strcmp(rx_str(&a, "COLOR"), "FF0000"));
  rx_args_free(&a);
  ok("arexx parse: /F takes the rest", !rx_parse("TEXT/A/F", "  Hello, \"world\" and more  ", &a, err, sizeof err) &&
     !strcmp(rx_str(&a, "TEXT"), "Hello, \"world\" and more  "));
  rx_args_free(&a);
  ok("arexx parse: /F quoted whole", !rx_parse("TEXT/A/F", "\"  spaced  \"", &a, err, sizeof err) && !strcmp(rx_str(&a, "TEXT"), "  spaced  "));
  rx_args_free(&a);
  ok("arexx parse: /F after positionals", !rx_parse("ROW/A/N,COLUMN/A/N,TABLE/K/N,TEXT/F", "2 3 TABLE=1 cell text", &a, err, sizeof err) &&
     rx_num(&a, "ROW", 0) == 2 && rx_num(&a, "COLUMN", 0) == 3 && rx_num(&a, "TABLE", 0) == 1 && !strcmp(rx_str(&a, "TEXT"), "cell text"));
  rx_args_free(&a);
  ok("arexx parse: *\" and *N escapes", !rx_parse("A/A", "\"say *\"hi*\"*Nnext\"", &a, err, sizeof err) && !strcmp(rx_str(&a, "A"), "say \"hi\"\nnext"));
  rx_args_free(&a);
  ok("arexx parse: KEY=\"quoted\"", !rx_parse("TITLE/K", "TITLE=\"A Title\"", &a, err, sizeof err) && !strcmp(rx_str(&a, "TITLE"), "A Title"));
  rx_args_free(&a);
  ok("arexx parse: /M", !rx_parse("FILES/M,ALL/S", "a b c ALL", &a, err, sizeof err) && a.it[0].nm == 3 && !strcmp(a.it[0].m[2], "c") && rx_has(&a, "ALL"));
  rx_args_free(&a);
  ok("arexx parse: too many", rx_parse("A/A", "x y", &a, err, sizeof err) == 10);
  rx_args_free(&a);
  {
    i32 tw;
    ok("arexx lengths", rx_length("12", &tw) && tw == 240 && rx_length("2.54cm", &tw) && tw == 1440 && rx_length("1in", &tw) && tw == 1440 &&
       rx_length("10mm", &tw) && tw == 567 && rx_length("1pi", &tw) && tw == 240 && rx_length("6.5pt", &tw) && tw == 130 && !rx_length("abc", &tw));
  }
}

static void names(void)
{
  int i, j, dup = 0, bad = 0, clash = 0;
  for (i = 0; i < RX_NUI_NAMES; i++) {
    const char *n = rx_ui_names[i].name;
    if (!(n[0] >= 'A' && n[0] <= 'Z')) bad++;
    for (j = 0; n[j]; j++) if (!((n[j] >= 'A' && n[j] <= 'Z') || (n[j] >= '0' && n[j] <= '9') || n[j] == '_')) bad++;
    for (j = i + 1; j < RX_NUI_NAMES; j++) if (!strcmp(n, rx_ui_names[j].name) || rx_ui_names[i].id == rx_ui_names[j].id) dup++;
  }
  for (i = 0; i < rx_command_count(); i++) for (j = i + 1; j < rx_command_count(); j++) if (!strcmp(rx_command_name(i, NULL), rx_command_name(j, NULL))) clash++;
  ok("arexx: the menus' and ribbon's names are well made", RX_NUI_NAMES > 800 && !bad);
  ok("arexx: no name or id twice", !dup && !clash);
}

static void setup(const char *text)
{
  int i;
  for (i = 0; i < th.ndocs; i++) doc_free(th.docs[i]);
  if (th.L) lay_free(th.L);
  th.L = NULL; th.ldoc = NULL;
  th.ndocs = 1; th.docs[0] = doc_new(); th.paths[0][0] = 0;
  switch_to(&th, 0);
  th.track = 0;
  if (text) { ed_command(&th.e, CMD_TEXT, (long)text); doc_clear_undo(th.docs[0]); }
}

static void text_commands(void)
{
  Doc *d;
  setup("Alpha beta gamma.\nSecond paragraph here.\nthird one");
  d = th.docs[0];
  ok("arexx GETTEXT ALL", rx_is("GETTEXT ALL", "Alpha beta gamma.\nSecond paragraph here.\nthird one"));
  ok("arexx GETTEXT PARAGRAPH", rx_is("GETTEXT PARAGRAPH 2", "Second paragraph here."));
  ok("arexx GETTEXT bad paragraph", rx("GETTEXT PARAGRAPH=9") == 10);
  ok("arexx GOTO", rx_ok("GOTO 2 CHAR 7") && th.e.caret.para == 1 && th.e.caret.off == 7);
  ok("arexx GETSELECTION", rx_ok("GETSELECTION STEM s") && var_is("S.PARAGRAPH", "2") && var_is("S.CHAR", "7") && var_is("S.SELECTED", "0") && var_is("S.PARAGRAPHS", "3"));
  ok("arexx GETTEXT: the caret's paragraph", rx_is("GETTEXT", "Second paragraph here."));
  ok("arexx SELECT a range", rx_ok("SELECT PARAGRAPH 1 CHAR 6 COUNT 4") && rx_is("GETTEXT", "beta"));
  ok("arexx SELECT WORD", rx_ok("GOTO 1 CHAR 13") && rx_ok("SELECT WORD") && rx_is("GETTEXT", "gamma"));
  ok("arexx SELECT TOPARAGRAPH", rx_ok("SELECT PARAGRAPH 1 CHAR 0 TOPARAGRAPH 2 TOCHAR 6") && rx_is("GETTEXT", "Alpha beta gamma.\nSecond"));
  ok("arexx GETTEXT STEM", rx_ok("GETTEXT STEM=t") && var_is("T.COUNT", "2") && var_is("T.1", "Alpha beta gamma.") && var_is("T.2", "Second"));
  ok("arexx TEXT over the selection", rx_ok("SELECT PARAGRAPH 1 CHAR 6 COUNT 4") && rx_ok("TEXT Beta") && !strncmp(d->p[0]->t, "Alpha Beta gamma.", 17));
  ok("arexx UNDO", rx_ok("UNDO") && !strncmp(d->p[0]->t, "Alpha beta gamma.", 17));
  ok("arexx REDO", rx_ok("REDO") && !strncmp(d->p[0]->t, "Alpha Beta gamma.", 17));
  ok("arexx GOTOEND, NEWPARAGRAPH, INSERT", rx_ok("GOTOEND") && rx_ok("NEWPARAGRAPH") && rx_ok("INSERT Fourth, with Ünïcödé") && d->np == 4 &&
     !strcmp(d->p[3]->t, "Fourth, with Ünïcödé"));
  ok("arexx DELETE", rx_ok("GOTO 4") && rx_ok("DELETE COUNT 8") && !strcmp(d->p[3]->t, "with Ünïcödé"));
  ok("arexx BACKSPACE", rx_ok("GOTO 4 CHAR 4") && rx_ok("BACKSPACE 4") && !strcmp(d->p[3]->t, " Ünïcödé"));
  ok("arexx MOVE", rx_ok("GOTO 1") && rx_ok("MOVE 2 WORDS") && th.e.caret.off == 11 && rx_ok("MOVE -1 EXTEND") && th.e.anchor.off == 11 && th.e.caret.off == 10);
  ok("arexx MOVE PARAGRAPHS", rx_ok("MOVE 2 PARAGRAPHS") && th.e.caret.para == 2 && th.e.caret.off == 0);
  ok("arexx FIND", rx_is("FIND paragraph", "1") && th.e.anchor.para == 1 && rx_is("GETTEXT", "paragraph"));
  ok("arexx FIND not found: RC 5", rx("FIND nowhere") == 5);
  ok("arexx FIND CASE", rx("GOTOTOP") == 0 && rx("FIND SECOND CASE") == 5 && rx("FIND SECOND") == 0);
  ok("arexx FIND BACKWARDS", rx_ok("GOTOEND") && rx_ok("FIND a BACKWARDS") && th.e.anchor.para == 1);
  ok("arexx REPLACE one", rx_ok("GOTOTOP") && rx_is("REPLACE gamma GAMMA", "1") && !strncmp(d->p[0]->t, "Alpha Beta GAMMA.", 17));
  ok("arexx REPLACE ALL", rx_is("REPLACE e E ALL", "5") && !strcmp(d->p[1]->t, "SEcond paragraph hErE."));
  ok("arexx REPLACE ALL WORDS", rx_is("REPLACE one ONE ALL WORDS", "1"));
  ok("arexx REPLACE none: RC 5", rx("REPLACE zzz y ALL") == 5);
  ok("arexx SELECTALL", rx_ok("SELECTALL") && th.e.anchor.para == 0 && th.e.caret.para == d->np - 1);
  ok("arexx TAB, LINEBREAK, PAGEBREAK", rx_ok("GOTO 2") && rx_ok("TAB") && d->p[1]->t[0] == '\t' && rx_ok("LINEBREAK") && rx_ok("PAGEBREAK"));
  ok("arexx unknown command: RC 20", rx("FROBNICATE") == 20 && strstr(rx_last_error(), "FROBNICATE"));
  ok("arexx bad argument: RC 10", rx("GOTO PARAGRAPH=x") == 10);
  ok("arexx lower case command", rx_ok("gototop") && th.e.caret.para == 0);
  /* Latin-1 lines and results (as on the Amiga) */
  host.latin1 = 1;
  ok("arexx Latin-1 in", rx_ok("GOTOEND") && rx_ok("TEXT \xE9t\xE9") && strstr(d->p[d->np - 1]->t, "\xC3\xA9t\xC3\xA9") != NULL);
  ok("arexx Latin-1 out", rx_ok("FIND \xE9t\xE9") && !strcmp(res.data, "1") && rx_is("GETTEXT", "\xE9t\xE9"));
  host.latin1 = 0;
}

static void format_commands(void)
{
  Doc *d;
  const CharFmt *f;
  setup("Some words to format.\nA second paragraph.");
  d = th.docs[0];
  rx("SELECT PARAGRAPH 1 CHAR 0 COUNT 4");
  ok("arexx BOLD toggles", rx_ok("BOLD") && (para_fmt_at(d->p[0], 1)->flags & CF_BOLD));
  ok("arexx BOLD OFF", rx_ok("BOLD OFF") && !(para_fmt_at(d->p[0], 1)->flags & CF_BOLD));
  ok("arexx BOLD ON twice stays on", rx_ok("BOLD ON") && rx_ok("BOLD ON") && (para_fmt_at(d->p[0], 1)->flags & CF_BOLD));
  ok("arexx ITALIC UNDERLINE STRIKE", rx_ok("ITALIC") && rx_ok("UNDERLINE ON") && rx_ok("STRIKE") &&
     (para_fmt_at(d->p[0], 1)->flags & (CF_ITALIC | CF_UNDERLINE | CF_STRIKE)) == (CF_ITALIC | CF_UNDERLINE | CF_STRIKE));
  ok("arexx SUPERSCRIPT then SUBSCRIPT ON", rx_ok("SUPERSCRIPT ON") && rx_ok("SUBSCRIPT ON") && (para_fmt_at(d->p[0], 1)->flags & (CF_SUB | CF_SUPER)) == CF_SUB);
  ok("arexx CAPS", rx_ok("CAPS ON") && (para_fmt_at(d->p[0], 1)->flags & CF_CAPS));
  ok("arexx FONT", rx_ok("FONT Liberation Serif") && !strcmp(d->fonts[para_fmt_at(d->p[0], 1)->font], "Liberation Serif"));
  ok("arexx SIZE", rx_ok("SIZE 14.5") && para_fmt_at(d->p[0], 1)->size == 29);
  ok("arexx SIZE bad", rx("SIZE 0") == 10 && rx("SIZE big") == 10);
  ok("arexx COLOR", rx_ok("COLOR #FF8000") && para_fmt_at(d->p[0], 1)->color == 0xFF8000 && rx("COLOR purple") == 10);
  ok("arexx HIGHLIGHT", rx_ok("HIGHLIGHT FFFF00") && para_fmt_at(d->p[0], 1)->hl == (HL_ON | 0xFFFF00));
  ok("arexx GETFORMAT", rx_ok("GETFORMAT STEM f") && var_is("F.FONT", "Liberation Serif") && var_is("F.SIZE", "14.5") && var_is("F.BOLD", "1") &&
     var_is("F.SUBSCRIPT", "1") && var_is("F.COLOR", "FF8000") && var_is("F.HIGHLIGHT", "FFFF00") && var_is("F.ALIGN", "LEFT") && var_is("F.STYLE", "Normal"));
  ok("arexx GETFORMAT in RESULT", rx_ok("GETFORMAT") && strstr(res.data, "BOLD=1") && strstr(res.data, "FONT=\"Liberation Serif\""));
  ok("arexx SETFORMAT", rx_ok("SETFORMAT BOLD=0 ITALIC=OFF SIZE=10 COLOUR=AUTO SMALLCAPS=1 HIDDEN=1 HIGHLIGHT=NONE") &&
     (f = para_fmt_at(d->p[0], 1)) && !(f->flags & (CF_BOLD | CF_ITALIC)) && f->size == 20 && f->color == COLOR_AUTO && (f->fx & FX_SMALLCAPS) &&
     (f->fx2 & FX2_HIDDEN) && !f->hl && (f->flags & CF_UNDERLINE));
  ok("arexx SETFORMAT nothing: RC 10", rx("SETFORMAT") == 10);
  ok("arexx SETFORMAT FONT, only the selection", rx_ok("SETFORMAT FONT=\"Liberation Mono\"") && strcmp(d->fonts[para_fmt_at(d->p[0], 6)->font], "Liberation Mono"));
  ok("arexx CLEARFORMAT", rx_ok("CLEARFORMAT") && !(para_fmt_at(d->p[0], 1)->flags & CF_UNDERLINE));
  ok("arexx ALIGN", rx_ok("ALIGN CENTER") && d->p[0]->pf.align == AL_CENTER && rx("ALIGN sideways") == 10);
  ok("arexx SETPARAGRAPH", rx_ok("SETPARAGRAPH ALIGN=JUSTIFY LEFT=1cm FIRST=-0.5cm BEFORE=6 AFTER=12pt LINESPACING=1.5 KEEPNEXT=1 OUTLINELEVEL=2") &&
     d->p[0]->pf.align == AL_JUSTIFY && d->p[0]->pf.left == 567 && d->p[0]->pf.first == -283 && d->p[0]->pf.before == 120 && d->p[0]->pf.after == 240 &&
     d->p[0]->pf.line == 360 && d->p[0]->pf.linerule == LS_AUTO && d->p[0]->pf.keepnext && d->p[0]->pf.outlvl == 2);
  ok("arexx SETPARAGRAPH exact line", rx_ok("SETPARAGRAPH LINESPACING==14pt") && d->p[0]->pf.linerule == LS_EXACT && d->p[0]->pf.line == 280);
  /* (issue 13) tab stops */
  ok("arexx SETPARAGRAPH TABS", rx_ok("SETPARAGRAPH TABS=\"R16cm/DOT,C8cm,L2in\"") && d->p[0]->pf.tabs[0] == 2880 && d->p[0]->pf.tabkind[0] == TAB_LEFT &&
     d->p[0]->pf.tabs[1] == 4536 && d->p[0]->pf.tabkind[1] == TAB_CENTER && d->p[0]->pf.tabs[2] == 9072 && d->p[0]->pf.tabkind[2] == TAB_RIGHT &&
     d->p[0]->pf.tablead[2] == LEAD_DOT && d->p[0]->pf.tabs[3] == 0);
  ok("arexx GETFORMAT TABS", rx_ok("GETFORMAT STEM p") && var_is("P.TABS", "L2880,C4536,R9072/DOT"));
  ok("arexx SETPARAGRAPH TABS in twips", rx_ok("SETPARAGRAPH TABS=R9026") && d->p[0]->pf.tabs[0] == 9026 && d->p[0]->pf.tabkind[0] == TAB_RIGHT && !d->p[0]->pf.tabs[1]);
  ok("arexx SETPARAGRAPH TABS decimal", rx_ok("SETPARAGRAPH TABS=D3cm") && d->p[0]->pf.tabkind[0] == TAB_DECIMAL);
  ok("arexx SETPARAGRAPH TABS undoes", rx_ok("UNDO") && d->p[0]->pf.tabs[0] == 9026);
  ok("arexx SETPARAGRAPH TABS bad", rx("SETPARAGRAPH TABS=X5cm") == 10 && rx("SETPARAGRAPH TABS=B5cm") == 10 && rx("SETPARAGRAPH TABS=R5cm/STARS") == 10 &&
     rx("SETPARAGRAPH TABS=\"L1cm,L1cm\"") == 10 && d->p[0]->pf.tabs[0] == 9026);
  ok("arexx SETPARAGRAPH TABS=NONE clears", rx_ok("SETPARAGRAPH TABS=NONE") && !d->p[0]->pf.tabs[0]);
  ok("arexx GETFORMAT paragraph", rx_ok("GETFORMAT STEM p") && var_is("P.ALIGN", "JUSTIFY") && var_is("P.LEFT", "28.35") && var_is("P.KEEPNEXT", "1"));
  ok("arexx BULLETS, NUMBERING", rx_ok("BULLETS") && d->p[0]->pf.list && rx_ok("NUMBERING"));
  ok("arexx INDENT, OUTDENT", rx_ok("INDENT") && rx_ok("OUTDENT"));
  /* styles */
  ok("arexx STYLE by name", rx_ok("GOTO 2") && rx_ok("STYLE Heading 1") && str_ieq(d->styles[d->p[1]->pf.style].name, "Heading 1"));
  ok("arexx GETSTYLE", rx_is("GETSTYLE", "Heading 1"));
  ok("arexx STYLE unknown", rx("STYLE Nonesuch") == 10);
  ok("arexx STYLES", rx_ok("STYLES PARAGRAPH STEM st") && atoi(var("ST.COUNT")) >= 5 && var_is("ST.1", "Normal"));
  ok("arexx NEWSTYLE", rx_ok("NEWSTYLE \"My Style\" BASEDON Normal") && doc_style_by_name(d, "My Style") >= 0 && rx("NEWSTYLE \"My Style\"") == 10);
  ok("arexx NEWSTYLE CHARACTER, applied", rx_ok("NEWSTYLE Loud CHARACTER") && d->styles[doc_style_by_name(d, "Loud")].type == ST_CHAR &&
     rx_ok("SELECT PARAGRAPH 1 CHAR 5 COUNT 5") && rx_ok("STYLE Loud") && para_fmt_at(d->p[0], 6)->cstyle == doc_style_by_name(d, "Loud"));
    ok("arexx DELETESTYLE", rx_ok("DELETESTYLE My Style") && rx("STYLE My Style") == 10 && rx("DELETESTYLE My Style") == 10);
}

static void table_commands(void)
{
  Doc *d;
  setup("Before the table");
  d = th.docs[0];
  ok("arexx INSERTTABLE", rx_ok("GOTOEND") && rx_ok("NEWPARAGRAPH") && rx_ok("INSERTTABLE 3 2") && d->ntables == 1);
  ok("arexx INSERTTABLE bad", rx("INSERTTABLE 0 2") == 10);
  ok("arexx TABLEINFO", rx_ok("TABLEINFO STEM ti") && var_is("TI.TABLES", "1") && var_is("TI.ROWS", "3") && var_is("TI.COLUMNS", "2") && var_is("TI.INTABLE", "1"));
  ok("arexx SETCELL, GETCELL", rx_ok("SETCELL 1 1 Name") && rx_ok("SETCELL 1 2 Age") && rx_ok("SETCELL 2 1 Bob") && rx_ok("SETCELL 2 2 42") &&
     rx_ok("SETCELL 3 1 Ann") && rx_ok("SETCELL 3 2 7") && rx_is("GETCELL 2 1", "Bob") && rx_is("GETCELL ROW=1 COLUMN=2 TABLE=1", "Age"));
  ok("arexx SETCELL replaces", rx_ok("SETCELL 2 1 Robert") && rx_is("GETCELL 2 1", "Robert"));
  ok("arexx GETCELL out of the table", rx("GETCELL 9 9") == 10 && rx("GETCELL 1 1 TABLE 2") == 10);
  ok("arexx GOTOCELL", rx_ok("GOTOCELL 3 2") && rx_ok("TABLEINFO STEM ti") && var_is("TI.ROW", "3") && var_is("TI.COLUMN", "2"));
  ok("arexx TABLESORT", rx_ok("TABLESORT 1 HEADER") && rx_is("GETCELL 2 1", "Ann") && rx_ok("TABLESORT 2 NUMERIC DESCENDING HEADER") && rx_is("GETCELL 2 1", "Robert"));
  ok("arexx TABLEROW BELOW", rx_ok("GOTOCELL 1 1") && rx_ok("TABLEROW BELOW") && rx_ok("TABLEINFO STEM ti") && var_is("TI.ROWS", "4") && rx_is("GETCELL 3 1", "Robert"));
  ok("arexx TABLEROW DELETE", rx_ok("GOTOCELL 2 1") && rx_ok("TABLEROW DELETE") && rx_ok("TABLEINFO STEM ti") && var_is("TI.ROWS", "3"));
  ok("arexx TABLECOLUMN", rx_ok("TABLECOLUMN RIGHT") && rx_ok("TABLEINFO STEM ti") && var_is("TI.COLUMNS", "3") && rx_ok("TABLECOLUMN DELETE") &&
     rx_ok("TABLEINFO STEM ti") && var_is("TI.COLUMNS", "2"));
  ok("arexx TABLESTYLE", rx("TABLESTYLE Nonesuch") == 10 && rx_ok("TABLESTYLE NONE"));
  ok("arexx MERGECELLS", rx_ok("SELECT PARAGRAPH 2 TOPARAGRAPH 3") && rx_ok("MERGECELLS"));
  ok("arexx SPLITCELL", rx_ok("GOTOCELL 1 1") && rx_ok("SPLITCELL 2"));
  ok("arexx TABLETOTEXT", rx_ok("TABLETOTEXT SEPARATOR=COMMA") && d->ntables >= 1 && rx_ok("TABLEINFO STEM ti") && var_is("TI.INTABLE", "0"));
  ok("arexx table commands outside a table", rx("TABLEROW BELOW") == 10 && rx("DELETETABLE") == 10);
  ok("arexx TEXTTOTABLE", rx_ok("SELECT PARAGRAPH 2 TOPARAGRAPH 3") && rx_ok("TEXTTOTABLE SEPARATOR=COMMA") && rx_ok("TABLEINFO STEM ti") && var_is("TI.INTABLE", "1"));
  ok("arexx DELETETABLE", rx_ok("DELETETABLE") && rx_ok("TABLEINFO STEM ti") && var_is("TI.INTABLE", "0") && var_is("TI.TABLES", "0"));
}

static void doc_commands(void)
{
  Doc *d;
  setup("A document for the file commands.");
  d = th.docs[0];
  ok("arexx GETFILENAME empty", rx_is("GETFILENAME", ""));
  ok("arexx SAVE without a name: RC 10", rx("SAVE") == 10);
  ok("arexx SETPROPERTY", rx_ok("SETPROPERTY TITLE=\"The Title\" AUTHOR=Writer SUBJECT=Tests KEYWORDS=\"a, b\" COMPANY=Bureau") &&
     !strcmp(d->title, "The Title") && !strcmp(d->author, "Writer"));
  ok("arexx SETPROPERTY nothing", rx("SETPROPERTY") == 10);
  ok("arexx SAVEAS", rx_ok("SAVEAS /tmp/quill_rx_a.docx") && rx_is("GETFILENAME", "/tmp/quill_rx_a.docx"));
  ok("arexx SAVEAS FORMAT", rx_ok("SAVEAS /tmp/quill_rx_b.docx FORMAT=odt") && rx_is("GETFILENAME", "/tmp/quill_rx_b.odt"));
  ok("arexx SAVEAS unknown format", rx("SAVEAS /tmp/x FORMAT=xyz") == 10 && rx("SAVEAS /tmp/quill_rx_noext") == 10);
  ok("arexx SAVE", rx_ok("SAVE"));
  ok("arexx EXPORT keeps the name", rx_ok("EXPORT /tmp/quill_rx_c.rtf") && rx_ok("EXPORT /tmp/quill_rx_c FORMAT=html") && rx_ok("EXPORT /tmp/quill_rx_c.md") &&
     rx_ok("EXPORT /tmp/quill_rx_c.txt") && rx_is("GETFILENAME", "/tmp/quill_rx_b.odt"));
  {
    size_t n;
    u8 *t = file_read("/tmp/quill_rx_c.txt", &n);
    ok("arexx EXPORT text", t && n >= 33 && !memcmp(t, "A document for the file commands.", 33));
    free(t);
  }
  ok("arexx EXPORTPDF", rx_ok("EXPORTPDF /tmp/quill_rx_d.pdf FROM 1 TO 1"));
  {
    size_t n;
    u8 *t = file_read("/tmp/quill_rx_d.pdf", &n);
    ok("arexx EXPORTPDF wrote a PDF", t && n > 100 && !memcmp(t, "%PDF-", 5));
    free(t);
  }
  ok("arexx SAVEAS .pdf", rx_ok("EXPORT /tmp/quill_rx_e FORMAT=PDF"));
  ok("arexx DOCINFO", rx_ok("DOCINFO STEM di") && var_is("DI.TITLE", "The Title") && var_is("DI.AUTHOR", "Writer") && var_is("DI.SUBJECT", "Tests") &&
     var_is("DI.KEYWORDS", "a, b") && var_is("DI.COMPANY", "Bureau") && var_is("DI.WORDS", "6") && var_is("DI.PARAGRAPHS", "1") && var_is("DI.PAGES", "1") &&
     var_is("DI.FILENAME", "/tmp/quill_rx_b.odt"));
  ok("arexx DOCINFO VAR", rx_ok("DOCINFO VAR=x") && strstr(var("X"), "TITLE=\"The Title\""));
  ok("arexx WORDCOUNT", rx_is("WORDCOUNT", "6") && rx_ok("WORDCOUNT STEM wc") && var_is("WC.CHARACTERS", "33") && var_is("WC.CHARACTERSNOSPACES", "28") &&
     var_is("WC.PAGES", "1"));
  ok("arexx GETWORDS, GETPAGES", rx_is("GETWORDS", "6") && rx_is("GETPAGES", "1") && rx_ok("GETWORDS VAR words") && var_is("WORDS", "6"));
  ok("arexx NEW", rx_ok("NEW") && th.ndocs == 2 && th.cur == 1);
  ok("arexx OPEN", rx_ok("OPEN /tmp/quill_rx_a.docx") && th.ndocs == 3 && rx_is("GETTEXT ALL", "A document for the file commands."));
  ok("arexx OPEN missing", rx("OPEN /tmp/quill_rx_nonesuch.docx") == 10);
  ok("arexx WINDOWS", rx_ok("WINDOWS STEM w") && var_is("W.COUNT", "3") && var_is("W.1", "/tmp/quill_rx_b.odt") && var_is("W.2", "(Untitled)"));
  ok("arexx WINDOW", rx_ok("WINDOW 1") && th.cur == 0 && rx("WINDOW 7") == 10);
  ok("arexx CLOSE", rx_ok("WINDOW 2") && rx_ok("CLOSE FORCE") && th.ndocs == 2);
  ok("arexx MODIFIED", rx_ok("MODIFIED"));
  ok("arexx PRINT and ACTIVATE need the window", rx("PRINT") == 10 && rx("ACTIVATE") == 10);
  ok("arexx VERSION", rx_is("VERSION", "Quill"));
  ok("arexx LASTERROR", rx("WINDOW 9") == 10 && rx_ok("LASTERROR VAR e") && strstr(var("E"), "no such window"));
}

static void field_commands(void)
{
  Doc *d;
  setup("Fields: ");
  d = th.docs[0];
  ok("arexx INSERTFIELD", rx_ok("GOTOEND") && rx_ok("INSERTFIELD NUMWORDS") && d->nfields >= 1);
  ok("arexx FIELDS", rx_ok("FIELDS STEM fl") && var_is("FL.COUNT", "1") && strstr(var("FL.1"), "NUMWORDS"));
  ok("arexx FIELDCODES", rx_ok("FIELDCODES ON") && d->fieldcodes && rx_ok("FIELDCODES OFF") && !d->fieldcodes);
  ok("arexx UPDATEFIELDS", rx_ok("TEXT  more words here") && rx_is("UPDATEFIELDS ALL", "1"));
  ok("arexx BOOKMARK", rx_ok("SELECT PARAGRAPH 1 CHAR 0 COUNT 6") && rx_ok("BOOKMARK Start") && rx_ok("BOOKMARKS STEM bm") && var_is("BM.COUNT", "1") &&
     var_is("BM.1", "Start"));
  ok("arexx GOTO BOOKMARK", rx_ok("GOTOEND") && rx_ok("GOTO BOOKMARK Start") && rx_is("GETTEXT", "Fields") && rx("GOTO BOOKMARK None") == 5);
  ok("arexx LINK", rx_ok("LINK https://example.com/ TEXT=Example") && d->nlinks >= 1);
  ok("arexx COMMENT", rx_ok("SELECT PARAGRAPH 1 CHAR 0 COUNT 6") && rx_ok("COMMENT AUTHOR=Reviewer Check this") && d->ncomments == 1 &&
     rx_ok("COMMENTS STEM cm") && var_is("CM.COUNT", "1") && var_is("CM.1", "Reviewer: Check this"));
  ok("arexx TRACKCHANGES", rx_ok("TRACKCHANGES ON") && th.track && rx_ok("TRACKCHANGES ON") && th.track);
  ok("arexx tracked typing", rx_ok("GOTOEND") && rx_ok("TEXT  new") && rx_ok("NEXTCHANGE"));
  ok("arexx REJECTALL", rx_ok("REJECTALL") && !strstr(d->p[0]->t, " new"));
  ok("arexx tracked, ACCEPTALL", rx_ok("GOTOEND") && rx_ok("TEXT \" kept\"") && rx_ok("ACCEPTALL") && strstr(d->p[0]->t, " kept"));
  /* (found on Copperline: Accept All took the caret to the document's start) */
  ok("arexx ACCEPTALL leaves the caret where it was", rx_ok("GETTEXT") && res.data && strstr(res.data, " kept") && rx_ok("TRACKCHANGES OFF") && !th.track);
  ok("arexx text that starts with a space: quoted", rx_ok("TEXT \" x\"") && rx_ok("GETTEXT") && res.data && strlen(res.data) > 7 && !strcmp(res.data + strlen(res.data) - 7, " kept x"));
}

static void merge_commands(void)
{
  Doc *d;
  static const char csv[] = "Name,Town\nAnn,Leeds\nBob,York\nCy,Ely\n";
  file_write("/tmp/quill_rx_people.csv", csv, sizeof csv - 1);
  setup("Dear ");
  d = th.docs[0];
  ok("arexx MERGEDATA", rx_is("MERGEDATA /tmp/quill_rx_people.csv", "3") && d->merge);
  ok("arexx MERGEDATA missing", rx("MERGEDATA /tmp/quill_rx_nonesuch.csv") == 10);
  ok("arexx MERGEFIELD", rx_ok("GOTOEND") && rx_ok("MERGEFIELD Name") && rx_ok("TEXT \" of \"") && rx_ok("MERGEFIELD Town"));
  ok("arexx MERGEINFO", rx_ok("MERGEINFO STEM mi") && var_is("MI.RECORDS", "3") && var_is("MI.NAMES", "Name,Town"));
  ok("arexx MAILMERGE to a document", rx_is("MAILMERGE /tmp/quill_rx_merged.docx", "3"));
  {
    unsigned lost;
    char err[100];
    Doc *m = doc_load_file("/tmp/quill_rx_merged.docx", &lost, err, sizeof err);
    char *t = m ? all(m) : NULL;
    ok("arexx MAILMERGE: each record", t && strstr(t, "Dear Ann of Leeds") && strstr(t, "Dear Bob of York") && strstr(t, "Dear Cy of Ely"));
    free(t); doc_free(m);
  }
  ok("arexx MAILMERGE FROM TO", rx_is("MAILMERGE /tmp/quill_rx_merged2.docx FROM 2 TO 3", "2") && rx("MAILMERGE /tmp/x.docx FROM 3 TO 9") == 10);
  ok("arexx MAILMERGE to PDF", rx_is("MAILMERGE /tmp/quill_rx_merged.pdf", "3"));
}

static void misc_commands(void)
{
  int i, n0;
  setup("Spelling tset here.");
  spell_load_mem(&th.sp, "test\nhere\nspelling\n", 20);
  ok("arexx CHECKWORD", rx_is("CHECKWORD test", "1") && rx_is("CHECKWORD tset STEM sg", "0") && atoi(var("SG.COUNT")) >= 1 && var_is("SG.1", "test"));
  ok("arexx COMMANDS", rx_ok("COMMANDS STEM c") && atoi(var("C.COUNT")) == rx_command_count() + RX_NUI_NAMES && var_is("C.1", "NEW"));
  ok("arexx COMMANDS MENUS", rx_ok("COMMANDS MENUS STEM c") && atoi(var("C.COUNT")) == RX_NUI_NAMES);
  ok("arexx QUILLHELP", rx_is("QUILLHELP SAVEAS", "FILE/A,FORMAT/K") && rx_ok("QUILLHELP ZOOM100") && strstr(res.data, "100") && rx("QUILLHELP nonesuch") == 10);
  /* the menus' commands reach the host with their ids */
  n0 = th.ncmds;
  for (i = 0; i < RX_NUI_NAMES; i++) {
    char line[80];
    sprintf(line, "CMD %s", rx_ui_names[i].name);
    if (rx(line) || th.lastid != rx_ui_names[i].id || th.lasthas) break;
  }
  ok("arexx CMD: every menu and ribbon command by name", i == RX_NUI_NAMES && th.ncmds - n0 == RX_NUI_NAMES);
  ok("arexx a menu command as a command of its own", rx_ok("ZOOM100") && th.lastid == 37 && !th.lasthas);
  {
    int k;
    for (k = 0; k < RX_NUI_NAMES && strcmp(rx_ui_names[k].name, "ZOOMDD"); k++) ;
    ok("arexx a list's entry", k < RX_NUI_NAMES && rx_ok("ZOOMDD ENTRY 2") && th.lastid == rx_ui_names[k].id && th.lasthas && th.lastval == 2 &&
       rx_ok("CMD ZOOMDD ENTRY=3") && th.lastval == 3);
  }
  {
    char line[40];
    sprintf(line, "CMD %lu", (unsigned long)rx_ui_names[5].id);
    ok("arexx CMD by number", rx_ok(line) && th.lastid == rx_ui_names[5].id && rx("CMD 999999") == 10 && rx("CMD NONESUCH") == 10);
  }
  ok("arexx CUT through the menus", rx_ok("CUT") && th.lastid == 10);
  spell_free(&th.sp);
}

/* (0.16-test4 report, issue 14) a style changed, then paragraphs made after it (TOC's title, a split)
   carry the style as it is now, base styles included; and laid out so */
static void style_changes_reach_new_paras(void)
{
  Doc *d;
  int h1, th1;
  u32 i, toch = 0, page_of_contents = 0;
  setup("Book title\nChapter one\nSome text.\nChapter two\nMore text.");
  d = th.docs[0];
  h1 = doc_style_by_name(d, "Heading 1");
  ok("style change: headings", rx_ok("GOTO 2") && rx_ok("STYLE Heading 1") && rx_ok("GOTO 4") && rx_ok("STYLE Heading 1"));
  ok("style change: STYLEPAGEBREAK", rx_ok("STYLEPAGEBREAK \"Heading 1\" ON") && d->styles[h1].pf.pagebreak && d->p[1]->pf.pagebreak);
  ok("style change: TOC", rx_ok("GOTO 2") && rx_ok("TOC"));
  for (i = 0; i < d->np; i++) if (!strcmp(d->p[i]->t, "Contents")) toch = i;
  th1 = toch ? d->p[toch]->pf.style : -1;
  ok("style change: TOC Heading based on Heading 1, its page break too", toch && th1 > 0 && d->styles[th1].pf.pagebreak && d->p[toch]->pf.pagebreak);
  {
    Layout *L = th.L;
    if (L) {
      lay_update(L);
      for (i = 0; i < L->nplaced; i++) {
        if (L->placed[i].para == toch && !page_of_contents) page_of_contents = L->placed[i].page + 1;
      }
    }
    ok("style change: laid out, Contents on page 2", L && page_of_contents == 2);
  }
  ok("style change: turned off and on again, the TOC Heading follows its base", rx_ok("STYLEPAGEBREAK \"Heading 1\" OFF") && !d->p[toch]->pf.pagebreak &&
     rx_ok("STYLEPAGEBREAK \"Heading 1\" ON") && d->p[toch]->pf.pagebreak);
  /* a Heading 1 split at its start: both halves break the page */
  for (i = 0; i < d->np && strcmp(d->p[i]->t, "Chapter two"); i++) {}
  ok("style change: split a heading", i < d->np && rx_ok("STYLEPAGEBREAK \"Heading 1\" OFF") && rx_ok("STYLEPAGEBREAK \"Heading 1\" ON"));
  {
    Pos at;
    at.para = i; at.off = 0;
    th.e.caret = at; th.e.anchor = at;
    ok("style change: NEWPARAGRAPH at its start", rx_ok("NEWPARAGRAPH") && d->p[i]->pf.style == h1 && d->p[i + 1]->pf.style == h1 &&
       d->p[i]->pf.pagebreak && d->p[i + 1]->pf.pagebreak);
  }
}
/* (feedback 1, item 2) the commands a script needs to make a book */
static void book_commands(void)
{
  Doc *d;
  char *t;
  int k, h1, before;
  Pos st, en;
  setup("Book title\nChapter one\nSome text.\nChapter two\nMore text.");
  d = th.docs[0];
  h1 = doc_style_by_name(d, "Heading 1");
  ok("arexx book: headings", h1 >= 0 && rx_ok("GOTO 2") && rx_ok("STYLE Heading 1") && rx_ok("GOTO 4") && rx_ok("STYLE Heading 1"));
  ok("arexx TOC at the caret", rx_ok("GOTO 2") && rx_ok("TOC") && refs_block_find(d, BK_TOC, 0, &st, &en) >= 0 && st.para == 2 &&
     !strcmp(d->p[1]->t, "Contents"));        /* (its "Contents" title first, the field's paragraphs after) */
  {
    /* the caret goes after the table, on "Chapter one" */
    Pos c = th.e.caret;
    ok("arexx TOC: caret after it", d->p[c.para]->pf.style == h1 && !strncmp(d->p[c.para]->t, "Chapter one", 11));
  }
  t = all(d);
  ok("arexx TOC lists the headings", t && strstr(t, "Chapter one") != strstr(t, "Chapter one\n") + 0 && strstr(t, "Chapter two"));
  free(t);
  before = (int)d->np;
  ok("arexx TOC UPDATE", rx_ok("TOC UPDATE") && (int)d->np == before);
  setup("No headings at all.");
  ok("arexx TOC UPDATE without one: RC 5", rx("TOC UPDATE") == 5);

  setup("Body text.");
  d = th.docs[0];
  ok("arexx HEADER", rx_ok("HEADER My Book - %p of %n"));
  t = story_text(&d->hdr[HF_DEFAULT]);
  ok("arexx HEADER: text and page fields", t && !strcmp(t, "My Book - {page} of {pages}"));
  free(t);
  ok("arexx FOOTER ALIGN RIGHT FIRSTPAGE", rx_ok("FOOTER ALIGN=RIGHT FIRSTPAGE Page %p") && d->titlepg && d->ftr[HF_DEFAULT].np == 1 &&
     d->ftr[HF_DEFAULT].p[0]->pf.align == AL_RIGHT && d->ftr[HF_FIRST].np <= 1 && (!d->ftr[HF_FIRST].np || !d->ftr[HF_FIRST].p[0]->len));
  ok("arexx FOOTER %%", rx_ok("FOOTER SAMEFIRST 100%% sure") && !d->titlepg);
  t = story_text(&d->ftr[HF_DEFAULT]);
  ok("arexx FOOTER: %% is a percent sign", t && !strcmp(t, "100% sure"));
  free(t);
  {
    /* (issue 13) Word's Header and Footer styles: a centre tab mid-way, a right tab at the right margin */
    int hk = doc_style(d, "Header");
    i32 w = d->page.width - d->page.left - d->page.right;
    ok("arexx HEADER: the Header style made with Word's tabs", hk > 0 && d->styles[hk].pf.tabs[0] == w / 2 && d->styles[hk].pf.tabkind[0] == TAB_CENTER &&
       d->styles[hk].pf.tabs[1] == w && d->styles[hk].pf.tabkind[1] == TAB_RIGHT && d->hdr[HF_DEFAULT].p[0]->pf.style == hk &&
       d->hdr[HF_DEFAULT].p[0]->pf.tabs[1] == w);
    ok("arexx HEADER TABS", rx_ok("HEADER TABS=\"R9026\" Title\t%p") && d->hdr[HF_DEFAULT].p[0]->pf.tabs[0] == 9026 && !d->hdr[HF_DEFAULT].p[0]->pf.tabs[1] &&
       strchr(d->hdr[HF_DEFAULT].p[0]->t, '\t'));
    ok("arexx FOOTER TABS bad", rx("FOOTER TABS=Q1 x") == 10);
    ok("arexx FOOTER: Footer style too", rx_ok("FOOTER left\t\tright") && doc_style(d, "Footer") > 0 && d->ftr[HF_DEFAULT].p[0]->pf.tabs[1] == w);
  }
  ok("arexx HEADER bad ALIGN", rx("HEADER ALIGN=MIDDLE x") == 10);
  ok("arexx HEADER empty: none", rx_ok("HEADER") && (!d->hdr[HF_DEFAULT].np || !d->hdr[HF_DEFAULT].p[0]->len));

  k = doc_style_by_name(d, "Heading 1");
  ok("arexx STYLEPAGEBREAK ON", rx_ok("STYLEPAGEBREAK \"Heading 1\" ON") && d->styles[k].pf.pagebreak);
  ok("arexx STYLEPAGEBREAK reaches paragraphs", rx_ok("STYLE Heading 1") && d->p[0]->pf.pagebreak);
  ok("arexx STYLEPAGEBREAK OFF", rx_ok("STYLEPAGEBREAK \"Heading 1\" OFF") && !d->styles[k].pf.pagebreak && !d->p[0]->pf.pagebreak);
  ok("arexx STYLEPAGEBREAK no style", rx("STYLEPAGEBREAK Nonesuch ON") == 10);
  ok("arexx STYLEPAGEBREAK undoes", rx_ok("STYLEPAGEBREAK \"Heading 1\" ON") && rx_ok("UNDO") && !d->styles[k].pf.pagebreak);

  ok("arexx STYLESET by name", rx_ok("STYLESET Modern"));
  ok("arexx STYLESET by number", rx_ok("STYLESET 3") && rx("STYLESET 99") == 10 && rx("STYLESET Nonesuch") == 10);
  ok("arexx THEMEFONTS", rx_ok("THEMEFONTS Calibri / Cambria") && !strcmp(d->fonts[d->styles[0].cf.font], "Calibri"));
  ok("arexx THEMEFONTS by number", rx_ok("THEMEFONTS 6") && !strcmp(d->fonts[d->styles[0].cf.font], "Times New Roman"));
  {
    u32 before_c = d->styles[k].cf.color;
    ok("arexx COLORSET", rx_ok("COLORSET Red") && d->styles[k].cf.color != before_c && rx_ok("COLOURSET 1") && rx("COLORSET 0") == 10);
  }
  ok("arexx PROPERTIES", rx_ok("PROPERTIES TITLE=\"A Book\" AUTHOR=Writer SUBJECT=Things") && !strcmp(d->title, "A Book") &&
     !strcmp(d->author, "Writer") && !strcmp(info_str(d, IP_SUBJECT), "Things"));
}
/* (feedback 1, item 10) one version everywhere */
static void version_check(void)
{
  size_t n;
  char *readme = (char *)file_read("README.md", &n), *inst;
  char want[80];
  ok("version: README names it", readme && strstr(readme, QUILL_NAME " is a native word processor"));
  free(readme);
  inst = (char *)file_read("tools/Install-Quill", &n);
  snprintf(want, sizeof want, "(set #version \"%s\")", QUILL_VERSION);
  ok("version: Install-Quill names it", inst && strstr(inst, want) && strstr(inst, "Install-Quill " QUILL_VERSION " (" QUILL_DATE ")"));
  free(inst);
}

void test_wp_arexx(void)
{
  int i;
  buf_init(&res);
  parser();
  names();
  text_commands();
  format_commands();
  table_commands();
  doc_commands();
  field_commands();
  merge_commands();
  misc_commands();
  book_commands();
  style_changes_reach_new_paras();
  version_check();
  for (i = 0; i < th.ndocs; i++) doc_free(th.docs[i]);
  th.ndocs = 0;
  if (th.L) lay_free(th.L);
  for (i = 0; i < th.nv; i++) free(th.vval[i]);
  buf_free(&res);
  printf("  (%d ARexx commands of Quill's own, %d menu and ribbon commands by name)\n", rx_command_count(), RX_NUI_NAMES);
}
