/* embfont.c - see embfont.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "embfont.h"
#include "xml.h"
#include "zip.h"

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
int embfont_key(const char *guid, u8 key[16])
{
  char h[32];
  int n = 0, i;
  if (!guid) return 0;
  for (; *guid && n < 32; guid++) if (hexv(*guid) >= 0) h[n++] = *guid; else if (*guid != '{' && *guid != '}' && *guid != '-') return 0;
  if (n != 32) return 0;
  /* the GUID's bytes as written, the last first */
  for (i = 0; i < 16; i++) key[i] = (u8)(hexv(h[30 - 2 * i]) << 4 | hexv(h[31 - 2 * i]));
  return 1;
}
void embfont_xor(u8 *data, size_t len, const u8 key[16])
{
  size_t i;
  for (i = 0; i < 32 && i < len; i++) data[i] ^= key[i & 15];
}
static void ef_add(Doc *d, const char *family, int bold, int italic, u8 *data, size_t len)
{
  EmbFont *n = (EmbFont *)realloc(d->efonts, (size_t)(d->nefonts + 1) * sizeof *n);
  if (!n) { free(data); return; }
  d->efonts = n;
  n += d->nefonts++;
  memset(n, 0, sizeof *n);
  snprintf(n->family, sizeof n->family, "%s", family);
  n->bold = (u8)bold; n->italic = (u8)italic;
  n->data = data; n->len = len;
}
int embfont_read(Doc *d, const char *xml, size_t n, u8 *(*part)(const char *relid, size_t *len, void *ctx), void *ctx)
{
  Xml x;
  char family[48] = "";
  int got = 0;
  free(d->fonttable);
  d->fonttable = n < 262144 ? str_ndup(xml, n) : NULL;
  xml_init(&x, xml, n);
  while (xml_next(&x) != XT_EOF) {
    const char *nm = x.name;
    if (x.type != XT_START) continue;
    if (!strcmp(nm, "font")) { const char *f = xml_attr(&x, "name"); snprintf(family, sizeof family, "%s", f ? f : ""); }
    else if (!strncmp(nm, "embed", 5) && family[0] && d->nefonts < 64) {
      const char *id = xml_attr(&x, "id"), *k = xml_attr(&x, "fontKey");
      int bold = strstr(nm, "Bold") != NULL, italic = strstr(nm, "Italic") != NULL;
      u8 key[16], *data;
      size_t len = 0;
      if (!id || !(data = part(id, &len, ctx))) continue;
      if (len < 12 || len > 8u * 1024 * 1024) { free(data); continue; }
      if (k && k[0] && embfont_key(k, key)) embfont_xor(data, len, key);
      /* a TrueType or OpenType file's version, else it isn't believed */
      if (!((data[0] == 0 && data[1] == 1 && data[2] == 0 && data[3] == 0) || !memcmp(data, "OTTO", 4) || !memcmp(data, "true", 4))) { free(data); continue; }
      ef_add(d, family, bold, italic, data, len);
      got++;
    }
  }
  xml_free(&x);
  return got;
}
int embfont_write(const Doc *d, Buf *xml, int (*out)(const char *name, const u8 *data, size_t len, const char *relid, void *ctx), void *ctx)
{
  static const char *const kinds[4] = { "embedRegular", "embedBold", "embedItalic", "embedBoldItalic" };
  int i, j;
  buf_adds(xml, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n<w:fonts xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" "
                "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">");
  /* the file's own entries for fonts it doesn't embed, as they were written */
  if (d->fonttable) {
    Xml x;
    xml_init(&x, d->fonttable, strlen(d->fonttable));
    while (xml_next(&x) != XT_EOF) {
      const char *raw, *nm;
      size_t rl;
      int emb = 0;
      if (x.type != XT_START || strcmp(x.name, "font")) continue;
      nm = xml_attr(&x, "name");
      for (i = 0; nm && i < d->nefonts; i++) if (!strcmp(d->efonts[i].family, nm)) emb = 1;
      rl = xml_raw(&x, &raw);
      if (!emb && rl > 9 && !strncmp(raw, "<w:font", 7)) {
        size_t k;
        int hasembed = 0;
        for (k = 0; k + 8 < rl; k++) if (!strncmp(raw + k, "<w:embed", 8)) hasembed = 1;
        if (!hasembed) buf_add(xml, raw, rl);
      }
    }
    xml_free(&x);
  }
  for (i = 0; i < d->nefonts; i++) {
    const EmbFont *e = &d->efonts[i];
    int seen = 0;
    for (j = 0; j < i; j++) if (!strcmp(d->efonts[j].family, e->family)) seen = 1;
    if (seen) continue;
    buf_adds(xml, "<w:font w:name=\""); xml_escape(xml, e->family, strlen(e->family)); buf_adds(xml, "\">");
    /* the family's faces, in the schema's order (regular, bold, italic, bold italic) */
    for (j = 0; j < 4; j++) {
      int k;
      for (k = i; k < d->nefonts; k++) {
        const EmbFont *f = &d->efonts[k];
        char name[40], rid[24], guid[64];
        u8 key[16], *ob;
        u32 c;
        if (strcmp(f->family, e->family) || f->bold != (j & 1) || f->italic != (j >> 1)) continue;
        /* a key of its own, made from the font (the same font gives the same file) */
        c = crc32_update(0, f->data, f->len);
        sprintf(guid, "{%08lX-%04lX-%04lX-%04lX-%08lX%04lX}", (unsigned long)c, (unsigned long)(k + 1), (unsigned long)(f->len & 0xFFFF), 0x4000UL | (j & 0xFFF),
                (unsigned long)(c ^ 0x5A5A5A5AUL), (unsigned long)((f->len >> 16) & 0xFFFF));
        sprintf(name, "fonts/font%d.odttf", k + 1);
        sprintf(rid, "rIdFont%d", k + 1);
        if (!embfont_key(guid, key) || !(ob = (u8 *)malloc(f->len))) return 0;
        memcpy(ob, f->data, f->len);
        embfont_xor(ob, f->len, key);
        if (!out(name, ob, f->len, rid, ctx)) { free(ob); return 0; }
        free(ob);
        buf_printf(xml, "<w:%s r:id=\"%s\" w:fontKey=\"%s\"/>", kinds[j], rid, guid);
        break;
      }
    }
    buf_adds(xml, "</w:font>");
  }
  buf_adds(xml, "</w:fonts>");
  return !xml->oom;
}
int embfont_install(FontSet *fs, const Doc *d, const char *dir)
{
  int i, j, added = 0;
  for (i = 0; i < d->nefonts; i++) {
    const EmbFont *e = &d->efonts[i];
    char path[300], fam[48];
    int have = 0, b, it;
    FILE *f;
    for (j = 0; j < fs->nfaces; j++)
      if (!strcmp(fs->faces[j].family, e->family) && fs->faces[j].bold == e->bold && fs->faces[j].italic == e->italic) have = 1;
    if (have) continue;
    snprintf(path, sizeof path, "%s%sQuillFont%08lX.ttf", dir, (*dir && dir[strlen(dir) - 1] != '/' && dir[strlen(dir) - 1] != ':') ? "/" : "",
             (unsigned long)crc32_update(0, e->data, e->len));
    if (!(f = fopen(path, "rb"))) {
      if (!(f = fopen(path, "wb"))) continue;
      if (fwrite(e->data, 1, e->len, f) != e->len) { fclose(f); remove(path); continue; }
    }
    fclose(f);
    if (!fonts_probe(path, 0, fam, sizeof fam, &b, &it)) continue;
    if (fonts_add(fs, path, e->family, e->bold, e->italic) >= 0) added++;
  }
  return added;
}
void embfont_free(Doc *d)
{
  int i;
  free(d->fonttable); d->fonttable = NULL;
  for (i = 0; i < d->nefonts; i++) free(d->efonts[i].data);
  free(d->efonts);
  d->efonts = NULL; d->nefonts = 0;
}
