/* oleobj.c - see oleobj.h (parity 2026-12-30) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "oleobj.h"
#include "keep.h"
#include "cfb.h"

/* an attribute of the o:OLEObject element */
static void attr_of(const char *e, const char *name, char *out, size_t cap)
{
  const char *p = e;
  size_t nl = strlen(name), k = 0;
  out[0] = 0;
  if (!e) return;
  while ((p = strstr(p, name))) {
    if (p > e && (p[-1] == ' ' || p[-1] == '\n' || p[-1] == '\t') && p[nl] == '=' && (p[nl + 1] == '"' || p[nl + 1] == '\'')) {
      char q = p[nl + 1];
      p += nl + 2;
      while (*p && *p != q && k + 1 < cap) out[k++] = *p++;
      out[k] = 0;
      return;
    }
    p += nl;
  }
}
void ole_progid(const Image *im, char *out, size_t cap) { attr_of(im ? im->ole : NULL, "ProgID", out, cap); }
/* the last part of a path (either kind of slash) */
static const char *base_of(const char *p)
{
  const char *b = p;
  for (; *p; p++) if (*p == '/' || *p == '\\' || *p == ':') b = p + 1;
  return b;
}
/* a name safe for a file: no folder parts, no characters AmigaDOS or others refuse */
static void clean_name(const char *in, char *out, size_t cap)
{
  size_t k = 0;
  for (in = base_of(in); *in && k + 1 < cap; in++) out[k++] = (*in == '"' || *in == '*' || *in == '?' || *in == '#' || *in == '<' || *in == '>' || *in == '|' || (u8)*in < 32) ? '_' : *in;
  out[k] = 0;
}
u8 *ole_file(const Doc *d, const Image *im, char *name, size_t cap, size_t *len)
{
  char rid[64];
  int i;
  const KeptPart *kp = NULL;
  u8 *out = NULL;
  *len = 0;
  if (cap) name[0] = 0;
  if (!d || !im || !im->ole) return NULL;
  attr_of(im->ole, "r:id", rid, sizeof rid);
  for (i = 0; i < d->nkept && rid[0]; i++)
    if (d->kept[i].relid && !strcmp(d->kept[i].relid, rid) && d->kept[i].owner && !strcmp(d->kept[i].owner, "word/document.xml")) { kp = &d->kept[i]; break; }
  if (!kp || !kp->data) return NULL;
  if (cfb_is(kp->data, kp->len)) {
    Cfb c;
    if (cfb_open(&c, kp->data, kp->len)) {
      size_t n = 0;
      u8 *s;
      if ((s = cfb_read_path(&c, "\001Ole10Native", &n)) && n >= 6) {
        /* a packaged file: size, a word, its label, its path, two words, the temporary path's length and
           the path, the data's size and the data */
        u32 at = 6, sz;
        const char *label = (const char *)s + at, *path;
        int named;
        while (at < n && s[at]) at++;
        at++;
        path = (const char *)s + (at < n ? at : n - 1);
        while (at < n && s[at]) at++;
        named = at < n;                          /* (both names end inside the stream) */
        at += 1 + 4;
        if (at + 4 <= n) {
          u32 tl = (u32)s[at] | (u32)s[at + 1] << 8 | (u32)s[at + 2] << 16 | (u32)s[at + 3] << 24;
          at += 4;
          if (tl <= n - at) {
            at += tl;
            if (at + 4 <= n) {
              sz = (u32)s[at] | (u32)s[at + 1] << 8 | (u32)s[at + 2] << 16 | (u32)s[at + 3] << 24;
              at += 4;
              if (sz <= n - at && (out = (u8 *)malloc(sz ? sz : 1))) {
                memcpy(out, s + at, sz); *len = sz;
                if (named) clean_name(label[0] ? label : path, name, cap);
              }
            }
          }
        }
        if (!out && (out = (u8 *)malloc(n))) {
          /* not a packaged file (an equation's, a sound's): the stream as it is */
          memcpy(out, s, n); *len = n;
        }
      }
      free(s);
      if (!out && (s = cfb_read_path(&c, "Package", &n))) {
        /* an Office 2007 document inside: named by what the object is */
        char pid[64];
        ole_progid(im, pid, sizeof pid);
        out = s; *len = n;
        snprintf(name, cap, "Embedded.%s", !(n > 2 && s[0] == 'P' && s[1] == 'K') ? "bin" : !strncmp(pid, "Excel.", 6) ? "xlsx" : !strncmp(pid, "Word.", 5) ? "docx" :
                 !strncmp(pid, "PowerPoint.", 11) ? "pptx" : "zip");
      }
      cfb_close(&c);
    }
  }
  if (!out && (out = (u8 *)malloc(kp->len ? kp->len : 1))) { memcpy(out, kp->data, kp->len); *len = kp->len; }
  if (out && cap && !name[0]) clean_name(kp->name, name, cap);
  if (out && cap && !name[0]) snprintf(name, cap, "Embedded.bin");
  return out;
}
