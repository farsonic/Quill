/*
 * setkeep.h - (parity 2026-12-30) word/settings.xml's elements Quill neither reads nor writes
 * (proof state, drawing grid, character spacing, theme font languages, colour scheme mapping, document
 * variables, revision ids, decimal symbol ...), kept as written and put back where CT_Settings's
 * sequence places them among Quill's own settings when the document is saved.
 */
#ifndef QUILL_SETKEEP_H
#define QUILL_SETKEEP_H

#include "util.h"

/* the element's place in CT_Settings's sequence (local name), -1 if it isn't a setting */
int  setkeep_order(const char *name);
/* whether a top-level setting of this name is one kept as written (one Quill doesn't model) */
int  setkeep_keeps(const char *name);
/* whether an element as written (raw, n bytes) uses only the prefixes Quill's settings.xml declares
   (w, o, v, w10, r, m, sl): one with others is left out rather than written unbound */
int  setkeep_prefixes_ok(const char *raw, size_t n);
/* settings (Quill's own word/settings.xml, whole) with kept (the kept elements one after another, as
   written) put in at their places; 0 if out of memory (settings as it was) */
int  setkeep_merge(Buf *settings, const char *kept);

#endif
