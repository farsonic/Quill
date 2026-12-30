/*
 * clipfmt.h - (parity 2026-12-30) what other programs put on the Amiga's clipboard, made something
 * Quill can paste with its formatting: WordCraft takes RTF and HTML from the system clipboard; on the
 * Amiga such text arrives as an FTXT clip's characters (a browser's or editor's "copy source", a
 * Windows CF_HTML block passed over by a clipboard sharer), so the text is looked at, and RTF or HTML
 * read as a document whose whole text is the fragment pasted. Pictures arrive as an ILBM clip (or a
 * PNG/JPEG/GIF/BMP one); clip_picture says whether bytes are one Quill can put in.
 */
#ifndef QUILL_CLIPFMT_H
#define QUILL_CLIPFMT_H
#include "doc.h"

/* the clipboard's text (n bytes, Latin-1 or UTF-8 as the writer gave it): RTF ({\rtf...) or HTML
   (<html>, <!DOCTYPE html>, a CF_HTML header, or a fragment that starts with a tag Quill knows)
   read into a Fragment for doc_paste; NULL when it is plain text (or can't be read) */
Fragment *clip_formatted(const char *t, long n);
/* which kind clip_formatted would take it for: 0 plain, 1 RTF, 2 HTML */
int  clip_kind(const char *t, long n);
/* the bytes are a picture doc_add_image takes (PNG, JPEG, GIF, BMP, IFF ILBM, WebP) */
int  clip_picture(const u8 *d, u32 n);

#endif
