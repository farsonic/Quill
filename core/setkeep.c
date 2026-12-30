/* setkeep.c - see setkeep.h */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "setkeep.h"
#include "xml.h"

/* CT_Settings's elements in the schema's order (ECMA-376 Part 1, 17.15.1.78) */
static const char *const order[] = {
  "writeProtection", "view", "zoom", "removePersonalInformation", "removeDateAndTime", "doNotDisplayPageBoundaries",
  "displayBackgroundShape", "printPostScriptOverText", "printFractionalCharacterWidth", "printFormsData", "embedTrueTypeFonts",
  "embedSystemFonts", "saveSubsetFonts", "saveFormsData", "mirrorMargins", "alignBordersAndEdges", "bordersDoNotSurroundHeader",
  "bordersDoNotSurroundFooter", "gutterAtTop", "hideSpellingErrors", "hideGrammaticalErrors", "activeWritingStyle", "proofState",
  "formsDesign", "attachedTemplate", "linkStyles", "stylePaneFormatFilter", "stylePaneSortMethod", "documentType", "mailMerge",
  "revisionView", "trackRevisions", "doNotTrackMoves", "doNotTrackFormatting", "documentProtection", "autoFormatOverride",
  "styleLockTheme", "styleLockQFSet", "defaultTabStop", "autoHyphenation", "consecutiveHyphenLimit", "hyphenationZone",
  "doNotHyphenateCaps", "showEnvelope", "summaryLength", "clickAndTypeStyle", "defaultTableStyle", "evenAndOddHeaders",
  "bookFoldRevPrinting", "bookFoldPrinting", "bookFoldPrintingSheets", "drawingGridHorizontalSpacing", "drawingGridVerticalSpacing",
  "displayHorizontalDrawingGridEvery", "displayVerticalDrawingGridEvery", "doNotUseMarginsForDrawingGridOrigin",
  "drawingGridHorizontalOrigin", "drawingGridVerticalOrigin", "doNotShadeFormData", "noPunctuationKerning", "characterSpacingControl",
  "printTwoOnOne", "strictFirstAndLastChars", "noLineBreaksAfter", "noLineBreaksBefore", "savePreviewPicture",
  "doNotValidateAgainstSchema", "saveInvalidXml", "ignoreMixedContent", "alwaysShowPlaceholderText", "doNotDemarcateInvalidXml",
  "saveXmlDataOnly", "useXSLTWhenSaving", "saveThroughXslt", "showXMLTags", "alwaysMergeEmptyNamespace", "updateFields",
  "hdrShapeDefaults", "footnotePr", "endnotePr", "compat", "docVars", "rsids", "mathPr", "attachedSchema", "themeFontLang",
  "clrSchemeMapping", "doNotIncludeSubdocsInStats", "doNotAutoCompressPictures", "forceUpgrade", "captions", "readModeInkLockDown",
  "smartTagType", "schemaLibrary", "shapeDefaults", "doNotEmbedSmartTags", "decimalSymbol", "listSeparator" };
/* those Quill models (reads, and writes when they apply) are left out of the kept ones; these it doesn't */
static const char *const kept[] = {
  "zoom", "removeDateAndTime", "doNotDisplayPageBoundaries", "printPostScriptOverText", "printFractionalCharacterWidth",
  "printFormsData", "embedSystemFonts", "saveSubsetFonts", "saveFormsData", "alignBordersAndEdges", "hideSpellingErrors",
  "hideGrammaticalErrors", "activeWritingStyle", "proofState", "formsDesign", "documentType", "autoFormatOverride", "styleLockTheme",
  "styleLockQFSet", "showEnvelope", "summaryLength", "clickAndTypeStyle", "defaultTableStyle", "drawingGridHorizontalSpacing",
  "drawingGridVerticalSpacing", "displayHorizontalDrawingGridEvery", "displayVerticalDrawingGridEvery",
  "doNotUseMarginsForDrawingGridOrigin", "drawingGridHorizontalOrigin", "drawingGridVerticalOrigin", "doNotShadeFormData",
  "noPunctuationKerning", "savePreviewPicture", "doNotValidateAgainstSchema", "saveInvalidXml", "ignoreMixedContent",
  "alwaysShowPlaceholderText", "doNotDemarcateInvalidXml", "saveXmlDataOnly", "useXSLTWhenSaving", "saveThroughXslt", "showXMLTags",
  "alwaysMergeEmptyNamespace", "hdrShapeDefaults", "docVars", "rsids", "attachedSchema", "themeFontLang", "clrSchemeMapping",
  "doNotIncludeSubdocsInStats", "doNotAutoCompressPictures", "forceUpgrade", "readModeInkLockDown", "smartTagType", "schemaLibrary",
  "shapeDefaults", "doNotEmbedSmartTags", "decimalSymbol", "listSeparator" };
static int has_n(const char *h, size_t n, const char *needle)
{
  size_t l = strlen(needle), i;
  for (i = 0; i + l <= n; i++) if (!memcmp(h + i, needle, l)) return 1;
  return 0;
}
int setkeep_prefixes_ok(const char *raw, size_t n)
{
  static const char *const ok[] = { "w", "o", "v", "w10", "r", "m", "sl", "xml" };
  size_t i;
  char quote = 0;
  for (i = 0; i < n; i++) {
    char c = raw[i];
    size_t a, b, k;
    int good = 0;
    if (quote) { if (c == quote) quote = 0; continue; }
    if (c == '"' || c == '\'') { quote = c; continue; }
    if (c != ':') continue;
    /* a prefix: the name before the colon, after '<', '/' or white space */
    for (a = i; a > 0 && (isalnum((unsigned char)raw[a - 1]) || raw[a - 1] == '_' || raw[a - 1] == '-' || raw[a - 1] == '.'); a--) { }
    if (a == i || a == 0) continue;
    if (raw[a - 1] != '<' && raw[a - 1] != '/' && raw[a - 1] != ' ' && raw[a - 1] != '\t' && raw[a - 1] != '\n' && raw[a - 1] != '\r') continue;
    b = i - a;
    if (b == 5 && !strncmp(raw + a, "xmlns", 5)) continue;      /* (a declaration of its own) */
    for (k = 0; k < sizeof ok / sizeof ok[0]; k++) if (strlen(ok[k]) == b && !strncmp(raw + a, ok[k], b)) good = 1;
    if (!good) {
      char decl[48];
      if (b < 30) { snprintf(decl, sizeof decl, "xmlns:%.*s=", (int)b, raw + a); if (has_n(raw, n, decl)) continue; }
      return 0;
    }
  }
  return 1;
}
int setkeep_order(const char *name)
{
  size_t i;
  for (i = 0; i < sizeof order / sizeof order[0]; i++) if (!strcmp(order[i], name)) return (int)i;
  return -1;
}
int setkeep_keeps(const char *name)
{
  size_t i;
  for (i = 0; i < sizeof kept / sizeof kept[0]; i++) if (!strcmp(kept[i], name)) return 1;
  return 0;
}
/* the local name of the element starting at p ("<w:zoom ..."), into out */
static void elem_name(const char *p, char *out, size_t cap)
{
  size_t k = 0;
  const char *c;
  p++;
  c = p;
  while (*c && *c != ' ' && *c != '>' && *c != '/' && *c != ':') c++;
  if (*c == ':') p = c + 1;
  while (*p && *p != ' ' && *p != '>' && *p != '/' && *p != '\r' && *p != '\n' && *p != '\t' && k + 1 < cap) out[k++] = *p++;
  out[k] = 0;
}
int setkeep_merge(Buf *settings, const char *keptxml)
{
  /* the top-level children of Quill's own: where each starts, and its place in the order */
  size_t starts[160], nst = 0, rootend = 0;
  int ords[160];
  Xml x;
  Buf o;
  const char *s = settings->data;
  const char *k;
  int d0 = -1;
  if (!keptxml || !*keptxml || !s) return 1;
  xml_init(&x, s, settings->len);
  while (xml_next(&x) != XT_EOF) {
    if (x.type == XT_START && d0 < 0) { d0 = x.depth; continue; }
    if (x.type == XT_START && x.depth == d0 + 1 && nst < 160) {
      const char *raw;
      size_t rl = xml_raw(&x, &raw);
      char nm[48];
      elem_name(raw, nm, sizeof nm);
      starts[nst] = (size_t)(raw - s);
      ords[nst] = setkeep_order(nm);
      if (ords[nst] < 0) ords[nst] = 1000;           /* (not CT_Settings's own: an extension, at the end) */
      nst++;
      if (!rl) break;
    }
  }
  xml_free(&x);
  /* where the root ends: its closing tag */
  {
    const char *e = s + settings->len;
    while (e > s && strncmp(e, "</", 2)) e--;
    rootend = (size_t)(e - s);
  }
  if (!rootend) return 1;
  buf_init(&o);
  {
    size_t from = 0;
    int qi = 0;
    /* the kept ones are in the schema's order already (as the file had them); each goes in before
       the first of Quill's that comes after it */
    k = keptxml;
    while (*k) {
      Xml y;
      const char *raw;
      size_t rl;
      char nm[48];
      int ord;
      xml_init(&y, k, strlen(k));
      if (xml_next(&y) != XT_START) { xml_free(&y); break; }
      rl = xml_raw(&y, &raw);
      xml_free(&y);
      if (!rl) break;
      elem_name(raw, nm, sizeof nm);
      ord = setkeep_order(nm);
      while ((size_t)qi < nst && ords[qi] <= ord) qi++;
      {
        size_t at = (size_t)qi < nst ? starts[qi] : rootend;
        if (at > from) { buf_add(&o, s + from, at - from); from = at; }
      }
      buf_add(&o, raw, rl);
      k = raw + rl;
    }
    buf_add(&o, s + from, settings->len - from);
  }
  if (o.oom) { buf_free(&o); return 0; }
  buf_free(settings);
  *settings = o;
  return 1;
}
