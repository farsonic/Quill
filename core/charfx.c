/* charfx.c - see charfx.h. WP9/WP10's core helpers: kept run properties, enclosed characters,
   WP10's numbering formats and Sort Text. Written for Quill from Word's documented behaviour. */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "charfx.h"
#include "fonts.h"
#include "inspect.h"

/* ------------------------------------------------------------------ */
/* kept run properties: one table for the program, only added to */
#define MAX_RX 4000
static char **rx_tab; static int rx_n, rx_cap;

u16 rx_add(const char *xml, size_t n)
{
  int i;
  char *c;
  if (!xml || !n) return 0;
  for (i = 0; i < rx_n; i++) if (strlen(rx_tab[i]) == n && !memcmp(rx_tab[i], xml, n)) return (u16)(i + 1);
  if (rx_n >= MAX_RX) return 0;
  if (rx_n >= rx_cap) {
    int nc = rx_cap ? rx_cap * 2 : 16;
    char **nt = (char **)realloc(rx_tab, (size_t)nc * sizeof(char *));
    if (!nt) return 0;
    rx_tab = nt; rx_cap = nc;
  }
  if (!(c = str_ndup(xml, n))) return 0;
  rx_tab[rx_n++] = c;
  return (u16)rx_n;
}
const char *rx_text(u16 rx) { return rx && rx <= rx_n ? rx_tab[rx - 1] : ""; }
/* (parity 2026-12-30) each text's w:kern, read once (the table is only added to: -1 not read yet) */
static i16 *rx_kerns; static int rx_nkerns;
int rx_kern(u16 rx)
{
  const char *t, *v;
  int k = 0;
  if (!rx || rx > rx_n) return 0;
  if (rx > rx_nkerns) {
    int nc = rx_cap > rx ? rx_cap : rx, i;
    i16 *nk = (i16 *)realloc(rx_kerns, (size_t)nc * sizeof(i16));
    if (!nk) return 0;
    for (i = rx_nkerns; i < nc; i++) nk[i] = -1;
    rx_kerns = nk; rx_nkerns = nc;
  }
  if (rx_kerns[rx - 1] >= 0) return rx_kerns[rx - 1];
  t = rx_tab[rx - 1];
  if ((v = strstr(t, "<w:kern ")) && (v = strstr(v, "w:val=\"")) && v < strchr(strstr(t, "<w:kern "), '>')) k = atoi(v + 7);
  if (k < 0 || k > 3276) k = 0;
  rx_kerns[rx - 1] = (i16)k;
  return k;
}
int cf_kerned(const CharFmt *f) { int k = f->rx ? rx_kern(f->rx) : 0; return k > 0 && f->size >= k; }
/* (parity 2026-12-30) each text's w14:ligatures and w14:numForm, read once (0xFF not read yet) */
static u16 *rx_tys; static int rx_ntys;
int rx_ty(u16 rx)
{
  const char *t, *v, *e;
  int k = 0;
  if (!rx || rx > rx_n) return 0;
  if (rx > rx_ntys) {
    int nc = rx_cap > rx ? rx_cap : rx, i;
    u16 *nk = (u16 *)realloc(rx_tys, (size_t)nc * sizeof(u16));
    if (!nk) return 0;
    for (i = rx_ntys; i < nc; i++) nk[i] = 0xFFFF;
    rx_tys = nk; rx_ntys = nc;
  }
  if (rx_tys[rx - 1] != 0xFFFF) return rx_tys[rx - 1];
  t = rx_tab[rx - 1];
  if ((v = strstr(t, "<w14:ligatures ")) && (e = strchr(v, '>')) && (v = strstr(v, "w14:val=\"")) && v < e) {
    v += 9;
    if (!strncmp(v, "all\"", 4) || (strstr(v, "standard") && strstr(v, "standard") < e)) k |= TYB_LIGA;
  }
  if ((v = strstr(t, "<w14:numForm ")) && (e = strchr(v, '>'))) {
    const char *o = strstr(v, "w14:val=\"oldStyle\""), *l = strstr(v, "w14:val=\"lining\"");
    if (o && o < e) k |= TYB_ONUM; else if (l && l < e) k |= TYB_LNUM;
  }
  if ((v = strstr(t, "<w14:numSpacing ")) && (e = strchr(v, '>'))) {
    const char *tb = strstr(v, "w14:val=\"tabular\""), *pr = strstr(v, "w14:val=\"proportional\"");
    if (tb && tb < e) k |= TYB_TNUM; else if (pr && pr < e) k |= TYB_PNUM;
  }
  if ((v = strstr(t, "<w14:styleSet ")) && (e = strchr(v, '>')) && (v = strstr(v, "w14:id=\"")) && v < e) {
    int id = atoi(v + 8);
    if (id >= 1 && id <= 20) k |= id << 8;
  }
  rx_tys[rx - 1] = (u16)k;
  return k;
}
/* the end of the element starting at s[0] == '<' (just past its end tag or "/>"), counting nesting */
static const char *elem_end(const char *s)
{
  int depth = 0;
  while (*s) {
    if (s[0] == '<' && s[1] == '/') { const char *e = strchr(s, '>'); if (!e) return s + strlen(s); s = e + 1; if (--depth <= 0) return s; continue; }
    if (s[0] == '<') {
      const char *e = strchr(s, '>');
      if (!e) return s + strlen(s);
      if (e[-1] == '/') { s = e + 1; if (depth == 0) return s; continue; }
      depth++; s = e + 1; continue;
    }
    s++;
  }
  return s;
}
u16 rx_edit(u16 rx, const char *name, const char *add)
{
  const char *s = rx_text(rx);
  size_t nl = strlen(name);
  Buf b;
  u16 r;
  buf_init(&b);
  while (*s) {
    if (s[0] == '<' && !strncmp(s + 1, name, nl) && (s[1 + nl] == ' ' || s[1 + nl] == '/' || s[1 + nl] == '>')) { s = elem_end(s); continue; }
    if (s[0] == '<') { const char *e = elem_end(s); buf_add(&b, s, (size_t)(e - s)); s = e; continue; }
    s++;
  }
  if (add && *add) buf_adds(&b, add);
  r = b.oom ? rx : rx_add(b.data ? b.data : "", b.len);
  buf_free(&b);
  return r;
}

u16 rx_typography(u16 rx, int kind)
{
  switch (kind) {
  case TY_LIG_STD: return rx_edit(rx, "w14:ligatures", "<w14:ligatures w14:val=\"standard\"/>");
  case TY_LIG_NONE: return rx_edit(rx, "w14:ligatures", NULL);
  case TY_NUM_OLD: return rx_edit(rx, "w14:numForm", "<w14:numForm w14:val=\"oldStyle\"/>");
  case TY_NUM_LINING: return rx_edit(rx, "w14:numForm", "<w14:numForm w14:val=\"lining\"/>");
  case TY_NUM_TABULAR: return rx_edit(rx, "w14:numSpacing", "<w14:numSpacing w14:val=\"tabular\"/>");
  case TY_NUM_PROP: return rx_edit(rx, "w14:numSpacing", "<w14:numSpacing w14:val=\"proportional\"/>");
  }
  return rx;
}

/* ------------------------------------------------------------------ */
/* enclosed characters */
static const char *const en_sym[5] = { "", "\xE2\x97\x8B", "\xE2\x96\xA1", "\xE2\x96\xB3", "\xE2\x97\x87" };   /* ○ □ △ ◇ */
const char *enclose_symbol(int shape) { return shape > 0 && shape <= EN_DIAMOND ? en_sym[shape] : ""; }
/* the shape a symbol stands for (Word's own and their look-alikes), 0 none */
static int en_shape(const char *s, size_t n)
{
  static const struct { const char *u; int shape; } sy[] = {
    { "\xE2\x97\x8B", EN_CIRCLE }, { "\xE2\x97\xAF", EN_CIRCLE }, { "\xE3\x80\x87", EN_CIRCLE },    /* ○ ◯ 〇 */
    { "\xE2\x96\xA1", EN_SQUARE }, { "\xE2\x96\xA2", EN_SQUARE }, { "\xE2\x97\xBB", EN_SQUARE },    /* □ ▢ ◻ */
    { "\xE2\x96\xB3", EN_TRIANGLE }, { "\xE2\x96\xBD", EN_TRIANGLE },                             /* △ ▽ */
    { "\xE2\x97\x87", EN_DIAMOND }, { "\xE2\x97\x8A", EN_DIAMOND } };                             /* ◇ ◊ */
  size_t i;
  for (i = 0; i < sizeof sy / sizeof sy[0]; i++) if (strlen(sy[i].u) == n && !memcmp(sy[i].u, s, n)) return sy[i].shape;
  return 0;
}
int enclose_parse(const char *instr, int *shape, int *enlarge, char *text, size_t cap)
{
  const char *s = instr, *a, *comma, *close;
  while (*s == ' ') s++;
  if ((s[0] | 32) != 'e' || (s[1] | 32) != 'q' || s[2] != ' ') return 0;
  s += 3;
  while (*s == ' ') s++;
  if (strncmp(s, "\\o", 2)) return 0;
  s += 2;
  while (*s == ' ') s++;
  if (strncmp(s, "\\ac(", 4)) return 0;
  a = s + 4;
  if (!(comma = strchr(a, ',')) || !(close = strchr(comma, ')'))) return 0;
  /* the symbol is either side of the comma (Word puts it first) */
  if ((*shape = en_shape(a, (size_t)(comma - a)))) a = comma + 1;
  else if ((*shape = en_shape(comma + 1, (size_t)(close - comma - 1)))) close = comma;
  else return 0;
  if (cap) {
    size_t n = (size_t)(close - a);
    if (n >= cap) n = cap - 1;
    memcpy(text, a, n); text[n] = 0;
  }
  *enlarge = strstr(close, "enlarge") != NULL;
  return 1;
}
void enclose_code(char *out, size_t cap, int shape, int enlarge, const char *text)
{
  snprintf(out, cap, "eq \\o\\ac(%s,%s)%s", enclose_symbol(shape), text, enlarge ? " \\* enlarge" : "");
}

/* ------------------------------------------------------------------ */
/* WP10's numbering formats */
static const char *const ones[20] = { "", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Eleven", "Twelve",
                                      "Thirteen", "Fourteen", "Fifteen", "Sixteen", "Seventeen", "Eighteen", "Nineteen" };
static const char *const tens[10] = { "", "", "Twenty", "Thirty", "Forty", "Fifty", "Sixty", "Seventy", "Eighty", "Ninety" };
static const char *const ordones[20] = { "", "First", "Second", "Third", "Fourth", "Fifth", "Sixth", "Seventh", "Eighth", "Ninth", "Tenth",
                                         "Eleventh", "Twelfth", "Thirteenth", "Fourteenth", "Fifteenth", "Sixteenth", "Seventeenth", "Eighteenth",
                                         "Nineteenth" };
static const char *const ordtens[10] = { "", "", "Twentieth", "Thirtieth", "Fortieth", "Fiftieth", "Sixtieth", "Seventieth", "Eightieth", "Ninetieth" };
/* the letters a counting by letters goes through (UTF-8, a space between): repeated past the end, as
   Word's letters are (aa, bb), up to 4 times */
static const char *const nf_alpha[] = {
  /* NF_RUSSIAN_LOWER */ "\320\260 \320\261 \320\262 \320\263 \320\264 \320\265 \320\266 \320\267 \320\270 \320\272 \320\273 \320\274 \320\275 \320\276 \320\277 \321\200 \321\201 \321\202 \321\203 \321\204 \321\205 \321\206 \321\207 \321\210 \321\211 \321\215 \321\216 \321\217",
  /* NF_ARABIC_ALPHA */ "\330\243 \330\250 \330\252 \330\253 \330\254 \330\255 \330\256 \330\257 \330\260 \330\261 \330\262 \330\263 \330\264 \330\265 \330\266 \330\267 \330\270 \330\271 \330\272 \331\201 \331\202 \331\203 \331\204 \331\205 \331\206 \331\207 \331\210 \331\212",
  /* NF_ARABIC_ABJAD */ "\330\243 \330\250 \330\254 \330\257 \331\207 \331\210 \330\262 \330\255 \330\267 \331\212 \331\203 \331\204 \331\205 \331\206 \330\263 \330\271 \331\201 \330\265 \331\202 \330\261 \330\264 \330\252 \330\253 \330\256 \330\260 \330\266 \330\270 \330\272",
  /* NF_HEBREW2 */ "\327\220 \327\221 \327\222 \327\223 \327\224 \327\225 \327\226 \327\227 \327\230 \327\231 \327\233 \327\234 \327\236 \327\240 \327\241 \327\242 \327\244 \327\246 \327\247 \327\250 \327\251 \327\252",
  /* NF_AIUEO */ "\357\275\261 \357\275\262 \357\275\263 \357\275\264 \357\275\265 \357\275\266 \357\275\267 \357\275\270 \357\275\271 \357\275\272 \357\275\273 \357\275\274 \357\275\275 \357\275\276 \357\275\277 \357\276\200 \357\276\201 \357\276\202 \357\276\203 \357\276\204 \357\276\205 \357\276\206 \357\276\207 \357\276\210 \357\276\211 \357\276\212 \357\276\213 \357\276\214 \357\276\215 \357\276\216 \357\276\217 \357\276\220 \357\276\221 \357\276\222 \357\276\223 \357\276\224 \357\276\225 \357\276\226 \357\276\227 \357\276\230 \357\276\231 \357\276\232 \357\276\233 \357\276\234 \357\275\246 \357\276\235",
  /* NF_AIUEO_FULLWIDTH */ "\343\202\242 \343\202\244 \343\202\246 \343\202\250 \343\202\252 \343\202\253 \343\202\255 \343\202\257 \343\202\261 \343\202\263 \343\202\265 \343\202\267 \343\202\271 \343\202\273 \343\202\275 \343\202\277 \343\203\201 \343\203\204 \343\203\206 \343\203\210 \343\203\212 \343\203\213 \343\203\214 \343\203\215 \343\203\216 \343\203\217 \343\203\222 \343\203\225 \343\203\230 \343\203\233 \343\203\236 \343\203\237 \343\203\240 \343\203\241 \343\203\242 \343\203\244 \343\203\246 \343\203\250 \343\203\251 \343\203\252 \343\203\253 \343\203\254 \343\203\255 \343\203\257 \343\203\262 \343\203\263",
  /* NF_IROHA */ "\357\275\262 \357\276\233 \357\276\212 \357\276\206 \357\276\216 \357\276\215 \357\276\204 \357\276\201 \357\276\230 \357\276\207 \357\276\231 \357\275\246 \357\276\234 \357\275\266 \357\276\226 \357\276\200 \357\276\232 \357\275\277 \357\276\202 \357\276\210 \357\276\205 \357\276\227 \357\276\221 \357\275\263 \343\203\260 \357\276\211 \357\275\265 \357\275\270 \357\276\224 \357\276\217 \357\275\271 \357\276\214 \357\275\272 \357\275\264 \357\276\203 \357\275\261 \357\275\273 \357\275\267 \357\276\225 \357\276\222 \357\276\220 \357\275\274 \343\203\261 \357\276\213 \357\276\223 \357\275\276 \357\275\275",
  /* NF_IROHA_FULLWIDTH */ "\343\202\244 \343\203\255 \343\203\217 \343\203\213 \343\203\233 \343\203\230 \343\203\210 \343\203\201 \343\203\252 \343\203\214 \343\203\253 \343\203\262 \343\203\257 \343\202\253 \343\203\250 \343\202\277 \343\203\254 \343\202\275 \343\203\204 \343\203\215 \343\203\212 \343\203\251 \343\203\240 \343\202\246 \343\203\260 \343\203\216 \343\202\252 \343\202\257 \343\203\244 \343\203\236 \343\202\261 \343\203\225 \343\202\263 \343\202\250 \343\203\206 \343\202\242 \343\202\265 \343\202\255 \343\203\246 \343\203\241 \343\203\237 \343\202\267 \343\203\261 \343\203\222 \343\203\242 \343\202\273 \343\202\271",
  /* NF_GANADA */ "\352\260\200 \353\202\230 \353\213\244 \353\235\274 \353\247\210 \353\260\224 \354\202\254 \354\225\204 \354\236\220 \354\260\250 \354\271\264 \355\203\200 \355\214\214 \355\225\230",
  /* NF_CHOSUNG */ "\343\204\261 \343\204\264 \343\204\267 \343\204\271 \343\205\201 \343\205\202 \343\205\205 \343\205\207 \343\205\210 \343\205\212 \343\205\213 \343\205\214 \343\205\215 \343\205\216",
  /* NF_THAI_LETTERS */ "\340\270\201 \340\270\202 \340\270\204 \340\270\207 \340\270\210 \340\270\211 \340\270\212 \340\270\213 \340\270\214 \340\270\215 \340\270\216 \340\270\217 \340\270\220 \340\270\221 \340\270\222 \340\270\223 \340\270\224 \340\270\225 \340\270\226 \340\270\227 \340\270\230 \340\270\231 \340\270\232 \340\270\233 \340\270\234 \340\270\235 \340\270\236 \340\270\237 \340\270\240 \340\270\241 \340\270\242 \340\270\243 \340\270\245 \340\270\247 \340\270\250 \340\270\251 \340\270\252 \340\270\253 \340\270\254 \340\270\255 \340\270\256",
  /* NF_HINDI_VOWELS */ "\340\244\205 \340\244\206 \340\244\207 \340\244\210 \340\244\211 \340\244\212 \340\244\213 \340\244\217 \340\244\220 \340\244\223 \340\244\224 \340\244\205\340\244\202 \340\244\205\340\244\203",
  /* NF_HINDI_CONSONANTS */ "\340\244\225 \340\244\226 \340\244\227 \340\244\230 \340\244\231 \340\244\232 \340\244\233 \340\244\234 \340\244\235 \340\244\236 \340\244\237 \340\244\240 \340\244\241 \340\244\242 \340\244\243 \340\244\244 \340\244\245 \340\244\246 \340\244\247 \340\244\250 \340\244\252 \340\244\253 \340\244\254 \340\244\255 \340\244\256 \340\244\257 \340\244\260 \340\244\262 \340\244\265 \340\244\266 \340\244\267 \340\244\270 \340\244\271",
  /* NF_IDEOGRAPH_TRADITIONAL */ "\347\224\262 \344\271\231 \344\270\231 \344\270\201 \346\210\212 \345\267\261 \345\272\232 \350\276\233 \345\243\254 \347\231\270",
  /* NF_IDEOGRAPH_ZODIAC */ "\345\255\220 \344\270\221 \345\257\205 \345\215\257 \350\276\260 \345\267\263 \345\215\210 \346\234\252 \347\224\263 \351\205\211 \346\210\214 \344\272\245",
  /* NF_IDEOGRAPH_ZODIAC_TRADITIONAL */ "\347\224\262\345\255\220 \344\271\231\344\270\221 \344\270\231\345\257\205 \344\270\201\345\215\257 \346\210\212\350\276\260 \345\267\261\345\267\263 \345\272\232\345\215\210 \350\276\233\346\234\252 \345\243\254\347\224\263 \347\231\270\351\205\211 \347\224\262\346\210\214 \344\271\231\344\272\245 \344\270\231\345\255\220 \344\270\201\344\270\221 \346\210\212\345\257\205 \345\267\261\345\215\257 \345\272\232\350\276\260 \350\276\233\345\267\263 \345\243\254\345\215\210 \347\231\270\346\234\252" };
static int nf_alpha_of(int fmt)
{
  switch (fmt) {
  case NF_RUSSIAN_LOWER: case NF_RUSSIAN_UPPER: return 0;
  case NF_ARABIC_ALPHA: return 1; case NF_ARABIC_ABJAD: return 2; case NF_HEBREW2: return 3;
  case NF_AIUEO: return 4; case NF_AIUEO_FULLWIDTH: return 5; case NF_IROHA: return 6; case NF_IROHA_FULLWIDTH: return 7;
  case NF_GANADA: return 8; case NF_CHOSUNG: return 9; case NF_THAI_LETTERS: return 10;
  case NF_HINDI_VOWELS: return 11; case NF_HINDI_CONSONANTS: return 12;
  case NF_IDEOGRAPH_TRADITIONAL: return 13; case NF_IDEOGRAPH_ZODIAC: return 14; case NF_IDEOGRAPH_ZODIAC_TRADITIONAL: return 15;
  }
  return -1;
}
/* UTF-8 of one code point (below U+10000) onto o; how many bytes */
static int nf_put(char *o, u32 c)
{
  if (c < 0x80) { o[0] = (char)c; return 1; }
  if (c < 0x800) { o[0] = (char)(0xC0 | c >> 6); o[1] = (char)(0x80 | (c & 63)); return 2; }
  o[0] = (char)(0xE0 | c >> 12); o[1] = (char)(0x80 | (c >> 6 & 63)); o[2] = (char)(0x80 | (c & 63)); return 3;
}
/* each decimal digit through a table of code points (zero first) */
static void nf_digits(char *out, u32 n, const u32 *dig)
{
  char t[12];
  int i, o = 0;
  sprintf(t, "%lu", (unsigned long)n);
  for (i = 0; t[i] && o < 20; i++) o += nf_put(out + o, dig[t[i] - '0']);
  out[o] = 0;
}
/* counting with the ideographs' thousands, hundreds and tens (U+5343, U+767E, U+5341): no one before a unit in
   the counting styles (U+5341 for 10, U+4E8CU+5341 for 20), one in the legal ones; up to 9999, digits beyond */
static void nf_count(char *out, u32 n, const u32 *dig, const u32 *unit, int legal)
{
  static const u32 pw[4] = { 1000, 100, 10, 1 };
  int o = 0, k;
  if (n == 0 || n > 9999) { nf_digits(out, n, dig); return; }
  for (k = 0; k < 4; k++) {
    u32 d = n / pw[k] % 10;
    if (!d) continue;
    if (d != 1 || k == 3 || legal) o += nf_put(out + o, dig[d]);
    if (k < 3) o += nf_put(out + o, unit[k]);
  }
  out[o] = 0;
}
/* Hebrew numerals (hebrew1): hundreds, tens, ones; 15 and 16 as 9+6 and 9+7 */
static void nf_hebrew(char *out, u32 n)
{
  static const u32 h[4] = { 0x5E7, 0x5E8, 0x5E9, 0x5EA }, t[9] = { 0x5D9, 0x5DB, 0x5DC, 0x5DE, 0x5E0, 0x5E1, 0x5E2, 0x5E4, 0x5E6 };
  int o = 0;
  if (n == 0 || n > 999) { sprintf(out, "%lu", (unsigned long)n); return; }
  while (n >= 400 && o < 15) { o += nf_put(out + o, 0x5EA); n -= 400; }
  if (n >= 100) { o += nf_put(out + o, h[n / 100 - 1]); n %= 100; }
  if (n == 15 || n == 16) { o += nf_put(out + o, 0x5D8); o += nf_put(out + o, n == 15 ? 0x5D5 : 0x5D6); n = 0; }
  if (n >= 10) { o += nf_put(out + o, t[n / 10 - 1]); n %= 10; }
  if (n) o += nf_put(out + o, 0x5D0 + n - 1);
  out[o] = 0;
}
int nf_counter(char *out, u32 n, int fmt)
{
  static const u32 ideo[10] = { 0x3007, 0x4E00, 0x4E8C, 0x4E09, 0x56DB, 0x4E94, 0x516D, 0x4E03, 0x516B, 0x4E5D };
  static const u32 legal_jp[10] = { 0x3007, 0x58F1, 0x5F10, 0x53C2, 0x56DB, 0x4F0D, 0x516D, 0x4E03, 0x516B, 0x4E5D };
  static const u32 legal_cn[10] = { 0x96F6, 0x58F9, 0x8D30, 0x53C1, 0x8086, 0x4F0D, 0x9646, 0x67D2, 0x634C, 0x7396 };
  static const u32 legal_tw[10] = { 0x96F6, 0x58F9, 0x8CB3, 0x53C3, 0x8086, 0x4F0D, 0x9678, 0x67D2, 0x634C, 0x7396 };
  static const u32 units[3] = { 0x5343, 0x767E, 0x5341 }, units_legal_cn[3] = { 0x4EDF, 0x4F70, 0x62FE }, units_legal_jp[3] = { 0x9621, 0x767E, 0x62FE };
  static const u32 kodig[10] = { 0xC601, 0xC77C, 0xC774, 0xC0BC, 0xC0AC, 0xC624, 0xC721, 0xCE60, 0xD314, 0xAD6C };
  static const u32 kounit[3] = { 0xCC9C, 0xBC31, 0xC2ED };
  static const u32 fullw[10] = { 0xFF10, 0xFF11, 0xFF12, 0xFF13, 0xFF14, 0xFF15, 0xFF16, 0xFF17, 0xFF18, 0xFF19 };
  static const u32 thai[10] = { 0xE50, 0xE51, 0xE52, 0xE53, 0xE54, 0xE55, 0xE56, 0xE57, 0xE58, 0xE59 };
  static const u32 deva[10] = { 0x966, 0x967, 0x968, 0x969, 0x96A, 0x96B, 0x96C, 0x96D, 0x96E, 0x96F };
  int a;
  switch (fmt) {
  case NF_DECIMAL_ZERO: sprintf(out, n < 10 ? "0%lu" : "%lu", (unsigned long)n); return 1;
  case NF_ORDINAL: {
    const char *suf = (n % 100 >= 11 && n % 100 <= 13) ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th";
    sprintf(out, "%lu%s", (unsigned long)n, suf);
    return 1; }
  case NF_CARDINAL_TEXT: case NF_ORDINAL_TEXT:
    /* words up to 99 (Word goes further; past 99 the number itself) */
    if (n == 0 || n > 99) { sprintf(out, "%lu", (unsigned long)n); return 1; }
    if (n < 20) strcpy(out, fmt == NF_ORDINAL_TEXT ? ordones[n] : ones[n]);
    else if (n % 10 == 0) strcpy(out, fmt == NF_ORDINAL_TEXT ? ordtens[n / 10] : tens[n / 10]);
    else sprintf(out, "%s-%s", tens[n / 10], fmt == NF_ORDINAL_TEXT ? ordones[n % 10] : ones[n % 10]);
    if (fmt == NF_ORDINAL_TEXT || n >= 20) { char *p = out + 1; for (; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32); }
    return 1;
  case NF_HEX: sprintf(out, "%lX", (unsigned long)n); return 1;
  case NF_NUMBER_IN_DASH: sprintf(out, "- %lu -", (unsigned long)n); return 1;
  case NF_CHICAGO: {
    static const char *const sym[4] = { "*", "\342\200\240", "\342\200\241", "\302\247" };
    int rep = n ? (int)((n - 1) / 4) + 1 : 1, i;
    const char *c = sym[n ? (n - 1) % 4 : 0];
    if (rep > 6) rep = 6;
    *out = 0;
    for (i = 0; i < rep; i++) strcat(out, c);
    return 1; }
  case NF_DECIMAL_FULLWIDTH: case NF_DECIMAL_FULLWIDTH2: nf_digits(out, n, fullw); return 1;
  case NF_THAI_NUMBERS: nf_digits(out, n, thai); return 1;
  case NF_HINDI_NUMBERS: nf_digits(out, n, deva); return 1;
  case NF_IDEOGRAPH_DIGITAL: case NF_TAIWANESE_DIGITAL: case NF_KOREAN_DIGITAL2: nf_digits(out, n, ideo); return 1;
  case NF_KOREAN_DIGITAL: nf_digits(out, n, kodig); return 1;
  case NF_JAPANESE_COUNTING: case NF_CHINESE_COUNTING: case NF_TAIWANESE_COUNTING: case NF_CHINESE_COUNTING_THOUSAND:
  case NF_TAIWANESE_COUNTING_THOUSAND: case NF_JAPANESE_DIGITAL_TEN_THOUSAND: nf_count(out, n, ideo, units, 0); return 1;
  case NF_JAPANESE_LEGAL: nf_count(out, n, legal_jp, units_legal_jp, 1); return 1;
  case NF_CHINESE_LEGAL_SIMPLIFIED: nf_count(out, n, legal_cn, units_legal_cn, 1); return 1;
  case NF_IDEOGRAPH_LEGAL_TRADITIONAL: nf_count(out, n, legal_tw, units_legal_cn, 1); return 1;
  case NF_KOREAN_COUNTING: case NF_KOREAN_LEGAL: nf_count(out, n, kodig, kounit, 0); return 1;
  case NF_DECIMAL_ENCLOSED_CIRCLE: case NF_DECIMAL_ENCLOSED_CIRCLE_CHINESE:
    if (n >= 1 && n <= 20) { out[nf_put(out, 0x2460 + n - 1)] = 0; return 1; }
    sprintf(out, "%lu", (unsigned long)n); return 1;
  case NF_DECIMAL_ENCLOSED_FULLSTOP:
    if (n >= 1 && n <= 20) { out[nf_put(out, 0x2488 + n - 1)] = 0; return 1; }
    sprintf(out, "%lu.", (unsigned long)n); return 1;
  case NF_DECIMAL_ENCLOSED_PAREN:
    if (n >= 1 && n <= 20) { out[nf_put(out, 0x2474 + n - 1)] = 0; return 1; }
    sprintf(out, "(%lu)", (unsigned long)n); return 1;
  case NF_IDEOGRAPH_ENCLOSED_CIRCLE:
    if (n >= 1 && n <= 10) { out[nf_put(out, 0x3220 + n - 1)] = 0; return 1; }
    sprintf(out, "%lu", (unsigned long)n); return 1;
  case NF_HEBREW1: nf_hebrew(out, n); return 1;
  }
  if ((a = nf_alpha_of(fmt)) >= 0 && n >= 1) {
    const char *s = nf_alpha[a], *e;
    u32 count = 1, k, i, rep;
    int o = 0;
    for (e = s; *e; e++) if (*e == ' ') count++;
    k = (n - 1) % count; rep = (n - 1) / count + 1;
    if (rep > 4) rep = 4;
    if (fmt == NF_IDEOGRAPH_TRADITIONAL || fmt == NF_IDEOGRAPH_ZODIAC || fmt == NF_IDEOGRAPH_ZODIAC_TRADITIONAL) {
      if (n > count) { sprintf(out, "%lu", (unsigned long)n); return 1; }   /* (they don't go round) */
      rep = 1;
    }
    for (i = 0; i < k; i++) s = strchr(s, ' ') + 1;
    e = strchr(s, ' ');
    if (!e) e = s + strlen(s);
    for (i = 0; i < rep && o + (int)(e - s) < 23; i++) { memcpy(out + o, s, (size_t)(e - s)); o += (int)(e - s); }
    out[o] = 0;
    if (fmt == NF_RUSSIAN_UPPER) {                        /* Cyrillic capitals: U+0430-044F less 0x20 */
      u8 *p = (u8 *)out;
      for (; *p; p += 2) {
        if (p[0] == 0xD0 && p[1] >= 0xB0) p[1] = (u8)(p[1] - 0x20);
        else if (p[0] == 0xD1 && p[1] >= 0x80 && p[1] <= 0x8F) { p[0] = 0xD0; p[1] = (u8)(p[1] + 0x20); }
      }
    }
    return 1;
  }
  return 0;
}
static const char *const nf_names[] = { "bullet", "decimal", "lowerLetter", "upperLetter", "lowerRoman", "upperRoman", "none",
                                        "decimalZero", "ordinal", "cardinalText", "ordinalText",
  "hex", "chicago", "ideographDigital", "japaneseCounting", "aiueo", "iroha", "decimalFullWidth", "decimalHalfWidth", "japaneseLegal",
  "japaneseDigitalTenThousand", "decimalEnclosedCircle", "decimalFullWidth2", "aiueoFullWidth", "irohaFullWidth", "ganada", "chosung",
  "decimalEnclosedFullstop", "decimalEnclosedParen", "decimalEnclosedCircleChinese", "ideographEnclosedCircle", "ideographTraditional",
  "ideographZodiac", "ideographZodiacTraditional", "taiwaneseCounting", "ideographLegalTraditional", "taiwaneseCountingThousand",
  "taiwaneseDigital", "chineseCounting", "chineseLegalSimplified", "chineseCountingThousand", "koreanDigital", "koreanCounting",
  "koreanLegal", "koreanDigital2", "vietnameseCounting", "russianLower", "russianUpper", "numberInDash", "hebrew1", "hebrew2",
  "arabicAlpha", "arabicAbjad", "hindiVowels", "hindiConsonants", "hindiNumbers", "hindiCounting", "thaiLetters", "thaiNumbers",
  "thaiCounting", "bahtText", "dollarText" };
const char *nf_name(int fmt) { return fmt >= 0 && fmt < (int)(sizeof nf_names / sizeof nf_names[0]) ? nf_names[fmt] : "decimal"; }
int nf_from_name(const char *name)
{
  int i;
  for (i = 0; i < (int)(sizeof nf_names / sizeof nf_names[0]); i++) if (!strcmp(name, nf_names[i])) return i;
  return -1;
}

/* ------------------------------------------------------------------ */
/* Sort Text */
/* a Latin-1 letter without its accent, in lower case (the order Word sorts in: accents after the plain letter) */
static u32 fold(u32 c, int *accent)
{
  static const char base[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyty";   /* U+00E0..U+00FF */
  *accent = 0;
  if (c >= 'A' && c <= 'Z') return c + 32;
  if (c >= 0xC0 && c <= 0xDE && c != 0xD7) c += 32;
  if (c >= 0xE0 && c <= 0xFF && c != 0xF7) { *accent = (int)c; return (u32)(u8)base[c - 0xE0]; }
  return c;
}
/* field k (1 up; 0 the whole text) of s[0..n) split at sep: where it starts and how long */
static void field_of(const char *s, u32 n, int k, char sep, u32 *a, u32 *len)
{
  u32 i = 0, st = 0;
  int f = 1;
  if (k <= 0) { *a = 0; *len = n; return; }
  for (i = 0; i <= n; i++) {
    if (i == n || s[i] == sep) {
      if (f == k) { *a = st; *len = i - st; return; }
      f++; st = i + 1;
    }
  }
  *a = n; *len = 0;
}
long sort_number(const char *s, u32 n, int *found)
{
  u32 i = 0;
  long v = 0, frac = 0, scale = 1000;
  int neg = 0, any = 0;
  while (i < n && !(s[i] >= '0' && s[i] <= '9')) i++;
  if (i < n && i > 0 && s[i - 1] == '-') neg = 1;
  while (i < n) {
    if (s[i] >= '0' && s[i] <= '9') { if (v < 100000000L) v = v * 10 + (s[i] - '0'); any = 1; i++; }
    else if (s[i] == ',' && i + 3 < n && s[i + 1] >= '0' && s[i + 1] <= '9' && s[i + 2] >= '0' && s[i + 2] <= '9' && s[i + 3] >= '0' && s[i + 3] <= '9' &&
             (i + 4 >= n || !(s[i + 4] >= '0' && s[i + 4] <= '9'))) i++;              /* thousands */
    else break;
  }
  if (i + 1 < n && (s[i] == '.' || s[i] == ',') && s[i + 1] >= '0' && s[i + 1] <= '9') {
    i++;
    while (i < n && s[i] >= '0' && s[i] <= '9') { if (scale > 1) { scale /= 10; frac += (s[i] - '0') * scale; } i++; }
  }
  *found = any;
  if (v > 2000000L) v = 2000000L;
  v = v * 1000 + frac;
  return neg ? -v : v;
}
/* month names (English, and their first three letters) */
static int month_of(const char *s, u32 n)
{
  static const char *const m[12] = { "january", "february", "march", "april", "may", "june", "july", "august", "september", "october", "november", "december" };
  int k;
  u32 i;
  char w[12];
  if (n < 3 || n > 9) return 0;
  for (i = 0; i < n; i++) w[i] = (char)(s[i] | 32);
  w[n] = 0;
  for (k = 0; k < 12; k++) if (!strncmp(m[k], w, n) && (n == 3 || n == strlen(m[k]))) return k + 1;
  return 0;
}
long sort_date(const char *s, u32 n)
{
  long num[3];
  int nn = 0, month = 0, mpos = -1, iso = 0;
  u32 i = 0;
  long y, m, d;
  while (i < n && nn < 3) {
    if (s[i] >= '0' && s[i] <= '9') {
      long v = 0;
      u32 st = i;
      while (i < n && s[i] >= '0' && s[i] <= '9' && v < 100000) v = v * 10 + (s[i++] - '0');
      if (nn == 0 && i - st == 4) iso = 1;
      num[nn++] = v;
    } else if ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z') {
      u32 st = i;
      while (i < n && (s[i] | 32) >= 'a' && (s[i] | 32) <= 'z') i++;
      if (!month && (month = month_of(s + st, i - st))) mpos = nn;
    } else i++;
  }
  if (month) {
    if (nn < 2) return 0;
    m = month;
    if (mpos == 0) { d = num[0]; y = num[1]; }       /* March 12, 2024 */
    else { d = num[0]; y = num[1]; }                 /* 12 March 2024 */
  } else {
    if (nn < 3) return 0;
    if (iso) { y = num[0]; m = num[1]; d = num[2]; }
    else { d = num[0]; m = num[1]; y = num[2]; }     /* day first, as in Britain */
  }
  if (y < 100) y += y < 50 ? 2000 : 1900;
  if (m < 1 || m > 12 || d < 1 || d > 31) return 0;
  return y * 372 + m * 31 + d;
}
/* one paragraph's keys, worked out once */
typedef struct { char *t[3]; u32 tn[3]; long v[3]; int has[3]; Para *p; } SortItem;
static const SortOpt *so;
/* the paragraph's text without objects' and fields' placeholders */
static char *plain_text(const Para *p, u32 *n)
{
  char *o = (char *)malloc(p->len + 1);
  u32 i = 0, k = 0;
  if (!o) return NULL;
  while (i < p->len) {
    int used;
    u32 c = utf8_get(p->t + i, p->len - i, &used);
    if (c < 0xE000 || (c > 0xF8FF && c < 0xF0000)) { memcpy(o + k, p->t + i, (size_t)used); k += (u32)used; }
    i += (u32)used;
  }
  o[k] = 0; *n = k;
  return o;
}
static int cmp_text(const char *a, u32 an, const char *b, u32 bn, int casesens)
{
  u32 i = 0, j = 0;
  int tie = 0;
  while (i < an && j < bn) {
    int ua, ub, ea, eb;
    u32 ca = utf8_get(a + i, an - i, &ua), cb = utf8_get(b + j, bn - j, &ub), fa = fold(ca, &ea), fb = fold(cb, &eb);
    if (fa != fb) return fa < fb ? -1 : 1;
    if (!tie && ea != eb) tie = ea < eb ? -1 : 1;
    if (!tie && casesens && ca != cb) tie = ca < cb ? -1 : 1;     /* capitals first */
    i += (u32)ua; j += (u32)ub;
  }
  if (i < an || j < bn) return i < an ? 1 : -1;
  return tie;
}
static int cmp_items(const SortItem *x, const SortItem *y)
{
  int k;
  for (k = 0; k < so->nkeys; k++) {
    int c = 0;
    if (so->key[k].type == SORT_TEXT) {
      /* empty ones first */
      if (!x->tn[k] || !y->tn[k]) c = (x->tn[k] != 0) - (y->tn[k] != 0);
      else c = cmp_text(x->t[k], x->tn[k], y->t[k], y->tn[k], so->casesens);
    } else {
      if (x->has[k] != y->has[k]) c = x->has[k] - y->has[k];      /* those without a number (date) first */
      else c = x->v[k] < y->v[k] ? -1 : x->v[k] > y->v[k];
    }
    if (c) return so->key[k].desc ? -c : c;
  }
  return 0;
}
/* a stable merge sort of a[0..n) using tmp */
static void msort(SortItem **a, SortItem **tmp, u32 n)
{
  u32 h = n / 2, i, j, k;
  if (n < 2) return;
  msort(a, tmp, h); msort(a + h, tmp, n - h);
  for (i = 0, j = h, k = 0; i < h && j < n; ) tmp[k++] = cmp_items(a[j], a[i]) < 0 ? a[j++] : a[i++];
  while (i < h) tmp[k++] = a[i++];
  while (j < n) tmp[k++] = a[j++];
  memcpy(a, tmp, n * sizeof *a);
}
int doc_sort_text(Doc *d, u32 pa, u32 pb, const SortOpt *o)
{
  SortItem *it;
  SortItem **ord, **tmp;
  Para **nw;
  u32 n, i, first;
  int k, ok = 0;
  Pos where;
  if (pa > pb) { u32 t = pa; pa = pb; pb = t; }
  if (pb >= d->np || !o || o->nkeys < 1 || o->nkeys > 3) return 0;
  for (i = pa; i <= pb; i++) if (d->p[i]->pf.cell.table) return 0;
  first = pa + (o->header ? 1 : 0);
  if (first >= pb) return 0;
  n = pb - first + 1;
  so = o;
  it = (SortItem *)calloc(n, sizeof *it);
  ord = (SortItem **)malloc(n * sizeof *ord);
  tmp = (SortItem **)malloc(n * sizeof *tmp);
  nw = (Para **)calloc(n, sizeof *nw);
  if (!it || !ord || !tmp || !nw) goto done;
  for (i = 0; i < n; i++) {
    u32 tn;
    char *t = plain_text(d->p[first + i], &tn);
    if (!t) goto done;
    it[i].p = d->p[first + i];
    for (k = 0; k < o->nkeys; k++) {
      u32 a, len;
      field_of(t, tn, o->key[k].field, o->sep ? o->sep : '\t', &a, &len);
      while (len && t[a] == ' ') { a++; len--; }
      while (len && t[a + len - 1] == ' ') len--;
      if (o->key[k].type == SORT_TEXT) { it[i].t[k] = str_ndup(t + a, len); it[i].tn[k] = it[i].t[k] ? len : 0; }
      else if (o->key[k].type == SORT_NUMBER) it[i].v[k] = sort_number(t + a, len, &it[i].has[k]);
      else { it[i].v[k] = sort_date(t + a, len); it[i].has[k] = it[i].v[k] != 0; }
    }
    free(t);
    ord[i] = &it[i];
  }
  msort(ord, tmp, n);
  for (i = 0; i < n; i++) if (!(nw[i] = para_copy(ord[i]->p))) goto done;
  where.para = first; where.off = 0;
  ok = doc_replace(d, first, n, nw, n, where);
  free(nw); nw = NULL;
done:
  if (nw) { for (i = 0; i < n; i++) para_free(nw[i]); free(nw); }
  if (it) for (i = 0; i < n; i++) for (k = 0; k < 3; k++) free(it[i].t[k]);
  free(it); free(ord); free(tmp);
  return ok;
}

/* ------------------------------------------------------------------ */
/* WP10's special characters in the layout, WP9's enclosed boxes */
int wp10_special(const char *s, u32 n)
{
  u32 i;
  for (i = 0; i + 1 < n; i++) {
    if ((u8)s[i] == 0xC2 && (u8)s[i + 1] == 0xAD) return 1;
    if (i + 2 < n && (u8)s[i] == 0xE2 && (u8)s[i + 1] == 0x80 && (u8)s[i + 2] == 0x91) return 1;
  }
  return 0;
}
u32 wp10_plain(const char *s, u32 n, char *out)
{
  u32 i = 0, k = 0;
  while (i < n) {
    if (i + 1 < n && (u8)s[i] == 0xC2 && (u8)s[i + 1] == 0xAD) { i += 2; continue; }
    if (i + 2 < n && (u8)s[i] == 0xE2 && (u8)s[i + 1] == 0x80 && (u8)s[i + 2] == 0x91) { out[k++] = '-'; i += 3; continue; }
    out[k++] = s[i++];
  }
  return k;
}
i32 wp9_enclosed_w(i32 w, const CharFmt *f)
{
  i32 em = (i32)f->size * 10 * QFINE;
  if (f->fx2 & FX2_ENLARGE) return (w > em * 3 / 2 ? w : em * 3 / 2) + em / 6;
  return (w * 7 / 10 > em ? w * 7 / 10 : em) + em / 6;
}

/* ---- readable pasted colours (WordCraft #8207, crates/engine/src/cmd/paste_contrast.rs's rules) */
#define PC_ANY 180          /* WCAG ratio x 100: under this, unreadable whatever its hue */
#define PC_NEUTRAL 300      /* near-neutral text on the destination's background, from a dark source */
static int pc_dark(u32 rgb) { return acc_contrast(0xFFFFFF, rgb) > acc_contrast(0, rgb); }
static int pc_neutral(u32 c)
{
  int r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), b = (int)(c & 255);
  int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
  return mx - mn <= 48;
}
/* a paragraph's own fill, or its cell's: 1 and *rgb if there is one */
static int pc_fill(const Para *p, u32 *rgb)
{
  if (p->pf.shade & HL_ON) { *rgb = p->pf.shade & 0xFFFFFF; return 1; }
  if (p->pf.cell.table && p->pf.cell.shade != COLOR_AUTO) { *rgb = p->pf.cell.shade & 0xFFFFFF; return 1; }
  return 0;
}
int doc_paste_contrast(const Doc *dst, Pos at, Doc *src)
{
  u32 dbg = dst->pagecolor & HL_ON ? dst->pagecolor & 0xFFFFFF : 0xFFFFFF, i, k, rgb;
  int dark = 0, n = 0;
  if (at.para < dst->np && pc_fill(dst->p[at.para], &rgb)) dbg = rgb;
  for (i = 0; i < src->np && !dark; i++) {
    const Para *p = src->p[i];
    if (pc_fill(p, &rgb) && pc_dark(rgb)) dark = 1;
    for (k = 0; k < p->nr && !dark; k++) {
      if (p->r[k].f.hl & HL_ON && pc_dark(p->r[k].f.hl & 0xFFFFFF)) dark = 1;
      if (p->r[k].f.shade & HL_ON && pc_dark(p->r[k].f.shade & 0xFFFFFF)) dark = 1;
    }
  }
  for (i = 0; i < src->np; i++) {
    Para *p = src->p[i];
    u32 pbg = dbg;
    int psrc = pc_fill(p, &rgb), ch = 0;
    if (psrc) pbg = rgb;
    for (k = 0; k < p->nr; k++) {
      CharFmt *f = &p->r[k].f;
      u32 bg = pbg;
      int fromsrc = psrc;
      if (f->hl & HL_ON) { bg = f->hl & 0xFFFFFF; fromsrc = 1; }
      else if (f->shade & HL_ON) { bg = f->shade & 0xFFFFFF; fromsrc = 1; }
      if (f->color != COLOR_AUTO) {
        int r = acc_contrast(f->color & 0xFFFFFF, bg);
        if (r < PC_ANY || (dark && !fromsrc && pc_neutral(f->color & 0xFFFFFF) && r < PC_NEUTRAL)) { f->color = COLOR_AUTO; f->thcolor = 0; ch = 1; n++; }
      }
      if (f->ulcolor & HL_ON && acc_contrast(f->ulcolor & 0xFFFFFF, bg) < PC_ANY) { f->ulcolor = 0; ch = 1; }
    }
    if (ch) p->ver++;
  }
  return n;
}

/* Word's binary number format codes (.doc LVLF.nfc, RTF \\levelnfc): 0x00-0x27 in ST_NumberFormat's order,
   then the Korean, Hebrew, Arabic, Hindi, Thai, Vietnamese and Russian ones ([MS-DOC] 2.9.149) */
static const u8 nf_doc[] = {
  NF_DECIMAL, NF_UPPER_ROMAN, NF_LOWER_ROMAN, NF_UPPER_LETTER, NF_LOWER_LETTER, NF_ORDINAL, NF_CARDINAL_TEXT, NF_ORDINAL_TEXT,
  NF_HEX, NF_CHICAGO, NF_IDEOGRAPH_DIGITAL, NF_JAPANESE_COUNTING, NF_AIUEO, NF_IROHA, NF_DECIMAL_FULLWIDTH, NF_DECIMAL_HALFWIDTH,
  NF_JAPANESE_LEGAL, NF_JAPANESE_DIGITAL_TEN_THOUSAND, NF_DECIMAL_ENCLOSED_CIRCLE, NF_DECIMAL_FULLWIDTH2, NF_AIUEO_FULLWIDTH,
  NF_IROHA_FULLWIDTH, NF_DECIMAL_ZERO, NF_BULLET, NF_GANADA, NF_CHOSUNG, NF_DECIMAL_ENCLOSED_FULLSTOP, NF_DECIMAL_ENCLOSED_PAREN,
  NF_DECIMAL_ENCLOSED_CIRCLE_CHINESE, NF_IDEOGRAPH_ENCLOSED_CIRCLE, NF_IDEOGRAPH_TRADITIONAL, NF_IDEOGRAPH_ZODIAC,
  NF_IDEOGRAPH_ZODIAC_TRADITIONAL, NF_TAIWANESE_COUNTING, NF_IDEOGRAPH_LEGAL_TRADITIONAL, NF_TAIWANESE_COUNTING_THOUSAND,
  NF_TAIWANESE_DIGITAL, NF_CHINESE_COUNTING, NF_CHINESE_LEGAL_SIMPLIFIED, NF_CHINESE_COUNTING_THOUSAND,
  /* 0x28 */ NF_DECIMAL, NF_KOREAN_DIGITAL, NF_KOREAN_COUNTING, NF_KOREAN_LEGAL, NF_KOREAN_DIGITAL2, NF_HEBREW1, NF_ARABIC_ALPHA,
  NF_HEBREW2, NF_ARABIC_ABJAD, NF_HINDI_VOWELS, NF_HINDI_CONSONANTS, NF_HINDI_NUMBERS, NF_HINDI_COUNTING, NF_THAI_LETTERS,
  NF_THAI_NUMBERS, NF_THAI_COUNTING, NF_VIETNAMESE_COUNTING, NF_NUMBER_IN_DASH, NF_RUSSIAN_LOWER, NF_RUSSIAN_UPPER };
int nf_from_doc(int nfc)
{
  if (nfc == 255) return NF_NONE;
  return nfc >= 0 && nfc < (int)sizeof nf_doc ? nf_doc[nfc] : NF_DECIMAL;
}
int nf_to_doc(int fmt)
{
  int i;
  if (fmt == NF_NONE) return 255;
  for (i = 0; i < (int)sizeof nf_doc; i++) if (nf_doc[i] == fmt && (i != 0x28)) return i;
  return 0;
}

/* OpenDocument's names for the formats LibreOffice also writes (style:num-format); NULL for others */
static const struct { u8 fmt; const char *odf; } nf_odf_tab[] = {
  { NF_DECIMAL_ENCLOSED_CIRCLE, "\342\221\240, \342\221\241, \342\221\242, ..." },
  { NF_IDEOGRAPH_DIGITAL, "\344\270\200, \344\272\214, \344\270\211, ..." },
  { NF_AIUEO_FULLWIDTH, "\343\202\242, \343\202\244, \343\202\246, ..." },
  { NF_AIUEO, "\357\275\261, \357\275\262, \357\275\263, ..." },
  { NF_IROHA_FULLWIDTH, "\343\202\244, \343\203\255, \343\203\217, ..." },
  { NF_IROHA, "\357\275\262, \357\276\233, \357\276\212, ..." },
  { NF_GANADA, "\352\260\200, \353\202\230, \353\213\244, ..." },
  { NF_CHOSUNG, "\343\204\261, \343\204\264, \343\204\267, ..." },
  { NF_HEBREW2, "\327\220, \327\221, \327\222, ..." },
  { NF_ARABIC_ALPHA, "\330\243, \330\250, \330\252, ..." },
  { NF_DECIMAL_FULLWIDTH, "\357\274\221, \357\274\222, \357\274\223, ..." },
  { NF_THAI_LETTERS, "\340\270\201, \340\270\202, \340\270\204, ..." },
  { NF_HINDI_CONSONANTS, "\340\244\225, \340\244\226, \340\244\227, ..." },
  { NF_RUSSIAN_UPPER, "\320\220, \320\221, .., \320\220\320\260, \320\220\320\261, ... (ru)" },
  { NF_RUSSIAN_LOWER, "\320\260, \320\261, .., \320\260\320\260, \320\260\320\261, ... (ru)" },
};
const char *nf_odf(int fmt)
{
  int i;
  for (i = 0; i < (int)(sizeof nf_odf_tab / sizeof nf_odf_tab[0]); i++) if (nf_odf_tab[i].fmt == fmt) return nf_odf_tab[i].odf;
  return NULL;
}
int nf_from_odf(const char *f)
{
  int i;
  for (i = 0; i < (int)(sizeof nf_odf_tab / sizeof nf_odf_tab[0]); i++) if (!strcmp(nf_odf_tab[i].odf, f)) return nf_odf_tab[i].fmt;
  return -1;
}
