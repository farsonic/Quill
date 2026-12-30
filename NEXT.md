# Quill: where the WordCraft gap work stopped, and what to do next

Stopped on 29 October 2026 at master `6e13e10`. Master builds clean: 1808 native tests pass (ASan/UBSan)
and the Amiga binary `Quill` links. The version string is still 0.14; nothing has been packaged since 0.14.

The full gap list, with every WordCraft command marked ✅/🟨/⬜/➖ and evidence, is
`docs/wordcraft-gap.md`. Ribbon commands: **432 ✅ · 4 🟨 · 65 ⬜ · 30 ➖ of 531** (Quill 0.14 had 236 ✅).
How work packages plug in (id blocks, wp_*.c files, hooks, lang rows, tests, file formats) is at the top
of `amiga/wphooks.h` and in "WP0 conventions" at the end of the gap document.

## Parity and testing every command (branch `parity`, 2026-12-30)

Against WordCraft `402187ea`: section 2 of the gap document went from 93 ✅ · 41 🟨 · 20 ⬜ · 19 ➖ to
123 ✅ · 23 🟨 · 8 ⬜ · 19 ➖ (ribbon unchanged: 522 ✅ · 3 🟨 · 0 ⬜ · 28 ➖). About half the gain was the audit
(lines done long since by WP5, WP9, WP11, WP13, WP19, WP20, WP22a, WP23, WP25 and never marked); the rest is
new: LaTeX read and written (core/latex.c), .ods and .xls recipient lists (core/mergedata.c), WebP pictures
(core/webp.c, Easel's decoder), wrapping on one side and wrap-through, objects' alt-text titles, tracked
changes' `w16du:dateUtc`, `w:removePersonalInformation`, spelling options (capitals, addresses) and a Custom
Dictionary window, formatting marks one by one, Skip citations for Read Aloud, start page, default zoom,
recent count, templates folder, mm/pt/pi lengths, Copy path, the menus following a new language at once, more
right-button menu items, Shift-F1, Ctrl-Alt-Space, a Format Painter kept on by a double-click. Each with a
test in tests/test_wp_parity.c where the core does it (3059 native tests).

The test suite (CLAUDE.md "Testing every command"): core/edit.c now does the 100 editing CMD_s the view used
to (view.c hands them over with its caret and selection) and tests/test_wp_cmds.c runs each with Undo and
Redo; tools/cmdcheck.py (CI) checks all 1072 commands of the ribbon, menus, Quick Access, right-button menus
and dialog buttons for a handler, words in five languages, an icon or label, state bits and a menu entry; it
found 123 ribbon commands with no menu item, which wphooks.c `menus_ribbon` now adds (lists as items with
their entries as subitems). On the Amiga, `CMDS=`, run by tests/amiga/runall.py in Copperline.

Found and fixed on the way: Picture size on a shape copied a picture that wasn't there (core); a duplicated
`xmlns:w14` on comments.xml's root (core); vbcc -O2 emitting `lea d3,a0` (a register's address) for a
struct-heavy loop in main.c (rewritten as a function, `test_object`); CMD= couldn't reach the File page's
commands (CMD=136 Options now opens it); a right-button menu's AutoFit went to the objects' handler.

Not done, still in the gap document: Word 6/95 .doc, embedded (OLE) objects kept and opened, page background
pictures (`v:background`), kerning and ligatures in layout, tracking style changes, alignment guides,
tagged PDF, WMF/EMF pictures, more than 8 tab stops a paragraph, positional tabs placed, table row exceptions,
the rest of the 🟨 lines (see their text), WP30's languages.

Amiga runs (Copperline, OS 3.1.4, MUI 3.8, PrismRTG, 68040 at 100 MHz, `CMDHIDE=1`): all 1178 expanded
commands (every command id; a ribbon list's first and last entries) ran in English and in German, two Copperline
runs each, with no command stopping Quill; 208 windows opened (126-127 different ones), none bigger than 640x480
or off the screen (the largest, the equation galleries' pop-ups, 360x439); 35 requesters and 23 file requesters
logged. The German run found strings shown in English (fixed: the Symbol window's "from", the Field and Index
windows' labels, the roman numeral list names, Word's built-in style names in the style lists; the
Options keyboard list still shows command help cut short untranslated in places, and KeyTips' letters show as
they are). Cut, Copy and Redo took 12-45 emulated seconds each (clipboard.device in the emulator). Two runs
earlier in the day stopped at "Building the window" and a later identical one didn't: not understood (the
emulator lock was shared with another session then). Not yet re-run after the German fixes.

## Merged into master (done)

WP0 scaffolding · WP1 fields · WP5 comments and markup · WP8 proofing · WP9 character formatting ·
WP10 paragraph/Home commands · WP11 outline view · WP12 find/Go To/editing keys · WP13 styles and themes ·
WP14a equations · WP14b equation editor · WP15a charts/SmartArt kept and drawn · WP15b/c chart and SmartArt
editing · WP17 pictures · WP18 shapes and text boxes · WP19 WordArt and signature line · WP20 Draw tab ·
WP21a/b tables · WP22a pages and columns · WP22b note options · WP23 templates and building blocks ·
WP24 AutoSave/recovery/properties/accessibility · WP25 views and windows · WP28a RTF · WP28b ODT ·
WP28c HTML and Markdown · WP29 PDF depth and page images · WP31 proofing languages.

## WordCraft sync of 2026-12-29 (branch `wcsync2`)

`docs/wordcraft-gap.md` was compared with WordCraft's `main` at `402187ea` (2026-12-29), 4,349 commits after
`22a73d9`. Most of them are its move onto craft-libs' interface framework, the DOCX validator, MCP/control
channel, the browser build and printing; the user-visible ones were sorted from docs/progress/ (one line per
change), the parity documents' diffs and the ribbon code. Catalogue: 522 → 529 (Set As Default in Font,
Paragraph, Page Setup and Modify Style on a Normal template, Reset Default Formatting, Delete All Comments in
Document, Delete All Resolved Comments; Update Table of Figures renamed Update Generated Lists); ribbon-only:
Paste as Nested Table, Accept/Reject and Move to Next (Quill had those). Ribbon: **522 ✅ · 3 🟨 · 0 ⬜ · 28 ➖ of
553**; section 2: 93 ✅ · 41 🟨 · 20 ⬜ · 19 ➖ (eleven new lines).

Done on the branch (native tests 2578 → 2631, ASan/UBSan; vbcc 0.9h links `Quill`):
- **Normal template** (core/normal.c): new blank documents are read from `PROGDIR:Normal.dotx` when there is
  one (main.c `blank_doc`); Set As Default in the Font and Paragraph windows (main.c `font_default`,
  `para_default`: this document only, or the template too; `doc_default_char`/`doc_default_para` change the
  document's defaults and its Normal style in one undo step), in Page Setup (wp_pages.c `setup_default`, the
  template only, as Word), Modify Style's "New documents based on this template" without an attached
  template (wp_styles.c `style_to_template`); Reset Default Formatting (`ID_RESETDEFAULT`: Format menu, Options
  › Advanced) deletes the file and Design's Set as Default look. Tests: test_wp13.c `normal_template`.
- **Delete All Resolved Comments** (core/review.c `rv_delete_resolved_comments`, WP5 `ID_RV_DELRESOLVED`) and
  the Review tab's Delete as a split button with its list (`ID_DELCOMMENTDD`). Tests: test_wp5.c.
- **Update Generated Lists** (core/refsgen.c `refs_update_lists`, WP2 `ID_RF_GENLISTS`): tables of figures,
  indexes, tables of authorities, bibliographies; not tables of contents. Tests: test_wp2.c `generated_lists`.
- **Paste as Nested Table** (core/doc.c `frag_tables`, `doc_paste_nested`; `ID_PASTENEST`, `CMD_PASTEAS` 3):
  fragments now keep whole table rows (from a row's start to a row's end); ordinary Paste still drops the
  cells, as before. Tests: test_wp21b.c `paste_nested`.
- **Paste spacing** (#6931, `doc_paste_spacing`, Options › Advanced, Quill.prefs `pastespace`), heading
  numbering 1 1.01 1.01.01 and 1 1(a) 1(a)(1) (#7015, `LP_HEADPAD`, `LP_STATUTE`), new tables in the caret's
  font (#11536), notes in plain text (#3272), `/DisplayDocTitle` in PDFs (#6465). Tests: test_wp10.c,
  test_wp21b.c `table_caret_font`, test_wp22b.c `text_notes`, test_wp29.c.

Left, marked in the gap document: elbow and curved connectors and glued connector ends (🟨: Quill's shapes have
no connection sites), Word 6/95 .doc, saving or opening embedded files (Quill drops OLE objects), tracked
changes' `w16du:dateUtc` and local-time `w:date`, Copy path on the Recent list, a default document zoom,
Hindi and WordCraft's other new interface languages (Devanagari needs fonts Quill's Latin-1 interface hasn't).
Left out (➖ as before): agents/MCP in the open window, language packs, browser save service, print dialogs.
Also seen upstream, not reviewed against Quill one by one: the tracked insertion of footnote references,
fields and equations (#11824), the Compare and Reject All whitespace fixes, layout details of Word 2010
compatibility mode (#6355, #6352, #6805), table column sharing, drop caps beside short paragraphs (#7934).

Not checked on an Amiga or in an emulator: the Font, Paragraph and Page Setup windows with their third button
(widths at 640 px, the German labels), the scope requester, reading and writing PROGDIR:Normal.dotx (the
write goes to `Normal.dotx.new`, then the old file is deleted and the new one renamed), the Review tab's Delete
split button and its list, Paste as Nested Table from the Paste list, the two Options rows. `tools/ribbonfit.py`
says every tab still fits 618 px in all five languages (References and Review grew a little).

## WordCraft sync of 2026-11-18 (branch `wcsync`)

`docs/wordcraft-gap.md` was compared again with WordCraft's `main` at `22a73d9` (2026-11-17): twelve new ribbon
commands (Emphasis Mark, Fit One Page, the nine Paragraph Tools, Markdown Source) and View Side by Side /
Synchronous Scrolling, which WordCraft now has, plus nine section-2 features. Done on the branch: Paragraph Tools
(core/paratools.c, WP10), Fit One Page (core/fitpage.c, WP22a), Side by Side, Synchronous Scrolling and the
screen paper colours (WP25), removing recent documents (backstage.c), RTF comments (WP28a), line numbers in the
Line Number style. Still open from that report: Emphasis Mark (WP27), Markdown Source view, tracking style
changes (styles carry no tracked change in WP5's model), Delete Previous Sentence. Not checked on an Amiga yet:
the new ribbon items' fit at 640 px (Home's Paragraph group gained a list, View's Window group two buttons).

## Last gaps (branch `gaps2`, 2026-11-18)

WP28e closed the last ribbon command and most cheap section-2 gaps: View › Markdown Source (core/markdown.c
`md_source_doc`/`md_apply_source`, amiga/wp_html.c, main.c `wp_swap_doc`), Insert › Shapes › New Drawing Canvas
(WP20's canvas was there already), Word XML (core/wordxml.c: Flat OPC read and written, Word 2003 XML read, both
through the .docx code), plain text encodings (UTF-8/UTF-16/Windows-1252 detected and kept, UTF-8 by default;
Save As Text asks), Strict Open XML measures (`docx_num`, tools/mkstrict.py), .docm with its VBA project kept
for macro-enabled files only, the .doc reader's bookmarks and comments, Delete Previous Sentence, Options'
initials and Read Aloud voice/speed/pitch. Tests: tests/test_wp28e.c. Ribbon: 512 ✅ · 3 🟨 · 0 ⬜ · 28 ➖.
Not checked on an Amiga: the View tab's new Source group at 640 px (ribbonfit says it fits), Save As Text's
encoding requester, Markdown Source switching, Read Aloud's voice settings (no narrator.device in the emulator).
LibreOffice 24.2 can't open Flat OPC, so Quill's Flat OPC is only checked against the .docx it stands for.

## Emulator check of the merged interface (branch `emucheck`, 2026-11-18)

Everything merged since 0.15 was run for the first time, on FS-UAE (A4000/68040, uaegfx) with the AROS ROM
and its Zune, at 640×480 and on a 1024×768 public screen (a small test program opened it; Quill took
`PUBSCREEN=`), in English and German. Windows were opened with the `CMD=` start argument (the command id),
tabs and buttons with the mouse. Checked: every ribbon tab (English and German at 640, English at 1024), the
Mailings windows (recipients, new list, filter, address block, greeting, rules, match fields, wizard, insert
field, check errors, envelopes, labels, merge to document, preview of merged data from a CSV), References
(caption, AutoCaption, table of figures, mark entry, index, mark citation, authorities; Insert Citation,
Create Source, Source Manager), Compare/Combine, Restrict Editing pane, Protect Document, Encrypt, Options
(General, Proofing, Accessibility with Read Aloud's voice settings), Customize Ribbon, Quick Access
Toolbar, Keyboard, Tell Me, KeyTips, the Developer tab, Phonetic Guide, Two Lines in One, Asian Typography,
Document Grid, Right-to-Left and Asian Options, Asian/complex script fonts, Fit One Page, Markdown Source,
a paper colour, the recent list's x, and a right-to-left document (Hebrew, Arabic shaped, Japanese drawn
with IPAGothic, numbers and brackets in place). The menus: 805 entries, none over Intuition's limits
(`DEBUG=` now logs any). No Enforcer-style hits or GURUs besides the Caption crash below.

Fixed on the branch:
- Insert Caption crashed (bus error in muimaster): `tr_list` ran past two lists without a NULL.
- Six Mailings windows never opened on Zune (no Radio class there): `radio()` falls back to a cycle gadget;
  Labels also read its Print choice with the wrong attribute on MUI. Match Fields (29 rows in a Scrollgroup,
  which that Zune also lacks) is now two pairs to a row and fits 480 lines.
- Review showed two Comments and two Tracking groups: groups with one caption on a tab are joined
  (`put_group`; `tools/ribbonfit.py` models it and fails on two groups with one caption).
- Group captions cut short (Direction, Create, Table of Authorities...) take spare room when squeezed;
  ribbonfit lists those still cut (View's Source and Show, Insert's Header & Footer and WordArt at 640).
- German: Speech and Language were both "Sprache" (Speech is now "Sprachausgabe").
- Options' General pane put the mini toolbar's box above its first heading; Phonetic Guide's Remove was
  MUI's SimpleButton.

Not checked, or seen and left:
- Zune draws frame titles (Filter and Sort, Labels, Merge to New Document) faint, white on the frame: a
  Zune look; check on MUI 3.8.
- Save As Text's encoding requester, Paragraph Tools' list, content control properties and form field
  options (they need a selection or a control at the caret), Compare/Combine and Encrypt actually run,
  Read Aloud speaking (no narrator.device in the emulator), KeyTips with Alt (Alt doesn't reach the
  emulated Amiga), merging to PDF.
- Real hardware still needed: AmigaOS 3.1/3.2 with MUI 3.8 (radio buttons, scroll groups, frame titles as
  MUI draws them), speed of the merged binary on a real 68040, AGA screens, narrator.device.
- How to repeat it: `Quill <document> CMD=<id> DEBUG=<log>` runs one command once the document is open (ids
  are the package enums, from `ID_WP_FIRST_OF(i)` = 4000 + 64 × the package's index in `amiga/ids.h`);
  the log names any dialog whose window couldn't be made.

## Started but not finished (branches with work in progress)

Each is a branch `<name>` on GitHub (it was a git worktree in the original session); the last commit on each is a
"WIP" commit of whatever was on disk when work stopped. To continue: `git switch <name>`, `git merge master`,
build, finish the package as its entry in the gap document describes, test, merge into master.

| Branch | Package | Commits ahead | State |
|---|---|---|---|
| protect | WP6 Compare/Combine, WP7 Restrict Editing + encryption, WP28d .doc reader | 22 | finished, master merged in, ready to merge: encryption checked both ways with LibreOffice 24.2 and msoffcrypto-tool; Restrict Editing ✅ with WP16's forms (`sdt_form_at`, `sdt_forms_protected`) and sections' `w:formProt`; .doc read 🟨 (no pictures, comments, bookmarks) |
| cite | WP3 citations and bibliography | 9 | merged into master (WP3 done: 16 citation styles, Source Manager, bibliography field) |
| refs | WP2 captions, table of figures, index, authorities, TOC as a field | 6 | merged into master (WP2 done: captions, table of figures, index, authorities, TOC field) |
| custom | WP26 Options panes, Customize Ribbon/QAT/Keyboard, command search, KeyTips, ribbon group collapsing at 640 px | 9 | merged into master |
| controls | WP16 content controls, Developer tab, legacy form fields | 7 | merged into master |
| mailings | WP4 mail merge, envelopes, labels | 5 | merged into master |
| intl | WP27 right-to-left (bidi) and East Asian | 5 | finished on the branch (all WP27 lines ✅, see the gap document), ready to merge; ribbon fit at 640 px and drawing of Arabic/CJK not yet checked on an Amiga |

## Not started

- **WP30 more interface languages** (Dutch, Swedish, Danish, Portuguese first; Latin-2 later): do it last,
  after all strings are in. Rows live in `tools/lang/wp*.py`; `tools/mklang.py` and `tools/langcheck.py`.

## Integration fixes to make before a release

1. **settings.xml element order**: done. docx.c's `docx_write_settings_ext` is the one place; in slot 1 it writes WP23's attachedTemplate group, WP4's mailMerge, WP5's revisionView/doNotTrack*, then WP7's documentProtection, as CT_Settings orders them (tests/test_wp7.c `settings_order`).
2. **settings.xml.rels**: done on the `mailings` branch: packages add settings.xml's relationships with
   `docx_out_settings_rel` (core/docx.h) and docx_save writes the part once (WP23's attached template and WP4's
   data source both kept). That branch also writes WP23's slot-1 settings before WP4's and WP5's (schema order); `protect` added WP7's documentProtection to the same single writer (`docx_write_settings_ext`), tested by `settings_order`.
3. **Ribbon width**: fixed by WP26 (`custom` branch): groups collapse to one button from the right, so every tab
   fits 618 px (a 640 window) in all five languages; `python3 tools/ribbonfit.py` checks it after a package adds
   groups. Commands that packages put only in menus for lack of room can now go on the ribbon.
4. **WordArt scheme colours** use the default Office theme; switch to the document's (`core/doctheme.h`).
5. **Gap document totals**: after each merge run `python3 tools/gapcount.py docs/wordcraft-gap.md --write`
   (or recount by hand); helpers only updated their own lines.
6. Then: README "New in 0.15", version strings (amiga/main.c, tools/Install-Quill), emulator check of the
   merged binary, package with the usual certificate check (search the package for certificate text and for certificate/key files; nothing from the sandbox CA may ship).

## Things learned (pitfalls)

- vbcc: `memchr` misses bytes above 0x7F passed as an int (use a loop or a `(char)` cast); inline
  `floor`/`ceil` with an FPU go through 32-bit integers; `%.*s` with precision 0 prints everything; -O2 has
  produced invalid `lea dN,aN` instructions (rewrite the loop). The full vbcc build now takes about 10 minutes.
- vbcc -O2 also read `tab->groups` and `tab->n` wrongly through a `const Tab *` kept across the ribbon's
  caption loop in `draw_all` (groups 0x6, n 2076 while `tabs[d->tab].groups` was right), so every group
  caption was drawn from low memory: garbage under each group, the same in every language. First seen on
  AmigaOS 3.1.4 with MUI 3.8 under Copperline (2026-12-30; it was there before too, unnoticed on AROS).
  Fixed by indexing `tabs[t]` each time. When an Amiga screen shows garbage where a static string belongs,
  log the pointers with `DEBUG=` before suspecting the font or the drawing call.
- Quill is built without FPU code: doubles go through mathieeedoubbas.library (opened in
  amiga/wp_chartkeep.c). AROS's version compares large negative doubles wrongly.
- Private code points used as marks in the text: fields U+104000–U+10BFFF, equations U+10C000+, plus the older
  comment marks; writers for other formats must skip code points ≥ U+F0000 they don't model.
- Mask bits taken in CharFmt: 0x80, 0x10000000–0x40000000 (WP9), 0x04000000 CM_LANG, 0x02000000 CM_NOPROOF.
- The emulator (in the original session) was shared: always took a lock file first, keep sessions short; Alt key
  combinations don't reach the Amiga in this FS-UAE setup; Execute can't make temp files (put commands in the
  startup-sequence). Running ~15 helpers at once (each compiling with ASan) is likely what restarted the
  container: keep to about 8.
- Rule reminders: no `rm -f`/`rm -rf` (move aside), no printing, no MCP or network control (ARexx is the scripting: core/rexx.c, docs/arexx.md), no network features,
  menus alongside the ribbon, Quill's own icons, all strings translated (DE/FR/ES/IT), fit 640×480.
