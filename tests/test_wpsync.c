/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_wpsync.c - the WordCraft sync of 2026-12 (docs/wordcraft-gap.md against WordCraft e862c6a):
 * the layout, format and editing behaviour taken in from WordCraft's changes since 22a73d9, each
 * check naming the WordCraft issue it follows.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testutil.h"
#include "../core/zip.h"
#include "../core/layout.h"

/* a .docx made of a document.xml body (the w: namespace only), read with docx_load */
static Doc *mini(const char *body)
{
  ZipWriter z;
  Buf doc;
  Doc *d = NULL;
  char err[100];
  unsigned lost;
  buf_init(&doc);
  buf_adds(&doc, "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>");
  buf_adds(&doc, body);
  buf_adds(&doc, "</w:body></w:document>");
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc.data, doc.len);
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z);
  buf_free(&doc);
  return d;
}
static u32 para_page(Layout *L, u32 p) { return L->placed[L->pl[p].placed0].page; }
#define PLAIN "<w:p><w:pPr><w:spacing w:after=\"0\"/></w:pPr><w:r><w:t>Line</w:t></w:r></w:p>"

/* the most plain lines before a closing paragraph (with extra pPr) that keep it on the first page */
static int fill_to_foot(const char *close, const char *after)
{
  int n;
  for (n = 20; n < 80; n++) {
    Buf b;
    Doc *d;
    Layout *L;
    int i, p0;
    buf_init(&b);
    for (i = 0; i < n; i++) buf_adds(&b, PLAIN);
    buf_adds(&b, close);
    buf_adds(&b, after);
    d = mini(b.data);
    L = lay_new(d, &fs); lay_update(L);
    p0 = para_page(L, (u32)n) == 0;
    lay_free(L); doc_free(d); buf_free(&b);
    if (!p0) return n - 1;
  }
  return -1;
}

/* WordCraft #6835: keep with next on a section's last paragraph, the next section on a new page */
static void keepnext_sections(void)
{
  const char *closing = "<w:p><w:pPr><w:keepNext/><w:spacing w:after=\"0\"/><w:sectPr><w:type w:val=\"nextPage\"/></w:sectPr></w:pPr><w:r><w:t>Closing</w:t></w:r></w:p>";
  const char *plainclose = "<w:p><w:pPr><w:spacing w:after=\"0\"/><w:sectPr><w:type w:val=\"nextPage\"/></w:sectPr></w:pPr><w:r><w:t>Closing</w:t></w:r></w:p>";
  const char *next = "<w:p><w:r><w:t>Next section</w:t></w:r></w:p>";
  int a = fill_to_foot(plainclose, next), b = fill_to_foot(closing, next);
  ok("sync keepnext: a section's last paragraph kept with a new page's first stays at the foot", a > 0 && a == b);
}

/* WordCraft #6434: spaces hanging past the margin stop at it */
static void hanging_spaces(void)
{
  Buf b;
  Doc *d;
  Layout *L;
  int i;
  buf_init(&b);
  buf_adds(&b, "<w:p><w:r><w:t xml:space=\"preserve\">");
  for (i = 0; i < 9; i++) buf_adds(&b, "word ");
  for (i = 0; i < 120; i++) buf_adds(&b, " ");
  buf_adds(&b, "next</w:t></w:r></w:p>");
  d = mini(b.data);
  L = lay_new(d, &fs); lay_update(L);
  {
    ParaLay *pl = &L->pl[0];
    Line *ln = &pl->lines[0];
    u32 k;
    i32 x = 0;
    for (k = ln->box0; k < ln->box0 + ln->nbox; k++) if (pl->boxes[k].x + pl->boxes[k].w > x) x = pl->boxes[k].x + pl->boxes[k].w;
    ok("sync hanging spaces: the line's spaces end at the margin", pl->nlines == 2 && x <= pl->avail && x > pl->avail - 200);
  }
  lay_free(L); doc_free(d); buf_free(&b);
}

/* WordCraft #8020: Read Mode's column holds a negatively indented table */
static void reading_tables(void)
{
  Doc *d = mini("<w:tbl><w:tblPr><w:tblInd w:w=\"-1440\" w:type=\"dxa\"/></w:tblPr><w:tblGrid><w:gridCol w:w=\"3000\"/></w:tblGrid>"
                "<w:tr><w:tc><w:p><w:r><w:t>Cell</w:t></w:r></w:p></w:tc></w:tr></w:tbl><w:p/>");
  Layout *L = lay_new(d, &fs);
  i32 x0, x1;
  L->webw = 5040;
  lay_update(L);
  x0 = L->ncells ? L->cells[0].x : 0;
  L->reading = 1;
  { u32 i; for (i = 0; i < L->npl; i++) L->pl[i].laid = 0; }
  lay_update(L);
  x1 = L->ncells ? L->cells[0].x : 0;
  ok("sync read mode: a negatively indented table moved into the column", L->ncells && d->ntables && d->tables[0].indent < 0 && x1 == x0 - d->tables[0].indent);
  lay_free(L); doc_free(d);
}

void test_wpsync(void)
{
  reading_tables();
  keepnext_sections();
  hanging_spaces();
}
