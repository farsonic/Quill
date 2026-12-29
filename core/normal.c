/*
 * normal.c - the Normal template and Set As Default (see normal.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "normal.h"
#include "docx.h"
#include "blocks.h"
#include "pages.h"
#include "intl.h"

Doc *normal_read(const char *path)
{
  unsigned lost = 0;
  char err[160];
  Doc *t = path && path[0] ? doc_load_file(path, &lost, err, sizeof err) : NULL;
  if (!t) return NULL;
  if (!t->np || !t->nstyles || doc_style(t, "Normal") < 0) { doc_free(t); return NULL; }
  /* a document now: untitled, unchanged, not attached to the file it came from */
  t->tplkind = TK_DOC;
  free(t->attached); t->attached = NULL;
  doc_clear_undo(t);
  t->dirty = 0;
  return t;
}

Doc *normal_edit(const char *path)
{
  Doc *t = normal_read(path);
  return t ? t : doc_new();
}

int normal_write(Doc *t, const char *path)
{
  char tmp[300];
  if (!t || !path || strlen(path) + 5 > sizeof tmp) return 0;
  sprintf(tmp, "%s.new", path);
  if (!template_save(t, tmp, TK_DOTX)) { remove(tmp); return 0; }
  /* (AmigaOS's Rename doesn't replace a file: the old one goes first) */
  remove(path);
  if (rename(tmp, path) != 0) return 0;
  return 1;
}

int normal_reset(const char *path)
{
  FILE *f;
  if (!path || !path[0]) return 0;
  if (!(f = fopen(path, "rb"))) return 1;
  fclose(f);
  return remove(path) == 0;
}

/* ---- Set As Default */
struct DefEdit { CharFmt cf; unsigned cmask; ParaFmt pf; unsigned pmask; };
static void def_edit(Doc *d, void *arg)
{
  const struct DefEdit *e = (const struct DefEdit *)arg;
  int k = doc_style(d, "Normal");
  Style *n = k >= 0 ? &d->styles[k] : NULL;
  if (e->cmask) {
    cf_apply(&d->defcf, e->cmask, &e->cf);
    if (n) { cf_apply(&n->ocf, e->cmask, &e->cf); n->cmask |= e->cmask; }
  }
  if (e->pmask) {
    pf_apply(&d->defpf, e->pmask, &e->pf);
    if (n) { pf_apply(&n->opf, e->pmask, &e->pf); n->pmask |= e->pmask & PM_STYLED; }
  }
}

int doc_default_char(Doc *d, const CharFmt *cf, unsigned mask, const Doc *from)
{
  struct DefEdit e;
  memset(&e, 0, sizeof e);
  e.cf = *cf;
  e.cmask = mask & CM_LOOK;
  if (from && from != d) {
    /* another document's: its fonts by name; what refers to its own tables stays behind */
    e.cmask &= ~(unsigned)(CM_RX | CM_CS | CM_EA);
    if (e.cmask & CM_FONT) {
      if (cf->font < from->nfonts) e.cf.font = (u8)doc_font(d, from->fonts[cf->font]);
      else e.cmask &= ~(unsigned)CM_FONT;
      e.cf.thfont = 0;
    }
    if (e.cmask & CM_COLOR) e.cf.thcolor = 0;
  }
  if (!e.cmask) return 0;
  return doc_restyle(d, def_edit, &e);
}

int doc_default_para(Doc *d, const ParaFmt *pf, unsigned mask)
{
  struct DefEdit e;
  memset(&e, 0, sizeof e);
  e.pf = *pf;
  e.pmask = mask & PM_STYLED & ~(unsigned)(PM_LIST | PM_CELL | PM_SECT | PM_DROP);
  if (!e.pmask) return 0;
  return doc_restyle(d, def_edit, &e);
}

void doc_default_page(Doc *d, const PageSetup *pg, int multi, int gutterattop)
{
  int i;
  d->page = *pg;
  for (i = 0; i < d->nsects; i++) if (d->sects[i].haspage) d->sects[i].page = *pg;
  pages_set_multi(d, multi);
  d->gutterattop = (u8)(gutterattop && multi != MP_MIRROR && multi != MP_BOOKFOLD);
  d->dirty = 1;
}
