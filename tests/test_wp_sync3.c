/* test_wp_sync3.c - the WordCraft review after 402187ea (commits up to 1e855383, 2026-12-30): #8207,
   text pasted from another program made readable where it lands (core/charfx.c
   doc_paste_contrast, used by Paste Special's RTF and HTML). coretest.c's main() calls
   test_wp_sync3() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/docx.h"
#include "../core/charfx.h"

static Doc *html_doc(const char *path, const char *html)
{
  char err[100];
  unsigned lost = 0;
  if (!file_write(path, html, strlen(html))) return NULL;
  return doc_load_file(path, &lost, err, sizeof err);
}
static u32 color_of(Doc *d, const char *word)
{
  u32 i;
  for (i = 0; i < d->np; i++) {
    const char *at = strstr(d->p[i]->t, word);
    if (at) return para_fmt_at(d->p[i], (u32)(at - d->p[i]->t))->color;
  }
  return 1;
}
static void paste_contrast(void)
{
  Doc *dst = doc_new(), *src;
  Pos at = { 0, 0 };
  int n;
  /* dark-mode text: light grey on a dark page, a dark block, a saturated accent, a readable grey */
  src = html_doc("/tmp/quill_sync3a.html", "<html><body>"
                 "<p><span style=\"color:#FFFFFF\">white</span> <span style=\"color:#B4B4B4\">muted</span> "
                 "<span style=\"color:#FFA500\">orange</span> <span style=\"color:#58A6FF\">blue</span> "
                 "<span style=\"color:#999999\">grey</span> <span style=\"color:#FF0000\">red</span></p>"
                 "<p style=\"background-color:#1E1E1E\"><span style=\"color:#D4D4D4\">ondark</span></p>"
                 "</body></html>");
  ok("paste contrast: the HTML read", dst && src && src->np >= 2);
  if (!dst || !src) { doc_free(dst); doc_free(src); return; }
  n = doc_paste_contrast(dst, at, src);
  ok("paste contrast: white on white goes automatic", color_of(src, "white") == COLOR_AUTO);
  ok("paste contrast: a muted grey from a dark source goes automatic", color_of(src, "muted") == COLOR_AUTO);
  ok("paste contrast: saturated accents stay", color_of(src, "orange") == 0xFFA500 && color_of(src, "blue") == 0x58A6FF && color_of(src, "red") == 0xFF0000);
  ok("paste contrast: light grey on its own dark fill stays", color_of(src, "ondark") == 0xD4D4D4);
  ok("paste contrast: how many", n == 3);
  ok("paste contrast: with a dark source, a mid grey on white goes too", color_of(src, "grey") == COLOR_AUTO);
  doc_free(src);
  /* without a dark source, mid greys are someone's choice */
  src = html_doc("/tmp/quill_sync3b.html", "<html><body><p><span style=\"color:#999999\">grey</span> <span style=\"color:#ECECEC\">pale</span></p></body></html>");
  if (src) {
    doc_paste_contrast(dst, at, src);
    ok("paste contrast: no dark source: a grey stays, a pale one goes", color_of(src, "grey") == 0x999999 && color_of(src, "pale") == COLOR_AUTO);
    doc_free(src);
  }
  /* black text pasted into a dark shaded paragraph */
  src = html_doc("/tmp/quill_sync3c.html", "<html><body><p><span style=\"color:#000000\">black</span> <span style=\"color:#FFFF00\">yellow</span></p></body></html>");
  if (src) {
    dst->p[0]->pf.shade = HL_ON | 0x202020;
    doc_paste_contrast(dst, at, src);
    ok("paste contrast: black onto a dark paragraph goes automatic, yellow stays", color_of(src, "black") == COLOR_AUTO && color_of(src, "yellow") == 0xFFFF00);
    doc_free(src);
  }
  doc_free(dst);
}

void test_wp_sync3(void)
{
  paste_contrast();
}
