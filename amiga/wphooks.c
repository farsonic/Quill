/*
 * wphooks.c - the work packages' table and the calls that hand each package what is its own (see
 * wphooks.h): its commands, ribbon states and fields, menu items, right-button menu items and keys.
 * WP0 made it; the packages don't edit it: each fills in its own wpN_package in amiga/wp_<name>.c.
 */
#include <string.h>
#include <stdlib.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include "wphooks.h"
#include "lang.h"
#include "wp_custom.h"                  /* ribbon_commands, ribbon_list_labels */

extern const WpPackage wp1_package, wp2_package, wp3_package, wp4_package, wp5_package, wp6_package, wp7_package,
  wp8_package, wp9_package, wp10_package, wp11_package, wp12_package, wp13_package, wp14a_package, wp14b_package,
  wp15a_package, wp15b_package, wp15c_package, wp16_package, wp17_package, wp18_package, wp19_package, wp20_package,
  wp21a_package, wp21b_package, wp22a_package, wp22b_package, wp23_package, wp24_package, wp25_package, wp26_package,
  wp27_package, wp28a_package, wp28b_package, wp28c_package, wp28d_package, wp29_package, wp30_package, wp31_package;
/* in WPI_ order (ids.h) */
static const WpPackage *const packages[WP_NPKG] = {
  &wp1_package, &wp2_package, &wp3_package, &wp4_package, &wp5_package, &wp6_package, &wp7_package, &wp8_package,
  &wp9_package, &wp10_package, &wp11_package, &wp12_package, &wp13_package, &wp14a_package, &wp14b_package,
  &wp15a_package, &wp15b_package, &wp15c_package, &wp16_package, &wp17_package, &wp18_package, &wp19_package,
  &wp20_package, &wp21a_package, &wp21b_package, &wp22a_package, &wp22b_package, &wp23_package, &wp24_package,
  &wp25_package, &wp26_package, &wp27_package, &wp28a_package, &wp28b_package, &wp28c_package, &wp28d_package,
  &wp29_package, &wp30_package, &wp31_package
};

const WpPackage *wp_package(int i) { return i >= 0 && i < WP_NPKG ? packages[i] : NULL; }
/* the package whose block id is in (NULL: none) */
static const WpPackage *owner(ULONG id)
{
  if (id < ID_WP_FIRST || id > ID_WP_LAST) return NULL;
  return packages[(id - ID_WP_FIRST) / ID_WP_BLOCK];
}
/* whether id is a list's (a drop-down or field) in its package's ribbon groups: its choice comes with
   the entry's number, which main.c reads from the ribbon */
int wp_is_list(ULONG id)
{
  const WpPackage *p = owner(id);
  int g, i;
  if (!p) return 0;
  for (g = 0; g < p->ngroups; g++)
    for (i = 0; i < p->groups[g].g.n; i++) {
      const Item *it = &p->groups[g].g.items[i];
      if (it->id == id && (it->kind == K_DROP || it->kind == K_FIELD || it->kind == K_GALLERY)) return 1;
    }
  return 0;
}
/* a command of a package's: to its wpN_command (WPR_DONE if it has none) */
int wp_run(ULONG id, LONG value)
{
  const WpPackage *p = owner(id);
  return p && p->command ? p->command(id, value) : WPR_DONE;
}
/* each package's state word (cleared first: a package without a state hook has none on) */
void wp_state(ULONG *wpon, const WpCtx *c)
{
  int i;
  for (i = 0; i < WP_NPKG; i++) {
    wpon[i] = 0;
    if (packages[i]->state) packages[i]->state(&wpon[i], c);
  }
}
void wp_field_text(ULONG id, const struct MUIP_Ribbon_State *st, char *out, size_t cap)
{
  const WpPackage *p = owner(id);
  if (cap) out[0] = 0;
  if (p && p->field) p->field(id, st, out, cap);
}
void wp_ctxmenu(Object *menu, const WpCtx *c)
{
  int i;
  for (i = 0; i < WP_NPKG; i++) if (packages[i]->ctxmenu) packages[i]->ctxmenu(menu, c);
}
/* the first package that takes the key */
ULONG wp_key(UWORD code, UWORD qual, const WpCtx *c)
{
  int i;
  ULONG pre = wp26_prekey(code, qual, c);          /* (WP26) KeyTips and the user's keys first */
  if (pre) return pre;
  for (i = 0; i < WP_NPKG; i++)
    if (packages[i]->key) {
      ULONG id = packages[i]->key(code, qual, c);
      if (id) return id;
    }
  return 0;
}
void wp_init(void)
{
  int i;
  for (i = 0; i < WP_NPKG; i++) if (packages[i]->init) packages[i]->init();
}
/* (WP26) the interface language changed: each package's windows let go (main.c's drop_windows) */
void wp_drop(void)
{
  int i;
  for (i = 0; i < WP_NPKG; i++) if (packages[i]->drop) packages[i]->drop();
}
void wp_cleanup(void)
{
  int i;
  for (i = 0; i < WP_NPKG; i++) if (packages[i]->cleanup) packages[i]->cleanup();
}

/* the menu bar: base's titles and items, each title's followed by the items the packages add to it
   (WpMenu.menu: the title's number), in package order. Made once */
static struct NewMenu *menus_ribbon(struct NewMenu *base);
struct NewMenu *wp_menus(struct NewMenu *base)
{
  static struct NewMenu *merged;
  int nbase, nadd = 0, i, k, t, o;
  if (merged) return merged;
  for (nbase = 0; base[nbase].nm_Type != NM_END; nbase++) ;
  for (i = 0; i < WP_NPKG; i++) nadd += packages[i]->nmenus;
  if (!nadd || !(merged = (struct NewMenu *)malloc((size_t)(nbase + nadd + 1) * sizeof *merged))) return merged = menus_ribbon(base);
  o = 0; t = -1;
  for (k = 0; k <= nbase; k++) {
    if (k == nbase || base[k].nm_Type == NM_TITLE) {
      /* the end of title t's items: the packages' */
      if (t >= 0)
        for (i = 0; i < WP_NPKG; i++) {
          int m;
          for (m = 0; m < packages[i]->nmenus; m++) if (packages[i]->menus[m].menu == t) merged[o++] = packages[i]->menus[m].nm;
        }
      t++;
    }
    merged[o++] = base[k];               /* (the last is base's NM_END) */
  }
  return menus_ribbon(merged);
}

/* ---- (parity) the project's rule is menus alongside the ribbon for every command: a ribbon command no
   menu item gives, by its id or by its name (Layout > Margins > Normal gives the Margins list), gets one
   here, in the menu of its tab (or the next with room): a list as an item with its entries as subitems
   (the entry chosen comes back as WP_CTX_LIST(id, entry), main()'s loop hands it to the list's
   command with the value the list itself would give), the tab's buttons as subitems of an item named
   after the tab. tools/cmdcheck.py checks the same rule from the sources */
#define MENU_ITEMS 63                    /* Intuition: items a menu, subitems an item */
#define MENU_SUBS 31
static int norm_eq(const char *a, const char *b)
{
  /* the same words: case, dots, underscores, colons and a bracketed part at the end aside */
  char x[2][80];
  int k;
  for (k = 0; k < 2; k++) {
    const char *s = k ? b : a;
    int o = 0;
    for (; *s && o < 79; s++) {
      if (*s == '(') break;
      if (*s == '.' || *s == '_' || *s == ':') continue;
      x[k][o++] = (char)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
    }
    while (o && x[k][o - 1] == ' ') o--;
    x[k][o] = 0;
  }
  return x[0][0] && !strcmp(x[0], x[1]);
}
static int in_menus(const struct NewMenu *m, ULONG id, const char *label)
{
  int k;
  for (k = 0; m[k].nm_Type != NM_END; k++) {
    if (m[k].nm_Type == NM_TITLE || m[k].nm_Label == NM_BARLABEL) continue;
    if ((ULONG)m[k].nm_UserData == id) return 1;
    if (label && m[k].nm_Label && norm_eq((const char *)m[k].nm_Label, label)) return 1;
  }
  return 0;
}
/* which menus a tab's commands go to, best first (WM_) */
static const UBYTE tab_menus[TAB_N][3] = {
  { WM_FILE, WM_EDIT, WM_VIEW },                 /* File */
  { WM_FORMAT, WM_EDIT, WM_LAYOUT },             /* Home */
  { WM_INSERT, WM_EDIT, WM_LAYOUT },             /* Insert */
  { WM_INSERT, WM_EDIT, WM_VIEW },               /* Draw */
  { WM_LAYOUT, WM_FORMAT, WM_EDIT },             /* Design */
  { WM_LAYOUT, WM_FORMAT, WM_EDIT },             /* Layout */
  { WM_INSERT, WM_REVIEW, WM_EDIT },             /* References */
  { WM_FILE, WM_REVIEW, WM_EDIT },               /* Mailings */
  { WM_REVIEW, WM_EDIT, WM_VIEW },               /* Review */
  { WM_VIEW, WM_EDIT, WM_LAYOUT },               /* View */
  { WM_INSERT, WM_EDIT, WM_VIEW },               /* Developer */
  { WM_EDIT, WM_VIEW, WM_LAYOUT },               /* (the user's own tab) */
  { WM_TABLE, WM_EDIT, WM_LAYOUT },              /* Table Design */
  { WM_TABLE, WM_EDIT, WM_LAYOUT },              /* Table Layout */
  { WM_EDIT, WM_FORMAT, WM_LAYOUT },             /* Picture Format */
  { WM_EDIT, WM_FORMAT, WM_LAYOUT },             /* Shape Format */
  { WM_VIEW, WM_INSERT, WM_EDIT },               /* Header & Footer */
  { WM_EDIT, WM_VIEW, WM_LAYOUT },               /* Edit Text */
  { WM_INSERT, WM_EDIT, WM_VIEW },               /* Equation */
  { WM_EDIT, WM_LAYOUT, WM_VIEW },               /* Chart Design */
  { WM_EDIT, WM_LAYOUT, WM_VIEW },               /* SmartArt Design */
  { WM_VIEW, WM_EDIT, WM_LAYOUT },               /* Outlining */
};
#define MAXADD 900
static struct NewMenu *menus_ribbon(struct NewMenu *base)
{
  static RibbonCmd cmds[700];
  static struct NewMenu add[MAXADD];
  static UBYTE addmenu[MAXADD];          /* the menu each added row goes to */
  int ncmd = ribbon_commands(cmds, 700), nadd = 0, nbase, i, k, t, o;
  int items[WM_N];
  struct NewMenu *out;
  for (nbase = 0; base[nbase].nm_Type != NM_END; nbase++) ;
  for (k = 0; k < WM_N; k++) items[k] = 1;    /* (the line before what is added)*/
  for (k = 0, t = -1; k < nbase; k++) { if (base[k].nm_Type == NM_TITLE) t++; else if (base[k].nm_Type == NM_ITEM && t >= 0 && t < WM_N) items[t]++; }
  for (t = 0; t < TAB_N; t++) {
    const char *tname = ribbon_tab_name(t);
    int buttons = -1, nsub = 0, m;
    if (!tname) continue;
    for (i = 0; i < ncmd && nadd < MAXADD - 40; i++) {
      const char *const *labels;
      const char *label = cmds[i].label ? cmds[i].label : cmds[i].it ? cmds[i].it->help : NULL;
      int n, j;
      if (!cmds[i].tab || strcmp(cmds[i].tab, tname) || !label || in_menus(base, cmds[i].id, label)) continue;
      for (j = 0; j < nadd && !(add[j].nm_Type == NM_ITEM && (ULONG)add[j].nm_UserData == cmds[i].id); j++) ;
      if (j < nadd) continue;
      n = ribbon_list_labels(cmds[i].it, &labels);
      if (cmds[i].it && (cmds[i].it->kind == K_DROP || cmds[i].it->kind == K_FIELD || cmds[i].it->kind == K_GALLERY) && !(cmds[i].it->flags & F_SPLIT) && !n) continue;
      /* the menu: the tab's first with room */
      for (m = 0; m < 3 && items[tab_menus[t][m]] >= MENU_ITEMS - 1; m++) ;
      if (m == 3) continue;
      m = tab_menus[t][m];
      if (n) {
        /* a list: an item, its entries under it */
        if (items[m] + 1 > MENU_ITEMS) continue;
        add[nadd].nm_Type = NM_ITEM; add[nadd].nm_Label = (STRPTR)label; add[nadd].nm_UserData = (APTR)cmds[i].id; addmenu[nadd++] = (UBYTE)m;
        items[m]++;
        for (j = 0; j < n && j < MENU_SUBS && j < 255; j++) {
          add[nadd].nm_Type = NM_SUB; add[nadd].nm_Label = (STRPTR)labels[j];
          add[nadd].nm_UserData = (APTR)WP_CTX_LIST(cmds[i].id, j); addmenu[nadd++] = (UBYTE)m;
        }
      } else {
        /* a button: under the tab's own item */
        if (buttons < 0 || nsub >= MENU_SUBS || addmenu[buttons] != m) {
          if (items[m] + 1 > MENU_ITEMS) continue;
          buttons = nadd; nsub = 0;
          add[nadd].nm_Type = NM_ITEM; add[nadd].nm_Label = (STRPTR)tname; add[nadd].nm_UserData = 0; addmenu[nadd++] = (UBYTE)m;
          items[m]++;
          /* (the tab's buttons follow at the end, kept together: see below) */
        }
        add[nadd].nm_Type = NM_SUB; add[nadd].nm_Label = (STRPTR)label; add[nadd].nm_UserData = (APTR)cmds[i].id; addmenu[nadd] = (UBYTE)m;
        add[nadd].nm_Flags = (UWORD)(nadd - buttons);     /* (its place under the tab's item, for the sorting below) */
        nadd++; nsub++;
      }
    }
  }
  /* (room for the separator put before each menu's added rows too: without it the copy ran up to WM_N
     entries past the block and spoilt the system's free memory list, which made every program's
     RAM: and clipboard use take seconds, 0.16-test6) */
  if (!nadd || !(out = (struct NewMenu *)malloc((size_t)(nbase + nadd + WM_N + 1) * sizeof *out))) return base;
  /* each menu's own items, then the rows added to it, in order; a button row goes after its tab's
     item (the rows of a list come straight after their item already) */
  o = 0; t = -1;
  for (k = 0; k <= nbase; k++) {
    if (k == nbase || base[k].nm_Type == NM_TITLE) {
      if (t >= 0 && t < WM_N) {
        int j, first = 1;
        for (j = 0; j < nadd; j++) {
          if (addmenu[j] != t || add[j].nm_Type != NM_ITEM) continue;
          if (first) { out[o].nm_Type = NM_ITEM; out[o].nm_Label = NM_BARLABEL; out[o].nm_CommKey = 0; out[o].nm_Flags = 0; out[o].nm_MutualExclude = 0; out[o].nm_UserData = 0; o++; first = 0; }
          out[o] = add[j]; out[o].nm_Flags = 0; o++;
          {
            int q;
            for (q = 0; q < nadd; q++) {
              if (add[q].nm_Type != NM_SUB || addmenu[q] != t) continue;
              /* its subitems: a list's right after it, a tab item's buttons by their offset */
              if (q > j && (add[j].nm_UserData ? (ULONG)add[q].nm_UserData >> 8 == ((ULONG)add[j].nm_UserData | 0x400000UL) : q - (int)add[q].nm_Flags == j)) { out[o] = add[q]; out[o].nm_Flags = 0; o++; }
            }
          }
        }
      }
      t++;
    }
    out[o++] = base[k];
  }
  return out;
}

/* the right-button menu: an item (label NM_BARLABEL: a separator), greyed if not enabled */
void wp_ctx_item(Object *menu, const char *label, ULONG userdata, int enabled)
{
  Object *it = MenuitemObject, MUIA_Menuitem_Title, (ULONG)label, MUIA_UserData, userdata, MUIA_Menuitem_Enabled, enabled, End;
  if (it) DoMethod(menu, MUIM_Family_AddTail, (ULONG)it);
}
/* an item with a submenu of entries (translated), entry i running id with value i */
void wp_ctx_sub(Object *menu, const char *label, ULONG id, const char *const *labels, int n)
{
  Object *it = MenuitemObject, MUIA_Menuitem_Title, (ULONG)label, End;
  int i;
  if (!it) return;
  for (i = 0; i < n && i < 256; i++) {
    Object *s = MenuitemObject, MUIA_Menuitem_Title, (ULONG)tr(labels[i]), MUIA_UserData, WP_CTX_LIST(id, i), End;
    if (s) DoMethod(it, MUIM_Family_AddTail, (ULONG)s);
  }
  DoMethod(menu, MUIM_Family_AddTail, (ULONG)it);
}
