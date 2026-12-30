/* mkcmddoc.c - makes tests/amiga/commands.docx, the document tests/amiga/runall.py has Quill run every
   command on: tests/data/word.docx (headings, lists, a table) with a picture, a shape, a comment, a
   footnote and a tracked insertion added, so that each tab's commands find something to work on.
   Built with the core: cc -std=c99 -Icore tests/amiga/mkcmddoc.c core/[a-z]*.c -o mkcmddoc -lm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "docx.h"
#include "edit.h"
#include "image.h"

static u8 *slurp(const char *path, long *n)
{
  FILE *f = fopen(path, "rb");
  u8 *b;
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f);
  b = (u8 *)malloc((size_t)*n);
  if (b && fread(b, 1, (size_t)*n, f) != (size_t)*n) { free(b); b = NULL; }
  fclose(f);
  return b;
}
int main(int argc, char **argv)
{
  long n, pn;
  u8 *b = slurp("tests/data/word.docx", &n), *png = slurp("tests/data/disc.png", &pn), *out;
  unsigned lost = 0;
  char err[200], t[8];
  Doc *d;
  Ed e;
  Pos end;
  int k;
  size_t len;
  FILE *f;
  if (!b || !png || !(d = docx_load(b, (size_t)n, &lost, err, sizeof err))) { fprintf(stderr, "mkcmddoc: run from the repository root\n"); return 1; }
  memset(&e, 0, sizeof e);
  e.doc = d;
  end = doc_end_pos(d);
  e.caret = e.anchor = end;
  ed_command(&e, CMD_TEXT, (long)(size_t)"\nA paragraph with a picture: ");
  k = doc_add_image(d, png, (u32)pn, 1440, 1440);
  if (k >= 0) { pic_utf8(t, k); ed_insert_text(&e, t, 4); }
  ed_command(&e, CMD_TEXT, (long)(size_t)"\nA paragraph with a shape.");
  e.anchor = e.caret;
  ed_command(&e, CMD_SHAPE, SH_RECT);
  e.caret = e.anchor = doc_end_pos(d);
  ed_command(&e, CMD_TEXT, (long)(size_t)"\nA commented word and a tracked insertion: ");
  {
    Pos a = e.caret;
    a.off -= 12;
    doc_comment(d, a, e.caret, "A comment for the tests.", "Quill", "Q", "2026-12-30T12:00:00Z");
  }
  e.track = 1; e.author = "Quill"; e.date = "2026-12-30T12:00:00Z";
  ed_command(&e, CMD_TEXT, (long)(size_t)"inserted");
  e.track = 0;
  doc_clear_undo(d);
  out = docx_save(d, &len);
  if (!out || !(f = fopen(argc > 1 ? argv[1] : "tests/amiga/commands.docx", "wb"))) return 1;
  fwrite(out, 1, len, f);
  fclose(f);
  printf("mkcmddoc: %lu paragraphs, %d objects, %d comments\n", (unsigned long)d->np, d->nimages, d->ncomments);
  return 0;
}
