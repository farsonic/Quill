/*
 * region.c - see region.h. The tables are CLDR's facts as WordCraft's crates/geom/src/region.rs lists
 * them (MIT OR Apache-2.0); written here afresh.
 */
#include <stdio.h>
#include <string.h>
#include "region.h"

const char *const region_tags[] = { "en-US", "en-CA", "en-GB", "en-AU", "en-IN", "es-MX", "es-ES", "pt-BR", "fr-FR", "de-DE", "it-IT",
                                    "pl-PL", "ru-RU", "ja-JP", "zh-CN", "ko-KR", NULL };
Region doc_region = { "en", "US", 1, 1, '.' };
int doc_region_set;

static int in(const char *list, const char *s) {
  size_t n = strlen(s);
  const char *p = list;
  if (!n) return 0;
  while ((p = strstr(p, s))) { if ((p == list || p[-1] == ' ') && (p[n] == ' ' || !p[n])) return 1; p++; }
  return 0;
}
static int alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
void region_from_tag(const char *tag, Region *r)
{
  static const char letter[] = "BZ CA CL CO CR GT MX NI PA PH PR SV US VE", inches[] = "LR MM US";
  static const char comma_lang[] = "af az be bg bs ca cs da de el es et eu fi fo fr gl hr hu hy id is it ka kk ky lb lt lv mk nb nl nn no pl pt ro ru sk sl sq sr sv tr uk uz vi";
  static const char comma_terr[] = "AR AT BE BG BO BR CL CO CZ DE DK EC EE ES FI FR GR HR HU ID IS IT LT LU LV NL NO PL PT PY RO RS RU SE SI SK TR UA UY VE VN ZA";
  char buf[64];
  const char *p;
  size_t i, n = 0;
  memset(r, 0, sizeof *r);
  strcpy(r->lang, "en"); strcpy(r->terr, "US");
  if (tag) { while (tag[n] && tag[n] != '.' && tag[n] != '@' && n < sizeof buf - 1) { buf[n] = tag[n]; n++; } }
  buf[n] = 0;
  for (i = 0; buf[i] && alpha(buf[i]); i++) ;
  if ((i == 2 || i == 3) && (!buf[i] || buf[i] == '-' || buf[i] == '_') && strcmp(buf, "C")) {
    size_t k;
    for (k = 0; k < i; k++) r->lang[k] = (char)(buf[k] | 0x20);
    r->lang[i] = 0;
    r->terr[0] = 0;
    p = buf + i;
    while (*p == '-' || *p == '_') {
      size_t l;
      p++;
      for (l = 0; p[l] && p[l] != '-' && p[l] != '_'; l++) ;
      if (l == 1) break;                               /* (extensions: no territory after them) */
      if (l == 2 && alpha(p[0]) && alpha(p[1])) { r->terr[0] = (char)(p[0] & ~0x20); r->terr[1] = (char)(p[1] & ~0x20); r->terr[2] = 0; break; }
      if (l == 3 && p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9') { memcpy(r->terr, p, 3); r->terr[3] = 0; break; }
      p += l;
    }
    if (!r->terr[0] && !strcmp(r->lang, "en")) strcpy(r->terr, "US");
  }
  r->letter = (u8)in(letter, r->terr);
  r->inches = (u8)in(inches, r->terr);
  r->dec = '.';
  if (in(comma_lang, r->lang)) {
    int point = (!strcmp(r->lang, "de") && in("CH LI", r->terr)) || (!strcmp(r->lang, "it") && in("CH", r->terr)) ||
                (!strcmp(r->lang, "es") && in("CU DO GT HN MX NI PA PE PR SV US 419", r->terr));
    r->dec = point ? '.' : ',';
  } else if (!strcmp(r->lang, "en") && in(comma_terr, r->terr)) r->dec = ',';
}
void region_use(const char *tag)
{
  doc_region_set = tag && *tag;
  region_from_tag(doc_region_set ? tag : "en-US", &doc_region);
}
void region_num(const Region *r, long v, int places, char *out, size_t cap)
{
  long div = places == 1 ? 10 : places == 2 ? 100 : 1;
  int neg = v < 0;
  if (neg) v = -v;
  if (places <= 0) snprintf(out, cap, "%s%ld", neg ? "-" : "", v);
  else snprintf(out, cap, places == 1 ? "%s%ld%c%01ld" : "%s%ld%c%02ld", neg ? "-" : "", v / div, r ? r->dec : '.', v % div);
}
