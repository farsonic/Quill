/*
 * rexx.c - Quill's ARexx commands (core/rexx.h): the ReadArgs-style parser, then the commands, each
 * a function on the host's document, caret and selection. Edits go through the host's edit (the
 * view's MUIM_Quill_Command on the Amiga, ed_command in the tests) or straight to the document in
 * one undo step followed by the host's changed, so the window stays in step either way.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rexx.h"
#include "edit.h"
#include "field.h"
#include "info.h"
#include "merge.h"
#include "table.h"
#include "layout.h"
#include "pdf.h"
#include "spell.h"
#include "docx.h"
#include "toc.h"
#include "refs.h"

static char last_err[200];
const char *rx_last_error(void) { return last_err; }
void rx_set_error(const char *text) { snprintf(last_err, sizeof last_err, "%s", text ? text : ""); }
static int fail(int rc, const char *fmt, const char *s)
{
  snprintf(last_err, sizeof last_err, fmt, s ? s : "");
  return rc;
}

/* ------------------------------------------------------------------ */
/* the parser */
static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int name_eq(const char *a, const char *b, size_t n)
{
  size_t i;
  for (i = 0; i < n; i++) if (!a[i] || up((u8)a[i]) != up((u8)b[i])) return 0;
  return a[n] == 0;
}
static int parse_template(const char *t, RxArgs *a)
{
  a->n = 0;
  if (!t) return 0;
  while (*t) {
    char *nm;
    size_t k = 0;
    int i = a->n;
    if (i >= RX_MAXITEMS) return -1;
    memset(&a->it[i], 0, sizeof a->it[i]);
    nm = a->it[i].name;
    while (*t && *t != '/' && *t != ',' && *t != '=') { if (k < 23) nm[k++] = (char)up((u8)*t); t++; }
    nm[k] = 0;
    if (*t == '=') {
      t++; k = 0;
      while (*t && *t != '/' && *t != ',') { if (k < 23) a->it[i].alias[k++] = (char)up((u8)*t); t++; }
      a->it[i].alias[k] = 0;
    }
    while (*t == '/') {
      switch (up((u8)t[1])) {
      case 'A': a->it[i].fl |= RXA_A; break;
      case 'K': a->it[i].fl |= RXA_K; break;
      case 'S': a->it[i].fl |= RXA_S; break;
      case 'N': a->it[i].fl |= RXA_N; break;
      case 'F': a->it[i].fl |= RXA_F; break;
      case 'M': a->it[i].fl |= RXA_M; break;
      default: return -1;
      }
      t += 2;
    }
    if (*t == ',') t++;
    else if (*t) return -1;
    if (!nm[0]) return -1;
    a->n++;
  }
  return 0;
}
/* the item a word names as a keyword (NAME or NAME=value): its index and *vlen the name's length, -1 */
static int keyword(const RxArgs *a, const char *w, size_t *nlen)
{
  size_t n = 0;
  int i;
  while (w[n] && w[n] != '=') n++;
  for (i = 0; i < a->n; i++)
    if (name_eq(a->it[i].name, w, n) || (a->it[i].alias[0] && name_eq(a->it[i].alias, w, n))) { *nlen = n; return i; }
  return -1;
}
static int parse_long(const char *s, long *v)
{
  long x = 0;
  int neg = 0, any = 0;
  if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
  while (*s >= '0' && *s <= '9') { x = x * 10 + (*s - '0'); s++; any = 1; if (x > 200000000L) return 0; }
  if (!any || *s) return 0;
  *v = neg ? -x : x;
  return 1;
}
/* the next word of the line at *p into the store at *o: quoted ("..." with *" *N *E **) or up to a
   space; 0 at the end. *quoted 1 if it was quoted (so not a keyword) */
static int next_word(const char **p, char **o, const char **word, int *quoted)
{
  const char *s = *p;
  char *d = *o;
  while (*s == ' ' || *s == '\t') s++;
  if (!*s || *s == '\n' || *s == ';') { *p = s; return 0; }
  *word = d; *quoted = 0;
  if (*s == '"') {
    s++; *quoted = 1;
    while (*s && *s != '"') {
      if (*s == '*' && s[1]) {
        s++;
        *d++ = *s == 'N' || *s == 'n' ? '\n' : *s == 'E' || *s == 'e' ? 27 : *s;
        s++;
      } else *d++ = *s++;
    }
    if (*s == '"') s++;
  } else {
    while (*s && *s != ' ' && *s != '\t' && *s != '\n') {
      /* NAME="value with spaces" */
      if (*s == '=' && s[1] == '"') {
        *d++ = '='; s += 2;
        while (*s && *s != '"') { if (*s == '*' && s[1]) { s++; *d++ = *s == 'N' || *s == 'n' ? '\n' : *s; s++; } else *d++ = *s++; }
        if (*s == '"') s++;
        continue;
      }
      *d++ = *s++;
    }
  }
  *d++ = 0;
  *o = d; *p = s;
  return 1;
}
static int set_value(RxArgs *a, int i, const char *v, char *err, size_t errcap)
{
  if (a->it[i].fl & RXA_M) {
    if (a->it[i].nm >= RX_MAXMULTI) { snprintf(err, errcap, "too many values for %s", a->it[i].name); return 10; }
    a->it[i].m[a->it[i].nm++] = v;
    a->it[i].set = 1;
    return 0;
  }
  if (a->it[i].fl & RXA_N && !parse_long(v, &a->it[i].num)) { snprintf(err, errcap, "%s wants a number, not \"%.60s\"", a->it[i].name, v); return 10; }
  a->it[i].s = v; a->it[i].set = 1;
  return 0;
}
int rx_parse(const char *tmpl, const char *line, RxArgs *a, char *err, size_t errcap)
{
  const char *p = line ? line : "";
  char *o;
  int i, rc;
  memset(a, 0, sizeof *a);
  if (parse_template(tmpl, a) < 0) { snprintf(err, errcap, "bad template"); return 20; }
  if (!(a->store = (char *)malloc(strlen(p) * 2 + 8))) { snprintf(err, errcap, "out of memory"); return 10; }
  o = a->store;
  for (;;) {
    const char *w;
    int q, k;
    size_t nl;
    const char *rest;
    /* a /F item not yet filled takes the rest of the line when it is the next one free */
    for (k = 0; k < a->n; k++) if (!a->it[k].set && !(a->it[k].fl & (RXA_K | RXA_S))) break;
    while (*p == ' ' || *p == '\t') p++;
    rest = p;
    if (k < a->n && a->it[k].fl & RXA_F && *p) {
      /* unless the word is a keyword of another item */
      const char *pp = p; char *oo = o; size_t n2;
      int kw = next_word(&pp, &oo, &w, &q) && !q ? keyword(a, w, &n2) : -1;
      if (kw < 0 || kw == k) {
        size_t n = strlen(rest);
        if (kw == k) { rest += n2; if (*rest == '=') rest++; else while (*rest == ' ') rest++; n = strlen(rest); }
        while (n && (rest[n - 1] == '\n' || rest[n - 1] == '\r')) n--;
        if (n >= 2 && rest[0] == '"' && rest[n - 1] == '"' && !memchr(rest + 1, '"', n - 2)) { rest++; n -= 2; }
        memcpy(o, rest, n); o[n] = 0;
        a->it[k].s = o; a->it[k].set = 1; o += n + 1;
        break;
      }
    }
    if (!next_word(&p, &o, &w, &q)) break;
    if (!q && (i = keyword(a, w, &nl)) >= 0) {
      if (a->it[i].fl & RXA_S) { a->it[i].set = 1; continue; }
      if (w[nl] == '=') { if ((rc = set_value(a, i, w + nl + 1, err, errcap))) return rc; continue; }
      if (a->it[i].fl & RXA_F) {
        size_t n;
        while (*p == ' ' || *p == '\t') p++;
        n = strlen(p);
        while (n && (p[n - 1] == '\n' || p[n - 1] == '\r')) n--;
        if (n >= 2 && p[0] == '"' && p[n - 1] == '"' && !memchr(p + 1, '"', n - 2)) { p++; n -= 2; }
        memcpy(o, p, n); o[n] = 0;
        a->it[i].s = o; a->it[i].set = 1;
        break;
      }
      {
        const char *save = p;
        char *so = o;
        const char *w2;
        if (!next_word(&p, &o, &w2, &q)) {
          /* NAME as the last word: a positional value that happens to be the keyword (MERGEFIELD Name) */
          int j;
          p = save; o = so;
          for (j = 0; j < a->n; j++) if (!(a->it[j].fl & (RXA_K | RXA_S)) && (!a->it[j].set || a->it[j].fl & RXA_M)) break;
          if (j == a->n || a->it[j].fl & RXA_K) { snprintf(err, errcap, "%s wants a value", a->it[i].name); return 10; }
          if ((rc = set_value(a, j, w, err, errcap))) return rc;
          continue;
        }
        if ((rc = set_value(a, i, w2, err, errcap))) return rc;
      }
      continue;
    }
    /* positional: the first item free that takes one (a /M item goes on taking them) */
    for (i = 0; i < a->n; i++) {
      unsigned f = a->it[i].fl;
      if (f & (RXA_K | RXA_S)) continue;
      if (!a->it[i].set || f & RXA_M) break;
    }
    if (i == a->n) { snprintf(err, errcap, "\"%.60s\" is more than the command takes", w); return 10; }
    if ((rc = set_value(a, i, w, err, errcap))) return rc;
  }
  for (i = 0; i < a->n; i++)
    if (a->it[i].fl & RXA_A && !a->it[i].set) { snprintf(err, errcap, "%s is required", a->it[i].name); return 10; }
  return 0;
}
void rx_args_free(RxArgs *a) { free(a->store); a->store = NULL; }
static int find_item(const RxArgs *a, const char *name)
{
  int i;
  for (i = 0; i < a->n; i++) if (str_ieq(a->it[i].name, name)) return i;
  return -1;
}
int rx_has(const RxArgs *a, const char *name) { int i = find_item(a, name); return i >= 0 && a->it[i].set; }
const char *rx_str(const RxArgs *a, const char *name) { int i = find_item(a, name); return i >= 0 && a->it[i].set ? a->it[i].s : NULL; }
long rx_num(const RxArgs *a, const char *name, long def) { int i = find_item(a, name); return i >= 0 && a->it[i].set ? a->it[i].num : def; }

/* ------------------------------------------------------------------ */
/* positions and lengths */
long rx_char_of(const Para *p, u32 off)
{
  long n = 0;
  u32 i = 0;
  while (i < off && i < p->len) { i = (u32)utf8_next(p->t, p->len, i); n++; }
  return n;
}
u32 rx_off_of(const Para *p, long ch)
{
  u32 i = 0;
  while (ch > 0 && i < p->len) { i = (u32)utf8_next(p->t, p->len, i); ch--; }
  return i;
}
int rx_length(const char *s, i32 *tw)
{
  /* digits with up to three decimals, in thousandths */
  long whole = 0, frac = 0, scale = 1000, v;
  int neg = 0, any = 0;
  if (*s == '-') { neg = 1; s++; }
  while (*s >= '0' && *s <= '9') { whole = whole * 10 + (*s++ - '0'); any = 1; if (whole > 100000) return 0; }
  if (*s == '.' || *s == ',') { s++; while (*s >= '0' && *s <= '9') { if (scale > 1) { scale /= 10; frac += (*s - '0') * scale; } s++; any = 1; } }
  if (!any) return 0;
  while (*s == ' ') s++;
  v = whole * 1000 + frac;               /* thousandths of the unit */
  if (!*s || str_ieq(s, "pt")) v = v * 20 / 1000;
  else if (str_ieq(s, "cm")) v = v * 567 / 1000;
  else if (str_ieq(s, "mm")) v = v * 567 / 10000;
  else if (str_ieq(s, "in") || str_ieq(s, "\"")) v = v * 1440 / 1000;
  else if (str_ieq(s, "pi")) v = v * 240 / 1000;
  else if (str_ieq(s, "tw") || str_ieq(s, "twips")) v = v / 1000;
  else return 0;
  *tw = (i32)(neg ? -v : v);
  return 1;
}

/* ------------------------------------------------------------------ */
/* the commands */
typedef struct {
  RxHost *h;
  Doc *d;
  RxArgs *a;
  Buf *res;
} Rx;
typedef int (*RxFn)(Rx *r);

/* a value given back: to VAR if the script named one, else RESULT */
static int give(Rx *r, const char *v)
{
  const char *var = rx_str(r->a, "VAR");
  if (var) {
    if (!r->h->setvar || !r->h->setvar(r->h->u, var, v)) return fail(10, "the variable %s couldn't be set", var);
    return 0;
  }
  if (r->res) { r->res->len = 0; buf_adds(r->res, v); }
  return 0;
}
static int givel(Rx *r, long v) { char t[24]; sprintf(t, "%ld", v); return give(r, t); }
/* a stem's entry: STEM.KEY = v (key a number or a field's name) */
static int stem_set(Rx *r, const char *stem, const char *key, const char *v)
{
  char name[160];
  size_t n = strlen(stem);
  if (n > 100) n = 100;
  memcpy(name, stem, n);
  if (!n || name[n - 1] != '.') name[n++] = '.';
  snprintf(name + n, sizeof name - n, "%s", key);
  if (!r->h->setvar || !r->h->setvar(r->h->u, name, v)) return fail(10, "the variable %s couldn't be set", name);
  return 0;
}
static int stem_count(Rx *r, const char *stem, long n)
{
  char t[24];
  int rc;
  sprintf(t, "%ld", n);
  if ((rc = stem_set(r, stem, "COUNT", t))) return rc;
  return stem_set(r, stem, "0", t);
}
static int stem_item(Rx *r, const char *stem, long i, const char *v)
{
  char k[24];
  sprintf(k, "%ld", i);
  return stem_set(r, stem, k, v);
}
/* a record: given as STEM fields, and as "KEY=value KEY=value" in RESULT/VAR */
typedef struct { Buf line; Rx *r; const char *stem; int rc; } Rec;
static void rec_begin(Rec *c, Rx *r) { buf_init(&c->line); c->r = r; c->stem = rx_str(r->a, "STEM"); c->rc = 0; }
static void rec_add(Rec *c, const char *key, const char *v)
{
  if (c->stem && !c->rc) c->rc = stem_set(c->r, c->stem, key, v);
  if (c->line.len) buf_addc(&c->line, ' ');
  buf_adds(&c->line, key); buf_addc(&c->line, '=');
  if (!*v || strchr(v, ' ')) { buf_addc(&c->line, '"'); buf_adds(&c->line, v); buf_addc(&c->line, '"'); }
  else buf_adds(&c->line, v);
}
static void rec_addl(Rec *c, const char *key, long v) { char t[24]; sprintf(t, "%ld", v); rec_add(c, key, t); }
static int rec_end(Rec *c)
{
  int rc = c->rc;
  if (!rc && (!c->stem || rx_has(c->r->a, "VAR"))) rc = give(c->r, c->line.data ? c->line.data : "");
  else if (!rc && c->r->res) c->r->res->len = 0;
  buf_free(&c->line);
  return rc;
}
/* a list: STEM.1 ... (and COUNT), or one entry a line in RESULT/VAR */
typedef struct { Buf all; Rx *r; const char *stem; long n; int rc; } List;
static void list_begin(List *l, Rx *r) { buf_init(&l->all); l->r = r; l->stem = rx_str(r->a, "STEM"); l->n = 0; l->rc = 0; }
static void list_add(List *l, const char *v)
{
  l->n++;
  if (l->stem) { if (!l->rc) l->rc = stem_item(l->r, l->stem, l->n, v); return; }
  if (l->all.len) buf_addc(&l->all, '\n');
  buf_adds(&l->all, v);
}
static int list_end(List *l)
{
  int rc = l->rc;
  if (l->stem) { if (!rc) rc = stem_count(l->r, l->stem, l->n); if (!rc && l->r->res) l->r->res->len = 0; }
  else rc = give(l->r, l->all.data ? l->all.data : "");
  buf_free(&l->all);
  return rc;
}

static void sel(Rx *r, Pos *c, Pos *a) { r->h->get_sel(r->h->u, c, a); }
static void lohi(Rx *r, Pos *lo, Pos *hi)
{
  Pos c, a;
  sel(r, &c, &a);
  if (pos_cmp(c, a) <= 0) { *lo = c; *hi = a; } else { *lo = a; *hi = c; }
}
static void select(Rx *r, Pos a, Pos c) { r->h->set_sel(r->h->u, c, a); }
static int edit(Rx *r, unsigned cmd, long arg)
{
  int e = r->h->edit(r->h->u, cmd, arg);
  if (e == ED_NOTMINE) return fail(10, "this can't be done here", NULL);
  return e & ED_BEEP ? 5 : 0;
}
static void changed(Rx *r) { if (r->h->changed) r->h->changed(r->h->u); }
static const char *shown(const Doc *d, int k);
static int nohost(void) { return fail(10, "not available here", NULL); }
/* a file name for the core's own file calls: the script's (Latin-1 on the Amiga) again, for names
   rx_run made UTF-8 (two at a time) */
static const char *fpath(Rx *r, const char *u)
{
  static char t[2][600];
  static int w;
  char *o = t[w ^= 1];
  if (!u || !r->h->latin1) return u;
  utf8_to_latin1(u, strlen(u), o, sizeof t[0]);
  return o;
}

/* text without the marks that have no width (fields', comments', bookmarks', content controls'),
   pictures and notes as one character each; '\v' as a line break ("\n" between paragraphs) */
static void add_plain(Buf *b, const char *t, u32 n)
{
  u32 i = 0;
  while (i < n) {
    u8 c = (u8)t[i];
    if (c == 0xF3 || c == 0xF4) { i += (u32)utf8_next(t, n, i) - i; continue; }
    if (c == '\v') { buf_addc(b, '\n'); i++; continue; }
    buf_addc(b, c); i++;
  }
}
static void para_plain(Buf *b, const Para *p) { add_plain(b, p->t, p->len); }

/* ---- documents and windows */
static int c_new(Rx *r) { if (!r->h->newdoc) return nohost(); return r->h->newdoc(r->h->u) ? 0 : fail(10, "no new document (out of memory?)", NULL); }
static int c_open(Rx *r)
{
  char err[200] = "";
  if (!r->h->open) return nohost();
  if (!r->h->open(r->h->u, rx_str(r->a, "FILE"), err, sizeof err)) return fail(10, "%s", err[0] ? err : "the file couldn't be opened");
  return 0;
}
/* name with FORMAT's ending put in place of its own ("docx", "pdf", "txt"...) */
static int with_format(Rx *r, const char *path, char *out, size_t cap, int *pdf)
{
  const char *fmt = rx_str(r->a, "FORMAT");
  const char *dot, *slash;
  size_t n;
  *pdf = 0;
  n = strlen(path);
  if (n + 8 >= cap) return fail(10, "the file name is too long", NULL);
  strcpy(out, path);
  if (fmt) {
    int i, known = str_ieq(fmt, "pdf");
    for (i = 0; i < doc_nformats && !known; i++) {
      const char *e = doc_formats[i]->exts;
      size_t k = strlen(fmt);
      while (*e) { if (!strncmp(e, fmt, k) ? (e[k] == 0 || e[k] == '|') : 0) known = 1; e = strchr(e, '|') ? strchr(e, '|') + 1 : e + strlen(e); }
      if (!known) for (e = doc_formats[i]->exts; *e; ) {
        size_t k2 = strcspn(e, "|"), j;
        for (j = 0; j < k && j < k2 && up((u8)e[j]) == up((u8)fmt[j]); j++) ;
        if (j == k && j == k2 && doc_formats[i]->save) known = 1;
        e += k2; if (*e) e++;
      }
    }
    if (!known) return fail(10, "Quill doesn't write the format %s", fmt);
    dot = strrchr(out, '.'); slash = strrchr(out, '/');
    if (!slash) slash = strrchr(out, ':');
    if (dot && (!slash || dot > slash)) *(char *)dot = 0;
    if (strlen(out) + strlen(fmt) + 2 >= cap) return fail(10, "the file name is too long", NULL);
    strcat(out, "."); strcat(out, fmt);
    { char *e = strrchr(out, '.') + 1; for (; *e; e++) if (*e >= 'A' && *e <= 'Z') *e += 32; }
  }
  dot = strrchr(out, '.');
  if (dot && str_ieq(dot, ".pdf")) { *pdf = 1; return 0; }
  if (!doc_format_for_name(out, 1)) return fail(10, "Quill doesn't know which format %s is (give FORMAT)", out);
  return 0;
}
static int pdf_to(Rx *r, const char *path, long from, long to)
{
  struct Layout *L;
  PdfOpts o = pdf_options;
  u8 *data;
  size_t n;
  int ok;
  if (!r->h->layout || !(L = r->h->layout(r->h->u))) return nohost();
  lay_update(L);
  if (from > 0) o.first = (u32)from;
  if (to > 0) o.last = (u32)to;
  if (!(data = pdf_export_opts(L, &o, &n))) return fail(10, "out of memory", NULL);
  ok = file_write(fpath(r, path), data, n);
  free(data);
  return ok ? 0 : fail(10, "%s couldn't be written", path);
}
static int c_save(Rx *r)
{
  const char *p = r->h->path ? r->h->path(r->h->u) : "";
  if (!r->h->save) return nohost();
  if (!p || !*p) return fail(10, "the document has no file yet (SAVEAS)", NULL);
  return r->h->save(r->h->u, p, 1) ? 0 : fail(10, "%s couldn't be saved", p);
}
static int c_saveas(Rx *r)
{
  char path[600];
  int pdf, rc;
  if ((rc = with_format(r, rx_str(r->a, "FILE"), path, sizeof path, &pdf))) return rc;
  if (pdf) return pdf_to(r, path, 0, 0);
  if (!r->h->save) return nohost();
  return r->h->save(r->h->u, path, 1) ? 0 : fail(10, "%s couldn't be saved", path);
}
static int c_export(Rx *r)
{
  char path[600];
  int pdf, rc;
  if ((rc = with_format(r, rx_str(r->a, "FILE"), path, sizeof path, &pdf))) return rc;
  if (pdf) return pdf_to(r, path, rx_num(r->a, "FROM", 0), rx_num(r->a, "TO", 0));
  if (!r->h->save) return nohost();
  return r->h->save(r->h->u, path, 0) ? 0 : fail(10, "%s couldn't be written", path);
}
static int c_exportpdf(Rx *r) { return pdf_to(r, rx_str(r->a, "FILE"), rx_num(r->a, "FROM", 0), rx_num(r->a, "TO", 0)); }
static int c_close(Rx *r) { if (!r->h->close) return nohost(); return r->h->close(r->h->u, rx_has(r->a, "FORCE")) ? 0 : fail(5, "not closed", NULL); }
static int c_activate(Rx *r) { if (!r->h->activate) return nohost(); return r->h->activate(r->h->u) ? 0 : 10; }
static int c_print(Rx *r) { if (!r->h->print) return nohost(); return r->h->print(r->h->u) ? 0 : fail(10, "the printer couldn't be used", NULL); }
static int c_windows(Rx *r)
{
  List l;
  int i, n;
  if (!r->h->nwindows || !r->h->window_path) return nohost();
  n = r->h->nwindows(r->h->u);
  list_begin(&l, r);
  for (i = 1; i <= n; i++) { const char *p = r->h->window_path(r->h->u, i); list_add(&l, p && *p ? p : "(Untitled)"); }
  return list_end(&l);
}
static int c_window(Rx *r)
{
  long n = rx_num(r->a, "NUMBER", 0);
  if (!r->h->window || !r->h->nwindows) return nohost();
  if (n < 1 || n > r->h->nwindows(r->h->u)) return fail(10, "there is no such window", NULL);
  return r->h->window(r->h->u, (int)n) ? 0 : 10;
}
static int c_filename(Rx *r) { return give(r, r->h->path ? r->h->path(r->h->u) : ""); }
static long pages(Rx *r)
{
  struct Layout *L = r->h->layout ? r->h->layout(r->h->u) : NULL;
  if (!L) return 0;
  lay_update(L);
  return (long)L->npages;
}
static void counts(Doc *d, long *chars, long *nospace, long *paras)
{
  u32 i, o;
  *chars = *nospace = *paras = 0;
  for (i = 0; i < d->np; i++) {
    const Para *p = d->p[i];
    if (p->len) (*paras)++;
    for (o = 0; o < p->len; o = (u32)utf8_next(p->t, p->len, o)) {
      u8 c = (u8)p->t[o];
      if (c == 0xF3 || c == 0xF4) continue;
      (*chars)++;
      if (c != ' ' && c != '\t' && c != '\v') (*nospace)++;
    }
  }
}
static int c_docinfo(Rx *r)
{
  Rec c;
  long ch, ns, pa;
  counts(r->d, &ch, &ns, &pa);
  rec_begin(&c, r);
  rec_add(&c, "FILENAME", r->h->path ? r->h->path(r->h->u) : "");
  rec_add(&c, "TITLE", r->d->title);
  rec_add(&c, "AUTHOR", r->d->author);
  rec_add(&c, "SUBJECT", info_str(r->d, IP_SUBJECT));
  rec_add(&c, "KEYWORDS", info_str(r->d, IP_KEYWORDS));
  rec_add(&c, "COMMENTS", info_str(r->d, IP_DESCRIPTION));
  rec_add(&c, "CATEGORY", info_str(r->d, IP_CATEGORY));
  rec_add(&c, "COMPANY", info_str(r->d, IP_COMPANY));
  rec_add(&c, "MANAGER", info_str(r->d, IP_MANAGER));
  rec_addl(&c, "PARAGRAPHS", (long)r->d->np);
  rec_addl(&c, "WORDS", (long)doc_count_words(r->d));
  rec_addl(&c, "CHARACTERS", ch);
  rec_addl(&c, "PAGES", pages(r));
  rec_addl(&c, "STYLES", (long)r->d->nstyles);
  rec_addl(&c, "TABLES", (long)r->d->ntables);
  rec_addl(&c, "COMMENTCOUNT", (long)r->d->ncomments);
  rec_addl(&c, "MODIFIED", r->h->modified ? (long)r->h->modified(r->h->u) : (long)r->d->dirty);
  rec_addl(&c, "TRACKING", r->h->tracking ? (long)r->h->tracking(r->h->u) : 0L);
  return rec_end(&c);
}
static int c_setproperty(Rx *r)
{
  static const struct { const char *k; int ip; } t[] = {
    { "SUBJECT", IP_SUBJECT }, { "KEYWORDS", IP_KEYWORDS }, { "COMMENTS", IP_DESCRIPTION }, { "CATEGORY", IP_CATEGORY },
    { "COMPANY", IP_COMPANY }, { "MANAGER", IP_MANAGER }, { "STATUS", IP_STATUS } };
  const char *s;
  size_t i;
  int any = 0;
  if ((s = rx_str(r->a, "TITLE"))) { snprintf(r->d->title, sizeof r->d->title, "%s", s); any = 1; }
  if ((s = rx_str(r->a, "AUTHOR"))) { snprintf(r->d->author, sizeof r->d->author, "%s", s); any = 1; }
  for (i = 0; i < sizeof t / sizeof t[0]; i++)
    if ((s = rx_str(r->a, t[i].k))) { if (!info_set(r->d, t[i].ip, s)) return fail(10, "out of memory", NULL); any = 1; }
  if (!any) return fail(10, "give TITLE, AUTHOR, SUBJECT, KEYWORDS, COMMENTS, CATEGORY, COMPANY, MANAGER or STATUS", NULL);
  r->d->dirty = 1; r->d->ver++;
  changed(r);
  return 0;
}
static int c_modified(Rx *r) { return givel(r, r->h->modified ? (long)r->h->modified(r->h->u) : (long)r->d->dirty); }

/* ---- text and the selection */
static int c_text(Rx *r)
{
  const char *t = rx_str(r->a, "TEXT");
  return edit(r, CMD_TEXT, (long)t);
}
static int c_newpara(Rx *r) { return edit(r, CMD_TEXT, (long)"\n"); }
static int c_tab(Rx *r) { return edit(r, CMD_TEXT, (long)"\t"); }
static int c_linebreak(Rx *r) { return edit(r, CMD_LINEBREAK, 0); }
static int c_pagebreak(Rx *r) { return edit(r, CMD_PAGEBREAK, 0); }
static int c_delete(Rx *r)
{
  Pos lo, hi;
  long n = rx_num(r->a, "COUNT", 1);
  lohi(r, &lo, &hi);
  if (!pos_cmp(lo, hi)) {
    /* the characters after the caret */
    while (n-- > 0) { Pos nx = pos_right(r->d, hi); if (!pos_cmp(nx, hi)) break; hi = nx; }
    if (!pos_cmp(lo, hi)) return fail(5, "nothing to delete", NULL);
    select(r, lo, hi);
  }
  return edit(r, CMD_DELETE, 0);
}
static int c_backspace(Rx *r)
{
  Pos lo, hi;
  long n = rx_num(r->a, "COUNT", 1);
  lohi(r, &lo, &hi);
  if (!pos_cmp(lo, hi)) {
    while (n-- > 0) { Pos pv = pos_left(r->d, lo); if (!pos_cmp(pv, lo)) break; lo = pv; }
    if (!pos_cmp(lo, hi)) return fail(5, "nothing to delete", NULL);
    select(r, lo, hi);
  }
  return edit(r, CMD_DELETE, 0);
}
static int c_gettext(Rx *r)
{
  Buf b;
  Pos lo, hi;
  const char *stem = rx_str(r->a, "STEM");
  long pn = rx_num(r->a, "PARAGRAPH", 0);
  int rc;
  buf_init(&b);
  if (pn) {
    if (pn < 1 || (u32)pn > r->d->np) return fail(10, "there is no such paragraph", NULL);
    lo.para = hi.para = (u32)pn - 1; lo.off = 0; hi.off = r->d->p[hi.para]->len;
  } else if (rx_has(r->a, "ALL")) { lo = doc_start(r->d); hi = doc_end_pos(r->d); }
  else {
    lohi(r, &lo, &hi);
    if (!pos_cmp(lo, hi)) { lo.off = 0; hi.off = r->d->p[hi.para]->len; }
  }
  if (stem) {
    /* a paragraph an entry */
    List l;
    u32 i;
    list_begin(&l, r);
    for (i = lo.para; i <= hi.para && i < r->d->np; i++) {
      const Para *p = r->d->p[i];
      u32 a = i == lo.para ? lo.off : 0, e = i == hi.para ? hi.off : p->len;
      b.len = 0; add_plain(&b, p->t + a, e - a); buf_addc(&b, 0);
      list_add(&l, b.data);
    }
    buf_free(&b);
    return list_end(&l);
  }
  {
    u32 i;
    for (i = lo.para; i <= hi.para && i < r->d->np; i++) {
      const Para *p = r->d->p[i];
      u32 a = i == lo.para ? lo.off : 0, e = i == hi.para ? hi.off : p->len;
      if (i > lo.para) buf_addc(&b, '\n');
      add_plain(&b, p->t + a, e - a);
    }
  }
  buf_addc(&b, 0);
  rc = b.oom ? fail(10, "out of memory", NULL) : give(r, b.data);
  buf_free(&b);
  return rc;
}
static Pos at_para_char(Rx *r, long pn, long ch)
{
  Pos p;
  if (pn < 1) pn = 1;
  if ((u32)pn > r->d->np) pn = (long)r->d->np;
  p.para = (u32)pn - 1;
  p.off = ch < 0 ? r->d->p[p.para]->len : rx_off_of(r->d->p[p.para], ch);
  return p;
}
static int c_select(Rx *r)
{
  Pos c, a;
  sel(r, &c, &a);
  if (rx_has(r->a, "ALL")) { select(r, doc_start(r->d), doc_end_pos(r->d)); return 0; }
  if (rx_has(r->a, "NONE")) { select(r, c, c); return 0; }
  if (rx_has(r->a, "WORD")) {
    /* the caret's word: letters, digits and apostrophes (anything beyond ASCII counts as a letter) */
    const Para *p = r->d->p[c.para];
    Pos x = c, y = c;
#define WORDCH(ch) (((ch) >= 'a' && (ch) <= 'z') || ((ch) >= 'A' && (ch) <= 'Z') || ((ch) >= '0' && (ch) <= '9') || (ch) == '\'' || ((ch) >= 0x80 && (ch) < 0xF3))
    while (x.off > 0) { u32 pv = (u32)utf8_prev(p->t, x.off); if (!WORDCH((u8)p->t[pv])) break; x.off = pv; }
    while (y.off < p->len && WORDCH((u8)p->t[y.off])) y.off = (u32)utf8_next(p->t, p->len, y.off);
#undef WORDCH
    select(r, x, y);
    return pos_cmp(x, y) ? 0 : fail(5, "no word at the caret", NULL);
  }
  if (rx_has(r->a, "SENTENCE")) { select(r, c, c); return edit(r, CMD_SELUNIT, 0); }
  if (rx_has(r->a, "WHOLEPARAGRAPH")) { Pos x = c, y = c; x.off = 0; y.off = r->d->p[c.para]->len; select(r, x, y); return 0; }
  if (rx_has(r->a, "PARAGRAPH") || rx_has(r->a, "CHAR")) {
    long pn = rx_num(r->a, "PARAGRAPH", (long)c.para + 1);
    Pos x, y;
    if (pn < 1 || (u32)pn > r->d->np) return fail(10, "there is no such paragraph", NULL);
    x = at_para_char(r, pn, rx_num(r->a, "CHAR", 0));
    if (rx_has(r->a, "COUNT")) {
      long k = rx_num(r->a, "COUNT", 0);
      y = x;
      while (k-- > 0) { Pos nx = pos_right(r->d, y); if (!pos_cmp(nx, y)) break; y = nx; }
    } else if (rx_has(r->a, "TOPARAGRAPH") || rx_has(r->a, "TOCHAR")) {
      long tp = rx_num(r->a, "TOPARAGRAPH", pn);
      if (tp < 1 || (u32)tp > r->d->np) return fail(10, "there is no such paragraph", NULL);
      y = at_para_char(r, tp, rx_has(r->a, "TOCHAR") ? rx_num(r->a, "TOCHAR", 0) : -1);
    } else y = x;
    select(r, x, y);
    return 0;
  }
  return fail(10, "give ALL, NONE, WORD, SENTENCE, WHOLEPARAGRAPH or PARAGRAPH/CHAR", NULL);
}
static int c_getselection(Rx *r)
{
  Rec c;
  Pos cp, an;
  sel(r, &cp, &an);
  rec_begin(&c, r);
  rec_addl(&c, "PARAGRAPH", (long)cp.para + 1);
  rec_addl(&c, "CHAR", rx_char_of(r->d->p[cp.para], cp.off));
  rec_addl(&c, "ANCHORPARAGRAPH", (long)an.para + 1);
  rec_addl(&c, "ANCHORCHAR", rx_char_of(r->d->p[an.para], an.off));
  rec_addl(&c, "SELECTED", pos_cmp(cp, an) != 0);
  rec_addl(&c, "PARAGRAPHS", (long)r->d->np);
  rec_addl(&c, "INTABLE", in_table(&r->d->p[cp.para]->pf));
  return rec_end(&c);
}
static int c_goto(Rx *r)
{
  Pos p, b;
  const char *bm = rx_str(r->a, "BOOKMARK");
  if (rx_has(r->a, "TOP")) { p = doc_start(r->d); select(r, p, p); return 0; }
  if (rx_has(r->a, "END")) { p = doc_end_pos(r->d); select(r, p, p); return 0; }
  if (bm) {
    if (!doc_bmark_find(r->d, bm, &p, &b)) return fail(5, "there is no bookmark %s", bm);
    select(r, p, b);
    return 0;
  }
  if (rx_has(r->a, "PARAGRAPH")) {
    long pn = rx_num(r->a, "PARAGRAPH", 1);
    if (pn < 1 || (u32)pn > r->d->np) return fail(5, "there is no such paragraph", NULL);
    p = at_para_char(r, pn, rx_num(r->a, "CHAR", 0));
    select(r, p, p);
    return 0;
  }
  return fail(10, "give PARAGRAPH, TOP, END or BOOKMARK", NULL);
}
static int c_gototop(Rx *r) { Pos p = doc_start(r->d); select(r, p, p); return 0; }
static int c_gotoend(Rx *r) { Pos p = doc_end_pos(r->d); select(r, p, p); return 0; }
static int c_move(Rx *r)
{
  Pos c, a;
  long n = rx_num(r->a, "BY", 1);
  int words = rx_has(r->a, "WORDS"), paras = rx_has(r->a, "PARAGRAPHS");
  sel(r, &c, &a);
  if (paras) {
    long pn = (long)c.para + n;
    if (pn < 0) pn = 0;
    if ((u32)pn >= r->d->np) pn = (long)r->d->np - 1;
    c.para = (u32)pn; c.off = 0;
  } else
    while (n) {
      Pos x = n > 0 ? (words ? pos_word_right(r->d, c) : pos_right(r->d, c)) : (words ? pos_word_left(r->d, c) : pos_left(r->d, c));
      if (!pos_cmp(x, c)) break;
      c = x; n += n > 0 ? -1 : 1;
    }
  select(r, rx_has(r->a, "EXTEND") ? a : c, c);
  return 0;
}
static int find_opts(Rx *r)
{
  return (rx_has(r->a, "CASE") ? FIND_CASE : 0) | (rx_has(r->a, "WORDS") ? FIND_WORD : 0) | (rx_has(r->a, "BACKWARDS") ? FIND_BACK : 0);
}
static int c_find(Rx *r)
{
  Pos lo, hi, a, b;
  const char *what = rx_str(r->a, "TEXT");
  unsigned fl = (unsigned)find_opts(r);
  lohi(r, &lo, &hi);
  if (!*what) return fail(10, "nothing to find", NULL);
  if (!doc_find(r->d, fl & FIND_BACK ? lo : hi, what, fl, &a, &b)) return fail(5, "not found", NULL);
  select(r, a, b);
  return give(r, "1");
}
static int c_replace(Rx *r)
{
  const char *what = rx_str(r->a, "FIND"), *with = rx_str(r->a, "WITH");
  unsigned fl = (unsigned)find_opts(r) & ~FIND_BACK;
  Pos lo, hi, a, b;
  if (!*what) return fail(10, "nothing to find", NULL);
  if (rx_has(r->a, "ALL")) {
    struct QFind q;
    int rc;
    memset(&q, 0, sizeof q);
    q.what = what; q.with = with; q.flags = fl;
    rc = edit(r, CMD_REPLACEALL, (long)&q);
    if (rc == 10) return rc;
    if (!q.count) return fail(5, "not found", NULL);
    return givel(r, (long)q.count);
  }
  /* the selection if it is a match, else the next one */
  lohi(r, &lo, &hi);
  if (!pos_cmp(lo, hi) || !doc_find(r->d, lo, what, fl, &a, &b) || pos_cmp(a, lo) || pos_cmp(b, hi)) {
    if (!doc_find(r->d, lo, what, fl, &a, &b)) return fail(5, "not found", NULL);
    select(r, a, b);
  }
  if (edit(r, CMD_REPLACE, (long)with) == 10) return 10;
  return givel(r, 1);
}
static int c_editcmd(Rx *r, unsigned cmd) { return edit(r, cmd, 0); }
static int c_undo(Rx *r) { return c_editcmd(r, CMD_UNDO); }
static int c_redo(Rx *r) { return c_editcmd(r, CMD_REDO); }
static int c_selectall(Rx *r) { select(r, doc_start(r->d), doc_end_pos(r->d)); return 0; }
static int ui_id(Rx *r, const char *name, unsigned long *id);
static int c_clip(Rx *r, const char *name, unsigned cmd)
{
  unsigned long id;
  if (r->h->command && ui_id(r, name, &id)) return r->h->command(r->h->u, id, 0, 0);
  return edit(r, cmd, 0);
}
static int c_cut(Rx *r) { return c_clip(r, "CUT", CMD_CUT); }
static int c_copy(Rx *r) { return c_clip(r, "COPY", CMD_COPY); }
static int c_paste(Rx *r) { return c_clip(r, "PASTE", CMD_PASTE); }

/* ---- formatting */
static const CharFmt *fmt_here(Rx *r, Pos *lo)
{
  Pos hi;
  lohi(r, lo, &hi);
  return pos_cmp(*lo, hi) ? para_fmt_at(r->d->p[lo->para], lo->off) : para_fmt_before(r->d->p[lo->para], lo->off);
}
/* a toggle: ON, OFF or (neither) turned over */
static int toggle(Rx *r, unsigned cmd, unsigned flag, unsigned mask)
{
  struct QCharFmt q;
  Pos lo;
  int on = rx_has(r->a, "ON"), off = rx_has(r->a, "OFF");
  if (!on && !off) return edit(r, cmd, 0);
  memset(&q, 0, sizeof q);
  q.cf = *fmt_here(r, &lo);
  q.mask = mask;
  if (on) q.cf.flags |= (u8)flag; else q.cf.flags &= (u8)~flag;
  if (on && flag == CF_SUPER) q.cf.flags &= (u8)~CF_SUB;
  if (on && flag == CF_SUB) q.cf.flags &= (u8)~CF_SUPER;
  return edit(r, CMD_CHARFMT, (long)&q);
}
static int c_bold(Rx *r) { return toggle(r, CMD_BOLD, CF_BOLD, CM_BOLD); }
static int c_italic(Rx *r) { return toggle(r, CMD_ITALIC, CF_ITALIC, CM_ITALIC); }
static int c_underline(Rx *r) { return toggle(r, CMD_UNDERLINE, CF_UNDERLINE, CM_UNDERLINE); }
static int c_strike(Rx *r) { return toggle(r, CMD_STRIKE, CF_STRIKE, CM_STRIKE); }
static int c_super(Rx *r) { return toggle(r, CMD_SUPER, CF_SUPER, CM_SUPER | CM_SUB); }
static int c_sub(Rx *r) { return toggle(r, CMD_SUB, CF_SUB, CM_SUB | CM_SUPER); }
static int c_caps(Rx *r) { return toggle(r, CMD_CAPS, CF_CAPS, CM_CAPS); }
static int c_font(Rx *r) { return edit(r, CMD_FONT, (long)rx_str(r->a, "NAME")); }
static int c_size(Rx *r)
{
  i32 tw;
  const char *s = rx_str(r->a, "POINTS");
  if (!rx_length(s, &tw) || tw < 20 || tw > 32000) return fail(10, "%s isn't a size from 1 to 1600 points", s);
  return edit(r, CMD_SIZE, (long)((tw + 5) / 10));
}
static int color_of(const char *m, u32 *v)
{
  u32 x = 0;
  int n = 0;
  if (str_ieq(m, "AUTO") || str_ieq(m, "NONE")) { *v = COLOR_AUTO; return 1; }
  if (*m == '#') m++;
  else if (m[0] == '$') m++;
  for (; *m; m++, n++) {
    int c = *m >= 'a' && *m <= 'f' ? *m - 'a' + 10 : *m >= 'A' && *m <= 'F' ? *m - 'A' + 10 : *m >= '0' && *m <= '9' ? *m - '0' : -1;
    if (c < 0) return 0;
    x = (x << 4) | (u32)c;
  }
  if (n != 6) return 0;
  *v = x;
  return 1;
}
static int c_color(Rx *r)
{
  u32 v;
  if (!color_of(rx_str(r->a, "RGB"), &v)) return fail(10, "%s isn't a colour (RRGGBB or AUTO)", rx_str(r->a, "RGB"));
  return edit(r, CMD_COLOR, (long)v);
}
static int c_highlight(Rx *r)
{
  u32 v;
  if (!color_of(rx_str(r->a, "RGB"), &v)) return fail(10, "%s isn't a colour (RRGGBB or NONE)", rx_str(r->a, "RGB"));
  return edit(r, CMD_HIGHLIGHT, (long)v);
}
static void hex(char *t, u32 c) { if (c == COLOR_AUTO) strcpy(t, "AUTO"); else sprintf(t, "%06lX", (unsigned long)(c & 0xFFFFFF)); }
static const char *align_name(int al) { return al == AL_CENTER ? "CENTER" : al == AL_RIGHT ? "RIGHT" : al == AL_JUSTIFY ? "JUSTIFY" : al == AL_DISTRIBUTE ? "DISTRIBUTE" : "LEFT"; }
static void pt_text(char *t, i32 tw) { sprintf(t, "%ld.%02ld", (long)(tw / 20), (long)((tw < 0 ? -tw : tw) % 20 * 5)); }
static int c_getformat(Rx *r)
{
  Rec c;
  Pos lo;
  const CharFmt *f = fmt_here(r, &lo);
  const ParaFmt *pf = &r->d->p[lo.para]->pf;
  char t[64];
  rec_begin(&c, r);
  rec_add(&c, "FONT", f->font < r->d->nfonts ? r->d->fonts[f->font] : "");
  sprintf(t, "%u%s", (unsigned)(f->size / 2), f->size & 1 ? ".5" : ""); rec_add(&c, "SIZE", t);
  rec_addl(&c, "BOLD", (f->flags & CF_BOLD) != 0);
  rec_addl(&c, "ITALIC", (f->flags & CF_ITALIC) != 0);
  rec_addl(&c, "UNDERLINE", (f->flags & CF_UNDERLINE) != 0);
  rec_addl(&c, "STRIKE", (f->flags & CF_STRIKE) != 0);
  rec_addl(&c, "SUPERSCRIPT", (f->flags & CF_SUPER) != 0);
  rec_addl(&c, "SUBSCRIPT", (f->flags & CF_SUB) != 0);
  rec_addl(&c, "CAPS", (f->flags & CF_CAPS) != 0);
  rec_addl(&c, "SMALLCAPS", (f->fx & FX_SMALLCAPS) != 0);
  rec_addl(&c, "HIDDEN", (f->fx2 & FX2_HIDDEN) != 0);
  hex(t, f->color); rec_add(&c, "COLOR", t);
  hex(t, f->hl ? f->hl & 0xFFFFFF : COLOR_AUTO); rec_add(&c, "HIGHLIGHT", f->hl ? t : "NONE");
  rec_add(&c, "CHARSTYLE", f->cstyle ? shown(r->d, f->cstyle) : "");
  rec_add(&c, "STYLE", shown(r->d, pf->style));
  rec_add(&c, "ALIGN", align_name(pf->align));
  pt_text(t, pf->left); rec_add(&c, "LEFT", t);
  pt_text(t, pf->right); rec_add(&c, "RIGHT", t);
  pt_text(t, pf->first); rec_add(&c, "FIRST", t);
  pt_text(t, pf->before); rec_add(&c, "BEFORE", t);
  pt_text(t, pf->after); rec_add(&c, "AFTER", t);
  if (pf->linerule == LS_AUTO) sprintf(t, "%ld.%02ld", (long)(pf->line / 240), (long)(pf->line % 240 * 100 / 240)); else pt_text(t, pf->line);
  rec_add(&c, "LINESPACING", t);
  rec_add(&c, "LINERULE", pf->linerule == LS_EXACT ? "EXACT" : pf->linerule == LS_ATLEAST ? "ATLEAST" : "LINES");
  rec_addl(&c, "LIST", (long)pf->list);
  rec_addl(&c, "LEVEL", (long)pf->level + 1);
  rec_addl(&c, "KEEPNEXT", pf->keepnext != 0);
  rec_addl(&c, "KEEPLINES", pf->keeplines != 0);
  rec_addl(&c, "PAGEBREAK", pf->pagebreak != 0);
  rec_addl(&c, "OUTLINELEVEL", (long)pf->outlvl);
  {
    /* (issue 13) its tab stops as SETPARAGRAPH TABS= takes them: R9026,C4513/DOT ("" none) */
    char tb[16 * 16];
    size_t o = 0;
    int k;
    static const char kinds[] = "LCRD", *const leads[] = { "", "/DOT", "/HYPHEN", "/LINE" };
    tb[0] = 0;
    for (k = 0; k < MAX_TABS && pf->tabs[k] > 0 && o + 16 < sizeof tb; k++)
      o += (size_t)sprintf(tb + o, "%s%c%d%s", k ? "," : "", kinds[pf->tabkind[k] & 3], (int)pf->tabs[k], leads[pf->tablead[k] & 3]);
    rec_add(&c, "TABS", tb);
  }
  return rec_end(&c);
}
/* a switch given as 0 or 1 (or ON/OFF, YES/NO) */
static int onoff(Rx *r, const char *key, int *v)
{
  const char *s = rx_str(r->a, key);
  if (!s) return 0;
  *v = str_ieq(s, "ON") || str_ieq(s, "YES") || str_ieq(s, "TRUE") || (s[0] >= '1' && s[0] <= '9');
  return 1;
}
static int c_setformat(Rx *r)
{
  struct QCharFmt q;
  const char *s;
  Pos lo;
  int v, i;
  static const struct { const char *k; unsigned cm; u8 flag; } fl[] = {
    { "BOLD", CM_BOLD, CF_BOLD }, { "ITALIC", CM_ITALIC, CF_ITALIC }, { "UNDERLINE", CM_UNDERLINE, CF_UNDERLINE },
    { "STRIKE", CM_STRIKE, CF_STRIKE }, { "SUPERSCRIPT", CM_SUPER, CF_SUPER }, { "SUBSCRIPT", CM_SUB, CF_SUB }, { "CAPS", CM_CAPS, CF_CAPS } };
  memset(&q, 0, sizeof q);
  q.cf = *fmt_here(r, &lo);
  if ((s = rx_str(r->a, "FONT"))) { int k = doc_font(r->d, s); if (k < 0) return fail(10, "too many fonts", NULL); q.cf.font = (u8)k; q.mask |= CM_FONT; }
  if ((s = rx_str(r->a, "SIZE"))) {
    i32 tw;
    if (!rx_length(s, &tw) || tw < 20 || tw > 32000) return fail(10, "%s isn't a size from 1 to 1600 points", s);
    q.cf.size = (u16)((tw + 5) / 10); q.mask |= CM_SIZE;
  }
  for (i = 0; i < (int)(sizeof fl / sizeof fl[0]); i++)
    if (onoff(r, fl[i].k, &v)) {
      if (v) q.cf.flags |= fl[i].flag; else q.cf.flags &= (u8)~fl[i].flag;
      if (v && fl[i].flag == CF_SUPER) q.cf.flags &= (u8)~CF_SUB;
      if (v && fl[i].flag == CF_SUB) q.cf.flags &= (u8)~CF_SUPER;
      q.mask |= fl[i].cm | (fl[i].flag == CF_SUPER || fl[i].flag == CF_SUB ? CM_SUPER | CM_SUB : 0);
    }
  if (onoff(r, "SMALLCAPS", &v)) { if (v) q.cf.fx |= FX_SMALLCAPS; else q.cf.fx &= (u8)~FX_SMALLCAPS; q.mask |= CM_SMALLCAPS; }
  if (onoff(r, "HIDDEN", &v)) { q.cf.fx2 = (u16)(v ? q.cf.fx2 | FX2_HIDDEN : q.cf.fx2 & ~FX2_HIDDEN); q.cf.fx2mask = FX2_HIDDEN; q.mask |= CM_FX2; }
  if ((s = rx_str(r->a, "COLOR"))) { u32 c; if (!color_of(s, &c)) return fail(10, "%s isn't a colour", s); q.cf.color = c; q.mask |= CM_COLOR; }
  if ((s = rx_str(r->a, "HIGHLIGHT"))) { u32 c; if (!color_of(s, &c)) return fail(10, "%s isn't a colour", s); q.cf.hl = c == COLOR_AUTO ? 0 : HL_ON | c; q.mask |= CM_HL; }
  if (!q.mask) return fail(10, "nothing to set", NULL);
  return edit(r, CMD_CHARFMT, (long)&q);
}
/* (issue 13) tab stops from TABS=: stops separated by commas or spaces, each a kind (L left, C centre, R right,
   D decimal; L if left out), a position (whole twips, or a length with its unit: 16cm, 2in, 450pt) and a
   leader after a slash (/DOT, /HYPHEN, /LINE, /NONE). "" or NONE clears them. NULL if it went, else what's wrong */
static const char *parse_tabs(const char *v, ParaFmt *pf, char *bad, size_t cap)
{
  ParaFmt t = *pf;
  int n = 0, k;
  const char *s = v;
  memset(t.tabs, 0, sizeof t.tabs); memset(t.tabkind, 0, sizeof t.tabkind); memset(t.tablead, 0, sizeof t.tablead);
  if (str_ieq(v, "NONE")) s = "";
  while (*s) {
    char item[40], pos[40], *sl;
    size_t m = 0;
    int kind = TAB_LEFT, lead = LEAD_NONE;
    i32 tw;
    const char *q;
    while (*s == ',' || *s == ' ' || *s == ';') s++;
    if (!*s) break;
    while (*s && *s != ',' && *s != ' ' && *s != ';' && m + 1 < sizeof item) item[m++] = *s++;
    item[m] = 0;
    snprintf(bad, cap, "%s", item);
    q = item;
    switch (*q) {
    case 'L': case 'l': kind = TAB_LEFT; q++; break;
    case 'C': case 'c': kind = TAB_CENTER; q++; break;
    case 'R': case 'r': kind = TAB_RIGHT; q++; break;
    case 'D': case 'd': kind = TAB_DECIMAL; q++; break;
    case 'B': case 'b': return "%s: bar tabs aren't kept by Quill";
    }
    snprintf(pos, sizeof pos, "%s", q);
    if ((sl = strchr(pos, '/'))) {
      *sl++ = 0;
      if (str_ieq(sl, "DOT") || str_ieq(sl, "DOTS") || !strcmp(sl, ".")) lead = LEAD_DOT;
      else if (str_ieq(sl, "HYPHEN") || !strcmp(sl, "-")) lead = LEAD_HYPHEN;
      else if (str_ieq(sl, "LINE") || str_ieq(sl, "UNDERSCORE") || !strcmp(sl, "_")) lead = LEAD_LINE;
      else if (!str_ieq(sl, "NONE")) return "%s: the leader isn't DOT, HYPHEN, LINE or NONE";
    }
    for (k = 0; pos[k] >= '0' && pos[k] <= '9'; k++) {}
    if (k && !pos[k]) tw = (i32)atol(pos);                    /* whole twips */
    else if (!rx_length(pos, &tw)) return "%s isn't a tab stop (like R9026, C8cm or L2in/DOT)";
    if (tw <= 0 || tw > 31680) return "%s: a tab stop goes from 1 to 31680 twips (22 inches)";
    if (n >= MAX_TABS) return "%s: a paragraph has at most 16 tab stops";
    /* in order */
    for (k = n; k > 0 && t.tabs[k - 1] > tw; k--) { t.tabs[k] = t.tabs[k - 1]; t.tabkind[k] = t.tabkind[k - 1]; t.tablead[k] = t.tablead[k - 1]; }
    if (k > 0 && t.tabs[k - 1] == tw) return "%s: two tab stops at one place";
    t.tabs[k] = (i16)tw; t.tabkind[k] = (u8)kind; t.tablead[k] = (u8)lead;
    n++;
  }
  memcpy(pf->tabs, t.tabs, sizeof t.tabs); memcpy(pf->tabkind, t.tabkind, sizeof t.tabkind); memcpy(pf->tablead, t.tablead, sizeof t.tablead);
  return NULL;
}
static int c_setparagraph(Rx *r)
{
  struct QParaFmt q;
  const char *s;
  Pos lo, hi;
  int v;
  i32 tw;
  memset(&q, 0, sizeof q);
  lohi(r, &lo, &hi);
  q.pf = r->d->p[lo.para]->pf;
  if ((s = rx_str(r->a, "ALIGN"))) {
    int al = str_ieq(s, "LEFT") ? AL_LEFT : (str_ieq(s, "CENTER") || str_ieq(s, "CENTRE")) ? AL_CENTER : str_ieq(s, "RIGHT") ? AL_RIGHT :
             str_ieq(s, "JUSTIFY") ? AL_JUSTIFY : str_ieq(s, "DISTRIBUTE") ? AL_DISTRIBUTE : -1;
    if (al < 0) return fail(10, "%s isn't LEFT, CENTER, RIGHT, JUSTIFY or DISTRIBUTE", s);
    q.pf.align = (u8)al; q.mask |= PM_ALIGN;
  }
#define LEN(key, field, msk) if ((s = rx_str(r->a, key))) { if (!rx_length(s, &tw)) return fail(10, "%s isn't a length", s); q.pf.field = tw; q.mask |= msk; }
  LEN("LEFT", left, PM_INDENT)
  LEN("RIGHT", right, PM_INDENT)
  LEN("FIRST", first, PM_INDENT)
  LEN("BEFORE", before, PM_SPACING)
  LEN("AFTER", after, PM_SPACING)
#undef LEN
  if ((s = rx_str(r->a, "LINESPACING"))) {
    /* "1", "1.5", "2" lines, or a length ("14pt": at least; "=14pt": exactly) */
    const char *u = s;
    int exact = *u == '=';
    if (exact) u++;
    if (strpbrk(u, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")) {
      if (!rx_length(u, &tw)) return fail(10, "%s isn't a line spacing", s);
      q.pf.linerule = (u8)(exact ? LS_EXACT : LS_ATLEAST); q.pf.line = tw;
    } else {
      i32 lines;
      if (!rx_length(u, &lines) || lines <= 0) return fail(10, "%s isn't a line spacing", s);
      /* rx_length took it as points: lines * 20 twips; a line is 240 */
      q.pf.linerule = LS_AUTO; q.pf.line = lines * 12;
    }
    q.mask |= PM_LINE;
  }
  if (onoff(r, "KEEPNEXT", &v)) { q.pf.keepnext = (u8)v; q.mask |= PM_KEEP; }
  if (onoff(r, "KEEPLINES", &v)) { q.pf.keeplines = (u8)v; q.mask |= PM_PAGINATION; }
  if (onoff(r, "PAGEBREAK", &v)) { q.pf.pagebreak = (u8)v; q.mask |= PM_BREAK; }
  if ((s = rx_str(r->a, "OUTLINELEVEL"))) { long n = atol(s); if (n < 0 || n > 9) return fail(10, "%s isn't an outline level 0-9", s); q.pf.outlvl = (u8)n; q.mask |= PM_OUTLINE; }
  if ((s = rx_str(r->a, "TABS"))) {
    char bad[40];
    const char *e = parse_tabs(s, &q.pf, bad, sizeof bad);
    if (e) return fail(10, e, bad);
    q.mask |= PM_TABS;
  }
  if (!q.mask) return fail(10, "nothing to set", NULL);
  return edit(r, CMD_PARAFMT, (long)&q);
}
static int c_align(Rx *r)
{
  const char *m = rx_str(r->a, "MODE");
  int al = str_ieq(m, "LEFT") ? AL_LEFT : (str_ieq(m, "CENTER") || str_ieq(m, "CENTRE")) ? AL_CENTER : str_ieq(m, "RIGHT") ? AL_RIGHT :
           str_ieq(m, "JUSTIFY") ? AL_JUSTIFY : str_ieq(m, "DISTRIBUTE") ? AL_DISTRIBUTE : -1;
  if (al < 0) return fail(10, "%s isn't LEFT, CENTER, RIGHT, JUSTIFY or DISTRIBUTE", m);
  return edit(r, CMD_ALIGN, al);
}
static int c_bullets(Rx *r) { return edit(r, CMD_BULLETS, 0); }
static int c_numbering(Rx *r) { return edit(r, CMD_NUMBERS, 0); }
static int c_indent(Rx *r) { return edit(r, CMD_INDENT, 0); }
static int c_outdent(Rx *r) { return edit(r, CMD_OUTDENT, 0); }
static int c_clearformat(Rx *r) { return edit(r, CMD_CLEARFMT, 0); }

/* ---- styles */
/* a style's name as Quill shows it: Word's built-in lower-case names ("heading 1") with a capital */
static const char *shown(const Doc *d, int k)
{
  static char t[2][48];
  static int w;
  char *o = t[w ^= 1];
  if (k < 0 || k >= d->nstyles) return "";
  snprintf(o, 48, "%s", d->styles[k].name);
  if (o[0] >= 'a' && o[0] <= 'z') o[0] = (char)(o[0] - 32);
  return o;
}
static int style_of(Rx *r, const char *name)
{
  int k = doc_style_by_name(r->d, name);
  if (k < 0) k = doc_style(r->d, name);
  if (k >= 0 && r->d->styles[k].type == ST_GONE) k = -1;
  return k;
}
static int c_style(Rx *r)
{
  const char *n = rx_str(r->a, "NAME");
  int k = style_of(r, n);
  if (k < 0) return fail(10, "there is no style %s", n);
  if (r->d->styles[k].type == ST_CHAR) {
    Pos lo, hi;
    lohi(r, &lo, &hi);
    if (!pos_cmp(lo, hi)) return edit(r, CMD_STYLE, k);
    return edit(r, CMD_CHARSTYLE, k);
  }
  return edit(r, CMD_STYLE, k);
}
static int c_getstyle(Rx *r)
{
  Pos lo, hi;
  int k;
  lohi(r, &lo, &hi);
  k = r->d->p[lo.para]->pf.style;
  return give(r, shown(r->d, k));
}
static int c_styles(Rx *r)
{
  List l;
  int i, para = rx_has(r->a, "PARAGRAPH"), chr = rx_has(r->a, "CHARACTER");
  list_begin(&l, r);
  for (i = 0; i < r->d->nstyles; i++) {
    const Style *s = &r->d->styles[i];
    if (s->type == ST_GONE || (para && s->type != ST_PARA) || (chr && s->type != ST_CHAR)) continue;
    list_add(&l, shown(r->d, i));
  }
  return list_end(&l);
}
static int c_newstyle(Rx *r)
{
  struct QStyle q;
  const char *n = rx_str(r->a, "NAME"), *b = rx_str(r->a, "BASEDON");
  int base = 0;
  Pos lo, hi;
  size_t i, k;
  if (style_of(r, n) >= 0) return fail(10, "there is a style %s already", n);
  if (b && (base = style_of(r, b)) < 0) return fail(10, "there is no style %s", b);
  lohi(r, &lo, &hi);
  memset(&q, 0, sizeof q);
  q.k = -1;
  doc_style_from(r->d, lo, b ? base : r->d->p[lo.para]->pf.style, &q.s);
  if (rx_has(r->a, "CHARACTER")) { q.s.type = ST_CHAR; q.s.based = b && r->d->styles[base].type == ST_CHAR ? (u8)base : NO_STYLE; q.s.pmask = 0; }
  else if (b) q.s.based = (u8)base;
  snprintf(q.s.name, sizeof q.s.name, "%s", n);
  for (i = k = 0; n[i] && k < sizeof q.s.id - 1; i++) if ((n[i] >= 'A' && n[i] <= 'Z') || (n[i] >= 'a' && n[i] <= 'z') || (n[i] >= '0' && n[i] <= '9')) q.s.id[k++] = n[i];
  q.s.id[k] = 0;
  if (!k) strcpy(q.s.id, "Style");
  if (edit(r, CMD_SETSTYLE, (long)&q) == 10) return 10;
  if (q.k < 0) return fail(10, "the style couldn't be made", NULL);
  return 0;
}
static int c_deletestyle(Rx *r)
{
  const char *n = rx_str(r->a, "NAME");
  int k = style_of(r, n);
  if (k < 0) return fail(10, "there is no style %s", n);
  if (edit(r, CMD_DELSTYLE, k)) return fail(10, "the style %s can't be deleted", n);
  return 0;
}

/* ---- tables */
/* the n'th table's (from 1) first paragraph, else the caret's table (n 0); -1 none */
static long table_para(Rx *r, long n)
{
  u32 i = 0;
  long k = 0;
  if (!n) {
    Pos lo, hi;
    lohi(r, &lo, &hi);
    if (in_table(&r->d->p[lo.para]->pf)) return (long)tbl_first(r->d, lo.para);
    n = 1;
  }
  while (i < r->d->np) {
    if (!in_table(&r->d->p[i]->pf)) { i++; continue; }
    if (++k == n) return (long)i;
    i = tbl_end(r->d, i);
  }
  return -1;
}
static long count_tables(Rx *r)
{
  u32 i = 0;
  long k = 0;
  while (i < r->d->np) {
    if (in_table(&r->d->p[i]->pf)) { k++; i = tbl_end(r->d, i); }
    else i++;
  }
  return k;
}
static void table_size(Rx *r, u32 first, int *rows, int *cols)
{
  u32 i, e = tbl_end(r->d, first);
  u16 t = top_cell(&r->d->p[first]->pf)->table;
  *rows = 0; *cols = 0;
  for (i = first; i < e; i++) {
    const Cell *c = cell_in(&r->d->p[i]->pf, t);
    if (!c) continue;
    if (c->row + 1 > *rows) *rows = c->row + 1;
    if (c->col + c->span > *cols) *cols = c->col + c->span;
  }
}
static int c_tableinfo(Rx *r)
{
  Rec c;
  Pos lo, hi;
  long tp = table_para(r, rx_num(r->a, "TABLE", 0));
  int rows = 0, cols = 0;
  lohi(r, &lo, &hi);
  rec_begin(&c, r);
  rec_addl(&c, "TABLES", count_tables(r));
  rec_addl(&c, "INTABLE", in_table(&r->d->p[lo.para]->pf));
  if (tp >= 0) table_size(r, (u32)tp, &rows, &cols);
  rec_addl(&c, "ROWS", rows);
  rec_addl(&c, "COLUMNS", cols);
  if (in_table(&r->d->p[lo.para]->pf)) {
    const Cell *ce = top_cell(&r->d->p[lo.para]->pf);
    rec_addl(&c, "ROW", ce->row + 1L);
    rec_addl(&c, "COLUMN", ce->col + 1L);
  } else { rec_addl(&c, "ROW", 0); rec_addl(&c, "COLUMN", 0); }
  return rec_end(&c);
}
/* cell (row, col) from 1 of the table: its paragraphs first..end */
static int cell_range(Rx *r, u32 *first, u32 *end)
{
  long tp = table_para(r, rx_num(r->a, "TABLE", 0));
  long row = rx_num(r->a, "ROW", 0), col = rx_num(r->a, "COLUMN", 0);
  u32 i, e;
  u16 t;
  if (tp < 0) return fail(10, "there is no such table", NULL);
  t = top_cell(&r->d->p[tp]->pf)->table;
  e = tbl_end(r->d, (u32)tp);
  for (i = (u32)tp; i < e; i++) {
    const Cell *c = cell_in(&r->d->p[i]->pf, t);
    if (c && c->row == row - 1 && col - 1 >= c->col && col - 1 < c->col + c->span) {
      *first = i;
      *end = cell_end(r->d, i);
      return 0;
    }
  }
  return fail(10, "the table has no such cell", NULL);
}
static int c_getcell(Rx *r)
{
  u32 a, e, i;
  Buf b;
  int rc;
  if ((rc = cell_range(r, &a, &e))) return rc;
  buf_init(&b);
  for (i = a; i < e; i++) { if (i > a) buf_addc(&b, '\n'); para_plain(&b, r->d->p[i]); }
  buf_addc(&b, 0);
  rc = give(r, b.data);
  buf_free(&b);
  return rc;
}
static int c_setcell(Rx *r)
{
  u32 a, e;
  Pos x, y;
  int rc;
  if ((rc = cell_range(r, &a, &e))) return rc;
  x.para = a; x.off = 0; y.para = e - 1; y.off = r->d->p[e - 1]->len;
  select(r, x, y);
  if (pos_cmp(x, y) && (rc = edit(r, CMD_DELETE, 0)) == 10) return rc;
  if (rx_str(r->a, "TEXT") && *rx_str(r->a, "TEXT")) return edit(r, CMD_TEXT, (long)rx_str(r->a, "TEXT"));
  return 0;
}
static int c_gotocell(Rx *r)
{
  u32 a, e;
  int rc;
  Pos x;
  if ((rc = cell_range(r, &a, &e))) return rc;
  x.para = a; x.off = 0;
  select(r, x, x);
  return 0;
}
static int need_table(Rx *r)
{
  Pos lo, hi;
  lohi(r, &lo, &hi);
  if (!in_table(&r->d->p[lo.para]->pf)) return fail(10, "the caret isn't in a table", NULL);
  return 0;
}
static int c_inserttable(Rx *r)
{
  long rows = rx_num(r->a, "ROWS", 0), cols = rx_num(r->a, "COLUMNS", 0);
  if (rows < 1 || rows > 255 || cols < 1 || cols > MAX_COLS) return fail(10, "a table has 1-255 rows and 1-64 columns", NULL);
  return edit(r, CMD_TABLE, (rows << 8) | cols);
}
static int c_tablerow(Rx *r)
{
  int rc;
  if ((rc = need_table(r))) return rc;
  if (rx_has(r->a, "DELETE")) return edit(r, CMD_DEL_ROW, 0);
  return edit(r, rx_has(r->a, "ABOVE") ? CMD_ROW_ABOVE : CMD_ROW_BELOW, 0);
}
static int c_tablecolumn(Rx *r)
{
  int rc;
  if ((rc = need_table(r))) return rc;
  if (rx_has(r->a, "DELETE")) return edit(r, CMD_DEL_COL, 0);
  return edit(r, rx_has(r->a, "LEFT") ? CMD_COL_LEFT : CMD_COL_RIGHT, 0);
}
static int c_deletetable(Rx *r) { int rc = need_table(r); return rc ? rc : edit(r, CMD_DEL_TABLE, 0); }
static int c_mergecells(Rx *r) { int rc = need_table(r); return rc ? rc : edit(r, CMD_MERGE, 0); }
static int c_splitcell(Rx *r)
{
  int rc = need_table(r);
  long c = rx_num(r->a, "COLUMNS", 2), rw = rx_num(r->a, "ROWS", 1);
  if (rc) return rc;
  if (c < 1 || c > 20 || rw < 1 || rw > 20) return fail(10, "1-20 columns and rows", NULL);
  return edit(r, CMD_SPLITCELLS, (c << 8) | rw);
}
static int c_tablesort(Rx *r)
{
  struct QSort q;
  int rc = need_table(r);
  if (rc) return rc;
  q.col = (int)rx_num(r->a, "COLUMN", 1) - 1; q.desc = rx_has(r->a, "DESCENDING"); q.numeric = rx_has(r->a, "NUMERIC"); q.header = rx_has(r->a, "HEADER");
  if (q.col < 0 || q.col >= MAX_COLS) return fail(10, "there is no such column", NULL);
  return edit(r, CMD_TSORT, (long)&q);
}
static int sep_of(Rx *r)
{
  const char *s = rx_str(r->a, "SEPARATOR");
  if (!s || str_ieq(s, "TAB")) return '\t';
  if (str_ieq(s, "COMMA")) return ',';
  if (str_ieq(s, "PARAGRAPH")) return 0;
  return (u8)s[0];
}
static int c_tabletotext(Rx *r) { int rc = need_table(r); return rc ? rc : edit(r, CMD_TOTEXT, sep_of(r)); }
static int c_texttotable(Rx *r) { return edit(r, CMD_TOTABLE, sep_of(r)); }
static int c_tablestyle(Rx *r)
{
  const char *n = rx_str(r->a, "NAME");
  int i, rc = need_table(r);
  if (rc) return rc;
  if (str_ieq(n, "NONE")) return edit(r, CMD_TSTYLE, 0);
  for (i = 0; i < r->d->ntstyles; i++) if (!r->d->tstyles[i].gone && (str_ieq(r->d->tstyles[i].name, n) || str_ieq(r->d->tstyles[i].id, n))) return edit(r, CMD_TSTYLE, i + 1);
  return fail(10, "there is no table style %s", n);
}

/* ---- fields, bookmarks, links, comments, tracked changes */
static int c_insertfield(Rx *r)
{
  const char *code = rx_str(r->a, "CODE");
  Pos lo, hi, at;
  FieldEnv e;
  int k;
  lohi(r, &lo, &hi);
  field_env(&e);
  e.L = r->h->layout ? r->h->layout(r->h->u) : NULL;
  doc_begin(r->d, lo);
  if (pos_cmp(lo, hi)) doc_delete(r->d, lo, hi);
  at = lo;
  k = field_insert(r->d, &at, code, &e, NULL);
  doc_end(r->d, at);
  changed(r);
  select(r, at, at);
  return k < 0 ? fail(10, "the field couldn't be put in", NULL) : 0;
}
static int c_updatefields(Rx *r)
{
  FieldEnv e;
  int n;
  Pos lo, hi;
  field_env(&e);
  e.L = r->h->layout ? r->h->layout(r->h->u) : NULL;
  lohi(r, &lo, &hi);
  if (rx_has(r->a, "ALL") || !pos_cmp(lo, hi)) n = field_update_all(r->d, &e);
  else n = field_update(r->d, lo, hi, &e);
  changed(r);
  return givel(r, n);
}
static int c_fields(Rx *r)
{
  List l;
  Pos *at;
  int n, i;
  if (!(at = (Pos *)malloc(4096 * sizeof *at))) return fail(10, "out of memory", NULL);
  n = field_list(r->d, doc_start(r->d), doc_end_pos(r->d), at, 4096);
  list_begin(&l, r);
  for (i = 0; i < n; i++) {
    const char *t = r->d->p[at[i].para]->t + at[i].off;
    const Field *f = IS_FSTART(t) ? field_get(r->d, fmark_index(t)) : NULL;
    char code[300];
    if (!f) continue;
    field_code_text(f->code, code, sizeof code);
    list_add(&l, code);
  }
  free(at);
  return list_end(&l);
}
static int c_fieldcodes(Rx *r)
{
  int on = rx_has(r->a, "ON") ? 1 : rx_has(r->a, "OFF") ? 0 : !r->d->fieldcodes;
  field_show_codes(r->d, on);
  changed(r);
  return 0;
}
static int c_bookmark(Rx *r) { return edit(r, CMD_BOOKMARK, (long)rx_str(r->a, "NAME")); }
static int c_bookmarks(Rx *r)
{
  List l;
  int i;
  Pos a, b;
  list_begin(&l, r);
  for (i = 0; i < r->d->nbmarks; i++)
    if (r->d->bmarks[i] && r->d->bmarks[i][0] != '_' && doc_bmark_find(r->d, r->d->bmarks[i], &a, &b)) list_add(&l, r->d->bmarks[i]);
  return list_end(&l);
}
static int c_link(Rx *r)
{
  struct QLink q;
  q.url = rx_str(r->a, "URL"); q.text = rx_str(r->a, "TEXT");
  return edit(r, CMD_LINK, (long)&q);
}
static int c_comment(Rx *r)
{
  Pos lo, hi;
  const char *au = rx_str(r->a, "AUTHOR");
  int k;
  lohi(r, &lo, &hi);
  if (!pos_cmp(lo, hi)) { Pos x = lo; x.off = 0; hi.off = r->d->p[hi.para]->len; lo = x; }
  k = doc_comment(r->d, lo, hi, rx_str(r->a, "TEXT"), au ? au : "ARexx", "RX", "");
  if (k < 0) return fail(10, "the comment couldn't be made", NULL);
  changed(r);
  return 0;
}
static int c_comments(Rx *r)
{
  List l;
  int i;
  Buf b;
  buf_init(&b);
  list_begin(&l, r);
  for (i = 0; i < r->d->ncomments; i++) {
    const Comment *c = &r->d->comments[i];
    Pos at;
    u32 k;
    if (!doc_comment_mark(r->d, i, 0, &at)) continue;
    b.len = 0;
    buf_adds(&b, c->author); buf_adds(&b, ": ");
    for (k = 0; k < c->text.np; k++) { if (k) buf_addc(&b, ' '); para_plain(&b, c->text.p[k]); }
    buf_addc(&b, 0);
    list_add(&l, b.data);
  }
  buf_free(&b);
  return list_end(&l);
}
static int c_track(Rx *r)
{
  int now = r->h->tracking ? r->h->tracking(r->h->u) : 0, want;
  unsigned long id;
  want = rx_has(r->a, "ON") ? 1 : rx_has(r->a, "OFF") ? 0 : !now;
  if (want == now) return 0;
  if (!r->h->command || !ui_id(r, "TRACK", &id)) return nohost();
  return r->h->command(r->h->u, id, 0, 0);
}
static int c_acceptall(Rx *r) { return edit(r, CMD_RESOLVE, 1 | (1 << 1)); }
static int c_rejectall(Rx *r) { return edit(r, CMD_RESOLVE, 0 | (1 << 1)); }
static int c_nextchange(Rx *r) { return edit(r, CMD_NEXTCHANGE, 1); }

/* ---- mail merge */
static int c_mergedata(Rx *r)
{
  char err[200] = "";
  MergeData *m = md_load_file(fpath(r, rx_str(r->a, "FILE")), err, sizeof err);
  MergeInfo *mi;
  if (!m) return fail(10, "%s", err[0] ? err : "the recipients couldn't be read");
  if (!(mi = merge_info(r->d))) { md_free(m); return fail(10, "out of memory", NULL); }
  snprintf(mi->src, sizeof mi->src, "%s", rx_str(r->a, "FILE"));
  if (!mi->type) mi->type = MT_LETTERS;
  merge_set_data(r->d, m);
  mi->loaded = 1;
  r->d->dirty = 1;
  return givel(r, merge_count(mi));
}
static int c_mergefield(Rx *r)
{
  char code[200];
  const char *n = rx_str(r->a, "NAME");
  RxArgs *old = r->a;
  RxArgs a2;
  char err[80];
  int rc;
  snprintf(code, sizeof code, " MERGEFIELD %s ", n);
  if (rx_parse("CODE/A/F", code, &a2, err, sizeof err)) { rx_args_free(&a2); return 10; }
  r->a = &a2;
  rc = c_insertfield(r);
  r->a = old;
  rx_args_free(&a2);
  return rc;
}
static int c_mergeinfo(Rx *r)
{
  Rec c;
  MergeInfo *mi = r->d->merge;
  int i;
  rec_begin(&c, r);
  rec_add(&c, "SOURCE", mi ? mi->src : "");
  rec_addl(&c, "RECORDS", mi && mi->data ? merge_count(mi) : 0L);
  rec_addl(&c, "COLUMNS", mi && mi->data ? (long)mi->data->ncols : 0L);
  if (mi && mi->data) {
    Buf b;
    buf_init(&b);
    for (i = 0; i < mi->data->ncols; i++) { if (i) buf_addc(&b, ','); buf_adds(&b, mi->data->cols[i]); }
    buf_addc(&b, 0);
    rec_add(&c, "NAMES", b.data);
    buf_free(&b);
  } else rec_add(&c, "NAMES", "");
  return rec_end(&c);
}
static int c_mailmerge(Rx *r)
{
  const char *out = rx_str(r->a, "OUTPUT");
  MergeInfo *mi = r->d->merge;
  char err[200] = "";
  long from = rx_num(r->a, "FROM", 1), to;
  int n = 0;
  Buf errs;
  const char *dot = strrchr(out, '.');
  if (!mi || !merge_ensure(r->d, err, sizeof err)) return fail(10, "%s", err[0] ? err : "the document has no recipients (MERGEDATA)");
  mi = r->d->merge;
  to = rx_num(r->a, "TO", merge_count(mi));
  if (from < 1 || to < from || to > merge_count(mi)) return fail(10, "there are no such records", NULL);
  buf_init(&errs);
  if (dot && str_ieq(dot, ".pdf")) {
    int files = 0;
    struct FontSet *fs = r->h->fonts ? r->h->fonts(r->h->u) : NULL;
    if (!fs) { buf_free(&errs); return nohost(); }
    if (!merge_to_pdf(r->d, (int)from - 1, (int)to - 1, rx_has(r->a, "EACH"), -1, fpath(r, out), fs, NULL, NULL, &files, &errs)) {
      buf_free(&errs); return fail(10, "%s couldn't be written", out);
    }
    buf_free(&errs);
    return givel(r, files ? (long)(to - from + 1) : 0L);
  } else {
    Doc *m = merge_build(r->d, (int)from - 1, (int)to - 1, NULL, NULL, &n, &errs);
    int ok;
    buf_free(&errs);
    if (!m) return fail(10, "nothing was merged", NULL);
    ok = doc_save_file(m, fpath(r, out));
    doc_free(m);
    if (!ok) return fail(10, "%s couldn't be written", out);
    return givel(r, n);
  }
}


/* ---- making a book: contents, headers and footers, the document's look */
static int c_toc(Rx *r)
{
  struct Layout *L = r->h->layout ? r->h->layout(r->h->u) : NULL;
  Pos at, hi;
  int again = 0, n = 0;
  if (!L) return nohost();
  lohi(r, &at, &hi);
  if (rx_has(r->a, "UPDATE")) {
    Pos st, en;
    if (refs_block_find(r->d, BK_TOC, 0, &st, &en) < 0) return fail(5, "the document has no table of contents", NULL);
  }
  if (rx_has(r->a, "UPDATE")) at = doc_start(r->d);     /* (an existing table is found wherever it is) */
  do {
    lay_update(L);
    if (!doc_toc(r->d, L, &at, &again)) return fail(10, "the table of contents couldn't be made", NULL);
  } while (again && ++n < 3);
  if (!rx_has(r->a, "UPDATE")) { at = pos_clamp(r->d, at); select(r, at, at); }
  changed(r);
  return 0;
}
/* "%p" the page number, "%n" the number of pages, "%%" a percent sign: into story_set_text's {page} */
static char *hf_text(const char *t)
{
  Buf b;
  buf_init(&b);
  for (; *t; t++) {
    if (t[0] == '%' && t[1] == 'p') { buf_adds(&b, "{page}"); t++; }
    else if (t[0] == '%' && t[1] == 'n') { buf_adds(&b, "{pages}"); t++; }
    else if (t[0] == '%' && t[1] == '%') { buf_addc(&b, '%'); t++; }
    else buf_addc(&b, *t);
  }
  buf_addc(&b, 0);
  if (b.oom) { buf_free(&b); return NULL; }
  return buf_take(&b);
}
static int headfoot(Rx *r, int footer)
{
  const char *t = rx_str(r->a, "TEXT"), *al = rx_str(r->a, "ALIGN"), *tabs = rx_str(r->a, "TABS");
  int k = doc_hf_style(r->d, footer), a = footer ? AL_CENTER : AL_LEFT, i;
  char *u;
  ParaFmt tp;
  memset(&tp, 0, sizeof tp);
  if (tabs) {
    char bad[40];
    const char *e = parse_tabs(tabs, &tp, bad, sizeof bad);
    if (e) return fail(10, e, bad);
  }
  if (al) {
    a = str_ieq(al, "LEFT") ? AL_LEFT : (str_ieq(al, "CENTER") || str_ieq(al, "CENTRE")) ? AL_CENTER : str_ieq(al, "RIGHT") ? AL_RIGHT : -1;
    if (a < 0) return fail(10, "%s isn't LEFT, CENTER or RIGHT", al);
  }
  if (!(u = hf_text(t ? t : ""))) return fail(10, "out of memory", NULL);
  /* the document's own, and every section's that has its own */
  if (!story_set_text(r->d, footer ? &r->d->ftr[HF_DEFAULT] : &r->d->hdr[HF_DEFAULT], u, k < 0 ? 0 : k, a)) { free(u); return fail(10, "out of memory", NULL); }
  for (i = 0; i < r->d->nsects; i++)
    if (r->d->sects[i].hf) story_set_text(r->d, &r->d->sects[i].hf[(footer ? HF_N : 0) + HF_DEFAULT], u, k < 0 ? 0 : k, a);
  free(u);
  if (tabs) {
    /* the stops given, on the header's or footer's paragraph (the document's and each section's own) */
    Story *ss[1 + 64];
    int ns = 0, j;
    ss[ns++] = footer ? &r->d->ftr[HF_DEFAULT] : &r->d->hdr[HF_DEFAULT];
    for (i = 0; i < r->d->nsects && ns < 65; i++) if (r->d->sects[i].hf) ss[ns++] = &r->d->sects[i].hf[(footer ? HF_N : 0) + HF_DEFAULT];
    for (j = 0; j < ns; j++)
      if (ss[j]->np) {
        ParaFmt *pf = &ss[j]->p[0]->pf;
        memcpy(pf->tabs, tp.tabs, sizeof tp.tabs); memcpy(pf->tabkind, tp.tabkind, sizeof tp.tabkind); memcpy(pf->tablead, tp.tablead, sizeof tp.tablead);
        ss[j]->p[0]->ver++;
      }
  }
  if (rx_has(r->a, "FIRSTPAGE")) {
    /* a different first page: nothing on it */
    r->d->titlepg = 1;
    story_set_text(r->d, footer ? &r->d->ftr[HF_FIRST] : &r->d->hdr[HF_FIRST], "", 0, AL_LEFT);
  } else if (rx_has(r->a, "SAMEFIRST")) r->d->titlepg = 0;
  r->d->dirty = 1; r->d->ver++;
  edit(r, CMD_PAGESETUP, 0);
  changed(r);
  return 0;
}
static int c_header(Rx *r) { return headfoot(r, 0); }
static int c_footer(Rx *r) { return headfoot(r, 1); }
static int c_stylepagebreak(Rx *r)
{
  const char *n = rx_str(r->a, "NAME");
  int k = style_of(r, n);
  struct QStyle q;
  if (k < 0) return fail(10, "there is no style %s", n);
  if (r->d->styles[k].type != ST_PARA) return fail(10, "%s isn't a paragraph style", n);
  memset(&q, 0, sizeof q);
  q.k = k; q.s = r->d->styles[k];
  q.s.opf.pagebreak = (u8)!rx_has(r->a, "OFF");
  q.s.pmask |= PM_BREAK;
  if (edit(r, CMD_SETSTYLE, (long)&q)) return fail(10, "the style %s couldn't be changed", n);
  changed(r);
  return 0;
}
/* a look by its number (from 1) or its name as the Design tab shows it */
static int look_of(const char *v, const char *const *names, int n)
{
  int i;
  char *e;
  long k = strtol(v, &e, 10);
  if (*v && !*e) return k >= 1 && k <= n ? (int)k - 1 : -1;
  for (i = 0; i < n; i++) if (str_ieq(v, names[i])) return i;
  return -1;
}
static const char *const ss_names[SS_N] = { "Quill", "Modern", "Classic", "Elegant", "Simple", "Bold" };
static const char *const tf_names[TF_N] = { "Times New Roman/Arial", "Calibri/Cambria", "Calibri", "Cambria/Calibri", "Arial", "Times New Roman" };
static const char *const cs_names[CS_N] = { "Quill", "Blue", "Blue Green", "Green", "Orange", "Red", "Violet", "Grey" };
static int look(Rx *r, const char *const *names, int n, int (*fn)(Doc *, int), const char *what)
{
  const char *v = rx_str(r->a, "NAME");
  int k = look_of(v, names, n);
  Pos c, a;
  if (k < 0) {
    /* "Times New Roman / Arial" as the ribbon writes it */
    char t[64];
    size_t i, o = 0;
    for (i = 0; v[i] && o < sizeof t - 1; i++) if (!(v[i] == ' ' && (v[i + 1] == '/' || (i && v[i - 1] == '/')))) t[o++] = v[i];
    t[o] = 0;
    k = look_of(t, names, n);
  }
  if (k < 0) { char m[80]; snprintf(m, sizeof m, "there is no %s %%s", what); return fail(10, m, v); }
  sel(r, &c, &a);
  if (!fn(r->d, k)) return fail(10, "out of memory", NULL);
  select(r, pos_clamp(r->d, a), pos_clamp(r->d, c));
  changed(r);
  return 0;
}
static int c_styleset(Rx *r) { return look(r, ss_names, SS_N, doc_style_set, "style set"); }
static int c_themefonts(Rx *r) { return look(r, tf_names, TF_N, doc_theme_fonts, "theme font pair"); }
static int c_colorset(Rx *r) { return look(r, cs_names, CS_N, doc_color_set, "colour set"); }

/* ---- counts, spelling, the program */
static int c_wordcount(Rx *r)
{
  Rec c;
  long ch, ns, pa;
  counts(r->d, &ch, &ns, &pa);
  if (!rx_has(r->a, "STEM") && !rx_has(r->a, "VAR")) return givel(r, (long)doc_count_words(r->d));
  rec_begin(&c, r);
  rec_addl(&c, "WORDS", (long)doc_count_words(r->d));
  rec_addl(&c, "CHARACTERS", ch);
  rec_addl(&c, "CHARACTERSNOSPACES", ns);
  rec_addl(&c, "PARAGRAPHS", pa);
  rec_addl(&c, "PAGES", pages(r));
  return rec_end(&c);
}
static int c_getwords(Rx *r) { return givel(r, (long)doc_count_words(r->d)); }
static int c_getpages(Rx *r) { return givel(r, pages(r)); }
static int c_checkword(Rx *r)
{
  const Spell *s = r->h->spell ? (const Spell *)r->h->spell(r->h->u) : NULL;
  const char *w = rx_str(r->a, "WORD"), *stem = rx_str(r->a, "STEM");
  int ok;
  if (!s) return nohost();
  ok = spell_ok(s, w, (u32)strlen(w));
  if (stem) {
    char *sug[10];
    int n = ok ? 0 : spell_suggest(s, w, (u32)strlen(w), sug, 10), i, rc = 0;
    for (i = 0; i < n; i++) { if (!rc) rc = stem_item(r, stem, i + 1, sug[i]); free(sug[i]); }
    if (!rc) rc = stem_count(r, stem, n);
    if (rc) return rc;
  }
  return give(r, ok ? "1" : "0");
}
const char *rx_version = "Quill";
static int c_requesters(Rx *r)
{
  if (!r->h->requesters) return nohost();
  r->h->requesters(r->h->u, !rx_has(r->a, "OFF"));
  return 0;
}
static int c_version(Rx *r) { return give(r, rx_version); }
static int c_lasterror(Rx *r) { char t[200]; snprintf(t, sizeof t, "%s", last_err); return give(r, t); }
static int c_commands(Rx *r);
static int c_cmd(Rx *r);
static int c_help(Rx *r);

typedef struct { const char *name, *tmpl; RxFn fn; } RxCmd;
#define RV "VAR/K"
#define RS "VAR/K,STEM/K"
static const RxCmd cmds[] = {
  /* documents and windows */
  { "NEW", NULL, c_new }, { "OPEN", "FILE/A", c_open }, { "SAVE", NULL, c_save },
  { "SAVEAS", "FILE/A,FORMAT/K", c_saveas }, { "EXPORT", "FILE/A,FORMAT/K,FROM/K/N,TO/K/N", c_export },
  { "EXPORTPDF", "FILE/A,FROM/K/N,TO/K/N", c_exportpdf }, { "CLOSE", "FORCE/S", c_close }, { "PRINT", NULL, c_print },
  { "ACTIVATE", NULL, c_activate }, { "WINDOWS", RS, c_windows }, { "WINDOW", "NUMBER/A/N", c_window },
  { "GETFILENAME", RV, c_filename }, { "DOCINFO", RS, c_docinfo },
  { "PROPERTIES", "TITLE/K,AUTHOR/K,SUBJECT/K,KEYWORDS/K,COMMENTS/K,CATEGORY/K,COMPANY/K,MANAGER/K,STATUS/K", c_setproperty },
  { "SETPROPERTY", "TITLE/K,AUTHOR/K,SUBJECT/K,KEYWORDS/K,COMMENTS/K,CATEGORY/K,COMPANY/K,MANAGER/K,STATUS/K", c_setproperty },
  { "MODIFIED", RV, c_modified },
  /* text and the selection */
  { "TEXT", "TEXT/A/F", c_text }, { "INSERT", "TEXT/A/F", c_text }, { "NEWPARAGRAPH", NULL, c_newpara }, { "TAB", NULL, c_tab },
  { "LINEBREAK", NULL, c_linebreak }, { "PAGEBREAK", NULL, c_pagebreak },
  { "DELETE", "COUNT/N", c_delete }, { "BACKSPACE", "COUNT/N", c_backspace },
  { "GETTEXT", "ALL/S,PARAGRAPH/K/N," RS, c_gettext },
  { "SELECT", "ALL/S,NONE/S,WORD/S,SENTENCE/S,WHOLEPARAGRAPH/S,PARAGRAPH/K/N,CHAR/K/N,TOPARAGRAPH/K/N,TOCHAR/K/N,COUNT/K/N", c_select },
  { "SELECTALL", NULL, c_selectall }, { "GETSELECTION", RS, c_getselection }, { "GETCURSOR", RS, c_getselection },
  { "GOTO", "PARAGRAPH/N,CHAR/K/N,TOP/S,END/S,BOOKMARK/K", c_goto }, { "GOTOTOP", NULL, c_gototop }, { "GOTOEND", NULL, c_gotoend },
  { "MOVE", "BY/N,WORDS/S,PARAGRAPHS/S,EXTEND/S", c_move },
  { "FIND", "TEXT/A,CASE/S,WORDS/S,BACKWARDS/S," RV, c_find },
  { "REPLACE", "FIND/A,WITH/A,CASE/S,WORDS/S,ALL/S," RV, c_replace },
  { "CUT", NULL, c_cut }, { "COPY", NULL, c_copy }, { "PASTE", NULL, c_paste }, { "UNDO", NULL, c_undo }, { "REDO", NULL, c_redo },
  /* formatting */
  { "BOLD", "ON/S,OFF/S", c_bold }, { "ITALIC", "ON/S,OFF/S", c_italic }, { "UNDERLINE", "ON/S,OFF/S", c_underline },
  { "STRIKE", "ON/S,OFF/S", c_strike }, { "SUPERSCRIPT", "ON/S,OFF/S", c_super }, { "SUBSCRIPT", "ON/S,OFF/S", c_sub },
  { "CAPS", "ON/S,OFF/S", c_caps },
  { "FONT", "NAME/A/F", c_font }, { "SIZE", "POINTS/A", c_size }, { "COLOR", "RGB/A", c_color }, { "COLOUR", "RGB/A", c_color },
  { "HIGHLIGHT", "RGB/A", c_highlight }, { "GETFORMAT", RS, c_getformat },
  { "SETFORMAT", "FONT/K,SIZE/K,BOLD/K,ITALIC/K,UNDERLINE/K,STRIKE/K,SUPERSCRIPT/K,SUBSCRIPT/K,CAPS/K,SMALLCAPS/K,HIDDEN/K,COLOR=COLOUR/K,HIGHLIGHT/K", c_setformat },
  { "SETPARAGRAPH", "ALIGN/K,LEFT/K,RIGHT/K,FIRST/K,BEFORE/K,AFTER/K,LINESPACING/K,KEEPNEXT/K,KEEPLINES/K,PAGEBREAK/K,OUTLINELEVEL/K,TABS/K", c_setparagraph },
  { "ALIGN", "MODE/A", c_align }, { "BULLETS", NULL, c_bullets }, { "NUMBERING", NULL, c_numbering },
  { "INDENT", NULL, c_indent }, { "OUTDENT", NULL, c_outdent }, { "CLEARFORMAT", NULL, c_clearformat },
  /* styles */
  { "STYLE", "NAME/A/F", c_style }, { "GETSTYLE", RV, c_getstyle }, { "STYLES", "PARAGRAPH/S,CHARACTER/S," RS, c_styles },
  { "NEWSTYLE", "NAME/A,BASEDON/K,CHARACTER/S", c_newstyle }, { "DELETESTYLE", "NAME/A/F", c_deletestyle },
  /* tables */
  { "INSERTTABLE", "ROWS/A/N,COLUMNS/A/N", c_inserttable }, { "TABLEINFO", "TABLE/K/N," RS, c_tableinfo },
  { "GETCELL", "ROW/A/N,COLUMN/A/N,TABLE/K/N," RV, c_getcell }, { "SETCELL", "ROW/A/N,COLUMN/A/N,TABLE/K/N,TEXT/F", c_setcell },
  { "GOTOCELL", "ROW/A/N,COLUMN/A/N,TABLE/K/N", c_gotocell },
  { "TABLEROW", "ABOVE/S,BELOW/S,DELETE/S", c_tablerow }, { "TABLECOLUMN", "LEFT/S,RIGHT/S,DELETE/S", c_tablecolumn },
  { "DELETETABLE", NULL, c_deletetable }, { "MERGECELLS", NULL, c_mergecells }, { "SPLITCELL", "COLUMNS/N,ROWS/K/N", c_splitcell },
  { "TABLESORT", "COLUMN/N,DESCENDING/S,NUMERIC/S,HEADER/S", c_tablesort }, { "TABLESTYLE", "NAME/A/F", c_tablestyle },
  { "TABLETOTEXT", "SEPARATOR/K", c_tabletotext }, { "TEXTTOTABLE", "SEPARATOR/K", c_texttotable },
  /* fields, bookmarks, links, comments, changes */
  { "INSERTFIELD", "CODE/A/F", c_insertfield }, { "UPDATEFIELDS", "ALL/S," RV, c_updatefields }, { "FIELDS", RS, c_fields },
  { "FIELDCODES", "ON/S,OFF/S", c_fieldcodes },
  { "BOOKMARK", "NAME/A", c_bookmark }, { "BOOKMARKS", RS, c_bookmarks }, { "LINK", "URL/A,TEXT/K/F", c_link },
  { "COMMENT", "TEXT/A/F,AUTHOR/K", c_comment }, { "COMMENTS", RS, c_comments },
  { "TRACKCHANGES", "ON/S,OFF/S", c_track }, { "ACCEPTALL", NULL, c_acceptall }, { "REJECTALL", NULL, c_rejectall },
  { "NEXTCHANGE", NULL, c_nextchange },
  /* mail merge */
  { "MERGEDATA", "FILE/A," RV, c_mergedata }, { "MERGEFIELD", "NAME/A", c_mergefield }, { "MERGEINFO", RS, c_mergeinfo },
  { "MAILMERGE", "OUTPUT/A,FROM/K/N,TO/K/N,EACH/S," RV, c_mailmerge },
  /* counts, spelling, the program, the menus' commands */
  { "WORDCOUNT", RS, c_wordcount }, { "GETWORDS", RV, c_getwords }, { "GETPAGES", RV, c_getpages },
  { "CHECKWORD", "WORD/A," RS, c_checkword }, { "TOC", "UPDATE/S", c_toc },
  { "HEADER", "TEXT/F,ALIGN/K,TABS/K,FIRSTPAGE/S,SAMEFIRST/S", c_header }, { "FOOTER", "TEXT/F,ALIGN/K,TABS/K,FIRSTPAGE/S,SAMEFIRST/S", c_footer },
  { "STYLEPAGEBREAK", "NAME/A,ON/S,OFF/S", c_stylepagebreak },
  { "STYLESET", "NAME/A/F", c_styleset }, { "THEMEFONTS", "NAME/A/F", c_themefonts },
  { "COLORSET", "NAME/A/F", c_colorset }, { "COLOURSET", "NAME/A/F", c_colorset },
  { "VERSION", RV, c_version }, { "REQUESTERS", "ON/S,OFF/S", c_requesters }, { "LASTERROR", RV, c_lasterror },
  { "COMMANDS", "MENUS/S," RS, c_commands }, { "CMD", "NAME/A,ENTRY/K/N", c_cmd }, { "QUILLHELP", "COMMAND/A," RV, c_help },
};
#define NCMDS ((int)(sizeof cmds / sizeof cmds[0]))
int rx_command_count(void) { return NCMDS; }
const char *rx_command_name(int i, const char **tmpl) { if (i < 0 || i >= NCMDS) return NULL; if (tmpl) *tmpl = cmds[i].tmpl ? cmds[i].tmpl : ""; return cmds[i].name; }

static int ui_id(Rx *r, const char *name, unsigned long *id)
{
  int i;
  for (i = 0; i < r->h->nnames; i++) if (str_ieq(r->h->names[i].name, name)) { *id = r->h->names[i].id; return 1; }
  return 0;
}
static int c_commands(Rx *r)
{
  List l;
  int i;
  list_begin(&l, r);
  if (!rx_has(r->a, "MENUS")) for (i = 0; i < NCMDS; i++) list_add(&l, cmds[i].name);
  for (i = 0; i < r->h->nnames; i++) list_add(&l, r->h->names[i].name);
  return list_end(&l);
}
static int c_help(Rx *r)
{
  const char *n = rx_str(r->a, "COMMAND");
  int i;
  for (i = 0; i < NCMDS; i++) if (str_ieq(cmds[i].name, n)) return give(r, cmds[i].tmpl ? cmds[i].tmpl : "");
  for (i = 0; i < r->h->nnames; i++) if (str_ieq(r->h->names[i].name, n)) { char t[120]; snprintf(t, sizeof t, "ENTRY/K/N (%s)", r->h->names[i].label); return give(r, t); }
  return fail(10, "there is no command %s", n);
}
static int run_ui(Rx *r, unsigned long id)
{
  if (!r->h->command) return nohost();
  return r->h->command(r->h->u, id, rx_num(r->a, "ENTRY", 0), rx_has(r->a, "ENTRY"));
}
static int c_cmd(Rx *r)
{
  const char *n = rx_str(r->a, "NAME");
  unsigned long id;
  long v;
  if (ui_id(r, n, &id)) return run_ui(r, id);
  if (parse_long(n, &v) && v > 0) {
    int i;
    for (i = 0; i < r->h->nnames; i++) if (r->h->names[i].id == (unsigned long)v) return run_ui(r, (unsigned long)v);
  }
  return fail(10, "there is no menu command %s", n);
}

/* ------------------------------------------------------------------ */
int rx_run(RxHost *h, const char *line, Buf *result)
{
  char name[40], err[200], *u = NULL;
  const char *p, *args;
  size_t k = 0;
  int i, rc;
  RxArgs a;
  Rx r;
  if (result) result->len = 0;
  if (!line) return fail(20, "no command", NULL);
  if (h->latin1) {
    /* the line in UTF-8 */
    size_t n = strlen(line), o = 0;
    if (!(u = (char *)malloc(n * 2 + 1))) return fail(10, "out of memory", NULL);
    for (p = line; *p; p++) o += (size_t)utf8_put(u + o, (u8)*p);
    u[o] = 0;
    line = u;
  }
  p = line;
  while (*p == ' ' || *p == '\t') p++;
  while (*p && *p != ' ' && *p != '\t' && *p != '\n') { if (k < sizeof name - 1) name[k++] = (char)up((u8)*p); p++; }
  name[k] = 0;
  args = p;
  memset(&r, 0, sizeof r);
  r.h = h; r.res = result; r.a = &a;
  if (!(r.d = h->doc(h->u))) { free(u); return fail(10, "no document", NULL); }
  for (i = 0; i < NCMDS; i++) if (!strcmp(cmds[i].name, name)) break;
  if (i < NCMDS && cmds[i].fn != c_lasterror) last_err[0] = 0;
  if (i < NCMDS) {
    if ((rc = rx_parse(cmds[i].tmpl, args, &a, err, sizeof err))) { rx_args_free(&a); free(u); return fail(rc, "%s", err); }
    rc = cmds[i].fn(&r);
  } else {
    unsigned long id;
    if (!ui_id(&r, name, &id)) { free(u); return fail(20, "there is no command %s", name); }
    if ((rc = rx_parse("ENTRY/N", args, &a, err, sizeof err))) { rx_args_free(&a); free(u); return fail(rc, "%s", err); }
    rc = run_ui(&r, id);
  }
  rx_args_free(&a);
  free(u);
  if (result && h->latin1 && result->len) {
    /* back to Latin-1 for the script */
    char *l = (char *)malloc(result->len * 3 + 4);
    if (l) {
      size_t n = utf8_to_latin1(result->data, result->len, l, result->len * 3 + 4);
      if (n > result->len) n = result->len;
      memcpy(result->data, l, n); result->len = n;
      free(l);
    }
  }
  if (result) { buf_addc(result, 0); result->len--; }
  return rc;
}
