/*
 * quillconv - Quill's converter for the Shell of a PC (Linux, macOS, or anywhere a C compiler is):
 * reads a document in any format Quill reads and writes it in the format the output's name ends in,
 * with the same core code as Quill on the Amiga. A PDF (or page pictures, .png/.iff) is laid out
 * with the TrueType fonts in FONTDIR first, as Export PDF does.
 *
 *   quillconv [options] FONTDIR IN OUT
 *     -from N -to N      pages of a PDF or of page pictures (from 1)
 *     -dpi N             page pictures' resolution (150)
 *     -title TEXT, -author TEXT, -subject TEXT   set in the document's properties first
 *     -q                 quiet: nothing printed unless it fails
 *
 * Exit status 0 when written, 5 when something was left out on reading (said on the standard error),
 * 10 when it couldn't be read or written. Build (from the repository's root):
 *   cc -std=c99 -O2 core/[a-z]*.c tools/quillconv.c -o quillconv   (every core/ file)
 * build.sh builds and tries it beside the native tests.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../core/docx.h"
#include "../core/layout.h"
#include "../core/pdf.h"
#include "../core/info.h"

static int ends(const char *s, const char *e)
{
  size_t n = strlen(s), k = strlen(e), i;
  if (n < k) return 0;
  for (i = 0; i < k; i++) { char c = s[n - k + i]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); if (c != e[i]) return 0; }
  return 1;
}
static int usage(void)
{
  fprintf(stderr, "usage: quillconv [-from N] [-to N] [-dpi N] [-title T] [-author A] [-subject S] [-q] FONTDIR IN OUT\n"
                  "OUT's ending picks the format: .docx .odt .rtf .html .md .txt .pdf .png .iff ... (as Quill's Save As)\n");
  return 10;
}
int main(int argc, char **argv)
{
  const char *fontdir = NULL, *in = NULL, *out = NULL, *title = NULL, *author = NULL, *subject = NULL;
  long from = 0, to = 0, dpi = 150;
  int quiet = 0, i, rc = 0, npos = 0;
  char err[300];
  unsigned lost = 0;
  Doc *d;
  for (i = 1; i < argc; i++) {
    const char *a = argv[i];
    if (!strcmp(a, "-from") && i + 1 < argc) from = atol(argv[++i]);
    else if (!strcmp(a, "-to") && i + 1 < argc) to = atol(argv[++i]);
    else if (!strcmp(a, "-dpi") && i + 1 < argc) dpi = atol(argv[++i]);
    else if (!strcmp(a, "-title") && i + 1 < argc) title = argv[++i];
    else if (!strcmp(a, "-author") && i + 1 < argc) author = argv[++i];
    else if (!strcmp(a, "-subject") && i + 1 < argc) subject = argv[++i];
    else if (!strcmp(a, "-q")) quiet = 1;
    else if (a[0] == '-' && a[1]) return usage();
    else if (npos == 0) { fontdir = a; npos++; }
    else if (npos == 1) { in = a; npos++; }
    else if (npos == 2) { out = a; npos++; }
    else return usage();
  }
  if (npos != 3) return usage();
  if (!(d = doc_load_file(in, &lost, err, sizeof err))) { fprintf(stderr, "quillconv: %s\n", err[0] ? err : "can't read it"); return 10; }
  if (lost) { fprintf(stderr, "quillconv: %s: some of it Quill can't keep (lost bits %#x)\n", in, lost); rc = 5; }
  if (title) snprintf(d->title, sizeof d->title, "%s", title);
  if (author) snprintf(d->author, sizeof d->author, "%s", author);
  if (subject) info_set(d, IP_SUBJECT, subject);
  if (ends(out, ".pdf") || ends(out, ".png") || ends(out, ".iff") || ends(out, ".ilbm")) {
    FontSet fs;
    Layout *L;
    PdfOpts o = pdf_options;
    int ok;
    if (!fonts_init(&fs, fontdir)) { fprintf(stderr, "quillconv: no TrueType fonts in %s\n", fontdir); doc_free(d); return 10; }
    if (!(L = lay_new(d, &fs))) { fprintf(stderr, "quillconv: out of memory\n"); fonts_free(&fs); doc_free(d); return 10; }
    lay_update(L);
    if (from > 0) o.first = (u32)from;          /* (PdfOpts counts pages from 1, 0 all) */
    if (to > 0) o.last = (u32)to;
    o.dpi = (u16)(dpi > 0 && dpi <= 1200 ? dpi : 150);
    if (ends(out, ".pdf")) {
      size_t n;
      u8 *pdf = pdf_export_opts(L, &o, &n);
      ok = pdf && file_write(out, pdf, n);
      free(pdf);
    } else {
      o.format = ends(out, ".png") ? PIMG_PNG : PIMG_ILBM;
      ok = page_images_save(L, out, &o) > 0;
    }
    if (ok && !quiet) printf("%s: %lu pages\n", out, (unsigned long)L->npages);
    lay_free(L);
    fonts_free(&fs);
    if (!ok) { fprintf(stderr, "quillconv: can't write %s\n", out); doc_free(d); return 10; }
  } else {
    if (!doc_save_file(d, out)) { fprintf(stderr, "quillconv: can't write %s\n", out); doc_free(d); return 10; }
    if (!quiet) printf("%s: %lu paragraphs\n", out, (unsigned long)d->np);
  }
  doc_free(d);
  return rc;
}
