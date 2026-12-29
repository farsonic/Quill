/*
 * normal.h - the Normal template (WordCraft #4237): the formatting new blank documents start from,
 * which Set As Default changes and Reset Default Formatting takes away.
 *
 * Like WordCraft (and Word's Normal.dotm) it is a template file, read and written with Quill's own
 * .docx code: PROGDIR:Normal.dotx on the Amiga (the front end names the file). A new blank document
 * is the template read again, made untitled and unchanged; without the file, or with one that can't
 * be read, it is Quill's built-in document (doc_new). What it can hold is what a document can:
 * styles, the document's defaults (docDefaults), the page setup, the theme, lists.
 *
 * Set As Default goes to "this document only" (doc_default_char, doc_default_para: one undo step,
 * the defaults under every style and the Normal style changed together, as WordCraft's
 * format.setDefault and para.setDefault do), or to the template as well: normal_edit reads it (or
 * starts from the built-in formatting), the same calls change it, normal_write saves it. The page
 * setup and a style (Modify Style's "New documents based on this template") only go to the template
 * (doc_default_page, blocks.h's doc_copy_styles). The text language isn't kept there: Proofing
 * Language's Set As Default keeps that (WP31).
 */
#ifndef QUILL_NORMAL_H
#define QUILL_NORMAL_H

#include "doc.h"

/* the template at path as a new blank document (untitled, unchanged, nothing to undo, not a
   template any more); NULL when there is none or it can't be read: use doc_new() */
Doc *normal_read(const char *path);
/* the template at path to change: read, else (none, or damaged) the built-in formatting. NULL only
   when out of memory */
Doc *normal_edit(const char *path);
/* t saved as the template at path (written beside it as path".new" first, then put in its place);
   0 if it couldn't be, the old file left as it was */
int  normal_write(Doc *t, const char *path);
/* the template at path deleted: new documents get the built-in formatting again. 1 if it is gone
   (or there was none) */
int  normal_reset(const char *path);

/* the character formatting cf (the CM_ fields in mask, within CM_LOOK) as the default of d: the
   document's defaults and its Normal style both get it, and every style and text that had their look
   follow (doc_restyle: one undo step). from: the document cf belongs to (its fonts are found again by
   name in d; NULL or d: the same one). 0 if nothing could be done */
int  doc_default_char(Doc *d, const CharFmt *cf, unsigned mask, const Doc *from);
/* the same for paragraph formatting (the PM_ groups in mask; a list, the style, cell, section and drop
   cap never) */
int  doc_default_para(Doc *d, const ParaFmt *pf, unsigned mask);
/* the page setup pg (with Page Setup's Multiple pages, MP_ of pages.h, and the gutter at the top) for
   the last section of d and every section of d with a page setup of its own: for a template, whose
   one section new documents take (not undoable) */
void doc_default_page(Doc *d, const PageSetup *pg, int multi, int gutterattop);

#endif
