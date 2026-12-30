/*
 * embfont.h - (parity 2026-12-30) fonts embedded in a .docx (word/fontTable.xml's w:embedRegular,
 * w:embedBold, w:embedItalic, w:embedBoldItalic, each naming an obfuscated font part, .odttf, and
 * the key it was obfuscated with, w:fontKey). Read into Doc.efonts as plain TrueType, written back
 * (obfuscated again) with the document, and given to the layout and the renderers through
 * embfont_install, which writes each to a drawer (T: on the Amiga) and adds it to a FontSet when the
 * set has no face of that family and style. ECMA-376 Part 1, 17.8.1: the first 32 bytes of the
 * font are XORed with the key's 16 bytes, taken from the GUID's last byte to its first.
 */
#ifndef QUILL_EMBFONT_H
#define QUILL_EMBFONT_H

#include "doc.h"
#include "fonts.h"

typedef struct EmbFont {
  char family[48];
  u8 bold, italic;
  u8 *data; size_t len;     /* the TrueType (or OpenType) file, not obfuscated */
} EmbFont;

/* the 16-byte key a w:fontKey ("{GUID}") stands for; 0 if it isn't one */
int  embfont_key(const char *guid, u8 key[16]);
/* data's first 32 bytes XORed with the key (obfuscating and undoing it are the same) */
void embfont_xor(u8 *data, size_t len, const u8 key[16]);
/* word/fontTable.xml (xml, n bytes) read: kept as written (d->fonttable, for its other fonts' entries:
   panose, alternate names, charsets), each embedded font's part found through its relationship id by
   part(id, &len, ctx) (malloc'd bytes, NULL if missing) and kept in d->efonts. Returns how many */
int  embfont_read(Doc *d, const char *xml, size_t n, u8 *(*part)(const char *relid, size_t *len, void *ctx), void *ctx);
/* the fonts a save writes: word/fontTable.xml (into xml: the file's entries for the fonts not embedded,
   then the embedded ones) and, per font, its .odttf's bytes,
   obfuscated, by out(name, data, len, relid, ctx) ("fonts/font1.odttf", "rIdFont1"); the
   relationships are the caller's. 0 if out of memory */
int  embfont_write(const Doc *d, Buf *xml, int (*out)(const char *name, const u8 *data, size_t len, const char *relid, void *ctx), void *ctx);
/* d's embedded fonts written as files into dir (an Amiga drawer "T:" or a host one) and added to fs
   where fs has no face of the same family, boldness and slant. Returns how many were added */
int  embfont_install(FontSet *fs, const Doc *d, const char *dir);
void embfont_free(Doc *d);

#endif
