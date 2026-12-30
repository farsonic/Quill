/*
 * clipfmt.c - (parity 2026-12-30) formatted text and pictures from other programs' clips; see clipfmt.h.
 */
#include <string.h>
#include <stdlib.h>
#include "clipfmt.h"
#include "docx.h"
#include "image.h"

extern const DocFormat fmt_rtf, fmt_html;

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
/* t at i starts with w (lower case), case ignored */
static int starts(const char *t, long n, long i, const char *w)
{
  long k;
  for (k = 0; w[k]; k++) if (i + k >= n || lower((u8)t[i + k]) != w[k]) return 0;
  return 1;
}
int clip_kind(const char *t, long n)
{
  static const char *const tags[] = { "<html", "<!doctype html", "<body", "<meta", "<p>", "<p ", "<h1", "<h2", "<h3",
    "<table", "<ul", "<ol", "<div", "<span", "<b>", "<i>", "<strong", "<em>", "<!--startfragment", "<style", "<head" };
  long i = 0;
  size_t k;
  if (!t || n <= 0) return 0;
  if (n >= 3 && (u8)t[0] == 0xEF && (u8)t[1] == 0xBB && (u8)t[2] == 0xBF) i = 3;      /* a UTF-8 byte order mark */
  while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) i++;
  if (starts(t, n, i, "{\\rtf")) return 1;
  if (starts(t, n, i, "version:") && n - i > 40) {
    /* Windows' CF_HTML: "Version:0.9" and StartHTML/EndHTML offsets before the page */
    long j;
    for (j = i; j + 10 < n && j < i + 400; j++) if (starts(t, n, j, "starthtml:")) return 2;
  }
  if (i < n && t[i] == '<') {
    for (k = 0; k < sizeof tags / sizeof *tags; k++) if (starts(t, n, i, tags[k])) {
      /* and a closing tag somewhere: "<b> is bold" typed as text stays text */
      long j;
      for (j = i + 1; j + 1 < n; j++) if (t[j] == '<' && t[j + 1] == '/') return 2;
      return 0;
    }
  }
  return 0;
}
Fragment *clip_formatted(const char *t, long n)
{
  int kind = clip_kind(t, n);
  const DocFormat *f = kind == 1 ? &fmt_rtf : kind == 2 ? &fmt_html : NULL;
  unsigned lost = 0;
  char err[120];
  Doc *d;
  Fragment *fr = NULL;
  long i = 0;
  if (!f || !f->load) return NULL;
  if (kind == 2) {
    /* CF_HTML: the page starts where StartHTML says (or at the first '<') */
    while (i < n && t[i] != '<') i++;
  }
  if (!(d = f->load((const u8 *)t + i, (size_t)(n - i), &lost, err, sizeof err))) return NULL;
  if (d->np) {
    Pos a, b;
    a.para = 0; a.off = 0;
    b.para = d->np - 1; b.off = d->p[b.para]->len;
    /* a last empty paragraph (the page's end) isn't pasted as a paragraph break */
    while (b.para > 0 && !d->p[b.para]->len) { b.para--; b.off = d->p[b.para]->len; }
    if (b.para || b.off) fr = doc_fragment(d, a, b);
  }
  doc_free(d);
  return fr;
}
int clip_picture(const u8 *d, u32 n)
{
  u32 w, h;
  return d && n >= 8 && img_info(d, n, &w, &h) != IMG_NONE;
}
