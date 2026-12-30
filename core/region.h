/*
 * region.h - (parity 2026-12-30) the region (File > Options > Advanced > Region): the paper a new
 * document starts on, the unit lengths are shown in and the decimal mark, from a locale tag such as
 * "pl-PL" or "en_GB.UTF-8", by the same rules as WordCraft's (CLDR's facts: Letter territories, inch
 * territories, decimal-comma languages and territories).
 */
#ifndef QUILL_REGION_H
#define QUILL_REGION_H
#include "util.h"

typedef struct {
  char lang[4], terr[4];    /* "pl", "PL"; terr "" when the tag names none */
  u8 letter;                /* new documents on US Letter (else A4) */
  u8 inches;                /* lengths in inches (else centimetres) */
  char dec;                 /* the decimal mark: '.' or ',' */
} Region;
void region_from_tag(const char *tag, Region *r);    /* empty, junk, C, POSIX: en-US */
/* the regions offered in the Options (NULL ended) */
extern const char *const region_tags[];
/* the region in effect (the Options' choice, else the system's; en-US until set), and whether one
   was set at all (doc_new then starts on its paper; else A4 as always) */
extern Region doc_region;
extern int doc_region_set;
void region_use(const char *tag);                    /* NULL or "": none set */
/* a number of hundredths written with the region's decimal mark: 254 -> "2.54" or "2,54" */
void region_num(const Region *r, long hundredths, int places, char *out, size_t cap);
#endif
