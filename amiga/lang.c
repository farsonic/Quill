/* lang.c - see lang.h */
#include <string.h>
#include <stdlib.h>
#include <proto/exec.h>
#include <proto/locale.h>
#include "lang.h"

const char *const ui_languages[UI_NLANG] = { "English", "Deutsch", "Fran\347ais", "Espa\361ol", "Italiano" };
static const char *const codes[UI_NLANG] = { "en", "de", "fr", "es", "it" };
static const char *const names[UI_NLANG] = { "english", "deutsch", "fran\347ais", "espa\361ol", "italiano" };   /* Locale's */

void (*lang_missing_hook)(const char *english);
#ifdef QUILL_LANG_TABLE
/* the table: English, then each other language in order (NULL: as English); generated from
   tools/lang by tools/mklang.py */
typedef struct { const char *s[UI_NLANG]; } Words;
static const Words table[] = {
#include "lang_table.h"
  { { NULL } }
};
#define NWORDS ((int)(sizeof table / sizeof table[0]))
static const Words *byen[NWORDS + 1];   /* sorted by the English, for bsearch */
static int nby, cur;

/* qsort's and bsearch's comparisons, both by the English (bsearch's key is the plain string) */
static int cmp_words(const void *a, const void *b) { return strcmp((*(const Words *const *)a)->s[0], (*(const Words *const *)b)->s[0]); }
static int cmp_key(const void *k, const void *b) { return strcmp((const char *)k, (*(const Words *const *)b)->s[0]); }
/* the interface in language lang (a LANG_; anything else means English). The first call also
   builds byen, the table sorted by its English, so tr() gives the English back until then */
void lang_set(int lang)
{
  int i;
  cur = lang >= 0 && lang < UI_NLANG ? lang : LANG_EN;
  if (!nby) {
    for (i = 0; i < NWORDS; i++) if (table[i].s[0]) byen[nby++] = &table[i];
    qsort(byen, (size_t)nby, sizeof byen[0], cmp_words);
  }
}
/* the words for a key (the English, or "ctx:English"), NULL if there is no row or no translation */
static const char *look(const char *key, int *found)
{
  const Words *const *w = (const Words *const *)bsearch(key, byen, (size_t)nby, sizeof byen[0], cmp_key);
  *found = w != NULL;
  return w ? (*w)->s[cur] : NULL;
}
#else
/* (optimisation 2026-12-30) the translations packed (amiga/lang_pack.h, made by tools/mklang.py):
   the English strings' hashes, sorted, and for each other language its translations in that order,
   deflated. lang_set inflates only the language chosen; English needs nothing at all. The plain
   table of all five languages took about 680 KB of memory; this takes the packed blocks (160 KB)
   and the one language in use (about 140 KB). Built with -DQUILL_LANG_TABLE, the plain table */
#include "lang_pack.h"
#include "../core/zip.h"
static char *words[UI_NLANG];           /* each language inflated so far: its strings one after another */
static unsigned long *offs[UI_NLANG];   /* each row's string in words; ~0: as the English */
static int cur;
static unsigned long lang_hash(const char *s)
{
  unsigned long h = 0x811C9DC5UL;
  for (; *s; s++) h = ((h ^ (unsigned char)*s) * 0x01000193UL) & 0xFFFFFFFFUL;
  return h;
}
/* a language once inflated is kept: what tr() gave stays valid, as with the plain table (windows
   and lists made before a change of language may still point at the words) */
void lang_set(int lang)
{
  char *w;
  unsigned long *of;
  lang = lang >= 0 && lang < UI_NLANG ? lang : LANG_EN;
  cur = LANG_EN;
  if (lang == LANG_EN) return;
  if (words[lang]) { cur = lang; return; }
  w = (char *)malloc(lang_rawlen[lang] + 1);
  of = (unsigned long *)malloc(LANG_NROWS * sizeof *of);
  if (w && of && zinflate(lang_z[lang], lang_zlen[lang], (unsigned char *)w, lang_rawlen[lang]) == (long)lang_rawlen[lang]) {
    unsigned long o = 0;
    int i;
    w[lang_rawlen[lang]] = 0;
    for (i = 0; i < LANG_NROWS && o < lang_rawlen[lang]; i++) {
      of[i] = w[o] ? o : ~0UL;
      while (o < lang_rawlen[lang] && w[o]) o++;
      o++;
    }
    for (; i < LANG_NROWS; i++) of[i] = ~0UL;
    words[lang] = w; offs[lang] = of; cur = lang;
  } else { free(w); free(of); }        /* (out of memory: English) */
}
static const char *look(const char *key, int *found)
{
  unsigned long h = lang_hash(key);
  int lo = 0, hi = LANG_NROWS - 1;
  *found = 0;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (lang_hashes[mid] == h) { *found = 1; return offs[cur][mid] == ~0UL ? NULL : words[cur] + offs[cur][mid]; }
    if (lang_hashes[mid] < h) lo = mid + 1; else hi = mid - 1;
  }
  return NULL;
}
#endif
/* the LANG_ lang_set chose */
int lang_current(void) { return cur; }
/* the words in the language chosen: a pointer into the built-in table (not to be freed or
   changed), or english itself when the table hasn't got it or has no translation for it */
const char *tr(const char *english)
{
  const char *t;
  int found;
  if (cur == LANG_EN || !english || !*english) return english;
  t = look(english, &found);
  if (!found && lang_missing_hook) lang_missing_hook(english);       /* (testing: a string with no row) */
  return t ? t : english;
}
/* (see lang.h) a row of its own for words used in two senses: "menu:Format" */
const char *tr_ctx(const char *ctx, const char *english)
{
  char key[96];
  const char *t;
  int found;
  if (cur == LANG_EN || !english || !*english || strlen(ctx) + strlen(english) + 2 > sizeof key) return tr(english);
  strcpy(key, ctx); strcat(key, ":"); strcat(key, english);
  t = look(key, &found);
  return t ? t : tr(english);
}
/* the two-letter code Quill.prefs keeps (language=de); English's for a number out of range */
const char *lang_code(int lang) { return codes[lang >= 0 && lang < UI_NLANG ? lang : 0]; }
/* the LANG_ for a code from lang_code (as read back from Quill.prefs), -1 if it isn't one */
int lang_by_code(const char *code)
{
  int i;
  for (i = 0; i < UI_NLANG; i++) if (!strcmp(code, codes[i])) return i;
  return -1;
}
/* locale.library, open only while lang_system looks (the proto/ calls go through this global) */
struct Library *LocaleBase;
/* the first of the user's preferred languages in Locale prefs that Quill speaks, else English.
   Locale names them in their own words, lower case ("deutsch"), so they are matched by their
   start against names[]. The library is opened just for this and closed again */
/* (parity) the local time's minutes east of UTC, from the Locale preferences (0 without locale.library) */
int lang_utc_offset(void)
{
  struct Library *lb = OpenLibrary((STRPTR)"locale.library", 38);
  struct Locale *loc;
  int off = 0;
  if (!lb) return 0;
  LocaleBase = lb;
  if ((loc = OpenLocale(NULL))) { off = -(int)loc->loc_GMTOffset; CloseLocale(loc); }
  CloseLibrary(lb); LocaleBase = NULL;
  return off;
}
int lang_system(void)
{
  int found = LANG_EN, i, k;
  struct Locale *loc;
  if (!(LocaleBase = OpenLibrary((STRPTR)"locale.library", 38))) return LANG_EN;
  if ((loc = OpenLocale(NULL))) {
    for (k = 0; k < 10 && loc->loc_PrefLanguages[k] && found == LANG_EN; k++) {
      const char *p = (const char *)loc->loc_PrefLanguages[k];
      for (i = 1; i < UI_NLANG; i++) if (!strncmp(p, names[i], strlen(names[i]))) { found = i; break; }
    }
    CloseLocale(loc);
  }
  CloseLibrary(LocaleBase); LocaleBase = NULL;
  return found;
}
