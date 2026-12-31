# Quill: a word processor for the Amiga

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20me%20a%20coffee-farsonic-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/farsonic)

Quill 0.16-test6 is a native word processor for AmigaOS with a MUI interface. It reads and writes Word documents (.docx) and lays them out the way Word does. It is written in C for a 68040 or better with plenty of RAM. Its design and look follow WordCraft, an open-source word processor in Rust (see "Why C, not a port").

![Quill with the Welcome template](docs/quill-home.png)

## Drawing and ink (work package 20)

- **The Draw tab:** Select, Lasso Select, an eraser (whole strokes, or just the bits under it), a black, red and blue pen, a pencil and a highlighter, Add Pen (pens of your own, under My Pens), Thickness and Color. Drag on the page (Print Layout) to draw: the stroke shows as you draw and is then smoothed into an ink object floating on the page. The highlighter lies behind the text, so the text shows through. Esc puts the pen down.
- **Ink to Shape:** turn it on and strokes that look like a line, an arrow, a rectangle, an ellipse, a triangle, a diamond or another polygon become that shape; Convert does it to strokes chosen with the lasso. **Ink Replay** draws the ink again in the order it was drawn; **Hide Ink** and **Delete All Ink** are on the Review tab.
- **Drawing canvases:** Draw › Drawing Canvas (or Insert › Drawing Canvas) puts one in the text; shapes are added from its right-button menu, ink drawn on it goes into it, and it moves as one. Word's canvases (wpc:wpc) are read and written.
- **In Word files** ink is saved as freeform shapes (a:custGeom), which Word and LibreOffice show, and Word's own freeform shapes now come in. Word's own ink (InkML) is drawn and kept as Word wrote it.

## Character and paragraph formatting (work packages 9 and 10)

- **Text effects:** hidden text (shown, with a dotted line under it, only while formatting marks are on, and left out of PDFs), outline, shadow, emboss and engrave, a colour for the underline of its own, and character shading kept apart from the highlight. They are in the Font window, the Font group's Text Effects list, the Format menu and the right-button menu, and go to and from Word. Word 2010's other text effects (glow, reflection, gradient fills), ligatures and number forms are kept through a save.
- **Enclosed characters:** one or two characters in a circle, square, triangle or diamond, saved as Word saves them (an EQ field).
- **Paragraphs:** Distributed alignment (Ctrl-Shift-J), Add Space Before (Ctrl-0) and Remove Space After, a Horizontal Line, Hanging Indent (Ctrl-T, Ctrl-Shift-T), and lists to choose from on the Bullets and Numbering buttons, with Define New Bullet and Define New Number Format (01, 1st, One, First as well).
- **Sort Text:** by up to three keys, whole paragraphs or fields between tabs or commas, as text, numbers or dates, either way round.
- **Characters:** nonbreaking spaces (Ctrl-Shift-Space, a degree sign with formatting marks), nonbreaking hyphens (Ctrl-Shift-minus) and optional hyphens (Ctrl-minus, shown only where a line breaks); lines now break after an ordinary hyphen. The Symbol window has every character the screen can show, any character by its code, the recently used ones and a page of special characters.
- **Clipboard:** a Paste Special window, Copy and Paste Formatting (Ctrl-Shift-C, Ctrl-Shift-V), and the Clipboard pane beside the page with the last 24 things copied.

## Proofing and languages (work packages 8 and 31)

- **Spelling and grammar:** **Review > Spelling & Grammar** (F7) goes from mistake to mistake: words its language's dictionary doesn't know, and in English text grammar: a word twice, "a" or "an" by sound, a sentence starting with a small letter, spaces round punctuation, two spaces, commonly confused words ("could of", "their is", "more then"), and if you like passive voice and wordy phrases. French, Spanish, Italian and German text has rules of its own too (French's no-break space before ; : ! ? and inside « », its elisions such as "si il"; Spanish's ¿ and ¡ and "a el"; Italian's "qual'è", "un pò", "perchè"; German's "seid gestern" and "das selbe"), and Portuguese, Dutch, Swedish, Danish and Norwegian the rules all of them share. Grammar is marked as you type with a blue double line (style with a dotted one); both kinds of marks can be switched off (**Review > Proofing**). The right-button menu offers the grammar suggestion too.
- **Thesaurus:** **Review > Thesaurus** (Shift-F7) and **Synonyms** on the right-button menu, from an English thesaurus made from Princeton's WordNet (36,834 words); a thesaurus in LibreOffice's format for another language (`Dict/th_de_DE.dat`) is used for text in that language.
- **AutoCorrect:** typing "teh " gives "the ", "(c)" gives ©; TWo INitial CApitals, the first letter of sentences and table cells, names of days and words typed with Caps Lock on by mistake are put right. **AutoCorrect Options** has the list (add your own; **AutoCorrect** on a misspelt word's menu adds one) and the exceptions. Each correction is an undo step of its own.
- **AutoFormat as you type:** "smart quotes", dashes, ½, 1st, `* ` and `1. ` starting lists, a line of `---` (or `===`, `___`) becoming a border, web and mail addresses becoming links, *bold* and _italic_. **Format > AutoFormat Now** does it to the selection or the whole document.
- **Read Aloud:** **Review > Read Aloud** reads the selection, or from the caret on, through translator.library and narrator.device (Workbench 1.3 and 2.0 had them), selecting each sentence as it is read; click again to stop.
- **Languages:** each piece of text has a language, read from and written to Word files. **Review > Language > Set Proofing Language** marks the selection (or what you type next) as being in a language, or as not to be checked, and **Set As Default** sets the language of text that has none. The status bar shows the language at the caret; click it to change it. Spelling uses Quill's British English list, or for any language a Hunspell dictionary put in the `Dict` drawer (`de_DE.aff` and `de_DE.dic`, as LibreOffice and Firefox ship them; Quill reads their affix rules, compounds and suggestions itself). Hyphenation follows the language too: German, French, Spanish, Italian, Portuguese, Dutch, Polish, Russian and Turkish come with Quill.

## Since 0.16-test4: closing the last gaps (not released yet)

- **Lists** number in every format Word knows: besides 1, a, i and words, Russian and Hebrew letters and numerals, Arabic, Thai and Hindi letters, the Japanese, Chinese and Korean numerals (digits, counting and legal forms), ①, ⑴, ⒈, full-width digits, hexadecimal, *, †, ‡, § and "- 1 -", kept by name in .docx, .doc, .rtf and .odt.
- **Tabs:** 16 tab stops a paragraph (8 before); Word's positional tabs (a page number against the right margin in a header, say) are placed where they align.
- **Indents in characters** (East Asian documents) are read against the body text's size.
- **Page background picture:** Design > Page Color > Fill Effects: Picture... puts a picture behind every page, tiled or stretched, on the screen and in PDFs; Word's are read and written back.
- **Ligatures and figures:** Home > Text Effects and Typography's Standard Ligatures, Old-style, Lining, Tabular and Proportional Numbers (and Word's stylistic sets) now change the letters in PDFs and printouts where the font has them (Carlito, the Calibri stand-in, has fi, ffi, old-style figures and more), and the text is measured with them; Kerning for fonts (Font window) kerns letter pairs.
- **Navigation pane:** headings with headings under them have a triangle that collapses them; the right-button menu over a heading has Promote, Demote, Expand, Collapse, Expand All and Collapse All.
- **Pasting from other programs:** RTF or HTML another program put on the clipboard is pasted with its formatting, and a picture (an ILBM from a paint program) as a picture.
- **Tagged PDF:** exported PDFs carry their structure (headings, paragraphs, tables) for screen readers and reflowing readers; Export Options can turn it off.
- **Region:** File > Options > Advanced > Region (Automatic follows the Locale preferences) decides the paper new documents start on, the units and the decimal mark in the dialogs ("2,54 cm").
- **Word 6.0 and Word 95 documents** (.doc) open: text, styles, formatting, fonts, tables, sections, headers, footers and notes.
- **Tracked style changes:** changing a style while Track Changes is on records the change (in the Reviewing pane, accepted or rejected like the others, and kept in the .docx).
- **Alignment guides:** a picture or shape being moved is caught by the page's edges, centre and margins and by other objects, with dotted guides; Alt moves it freely, and File > Options > Advanced turns them off.
- **WMF and EMF pictures** (Windows metafiles: what Office uses for clip art, equations' pictures and embedded objects) are drawn by Quill itself, in Insert > Picture, in .docx files and in RTF; they are kept as PNG pictures.
- **Embedded objects** (a workbook or a file inside a Word document) show their picture and are saved back whole; Edit > Save Embedded File As (also on the object's right-button menu) writes the file they hold.
- **VML pictures and shapes** (from older Word versions) are read: pictures, rectangles, ovals, lines and arrows, polylines, curves, arcs, Word's other shapes (by type, or their outlines worked out from VML's formulas) and text boxes, with their fills, outlines and wrapping; VML groups come in as groups, and Word 2000-2007's WordArt as WordArt.
- **Elbow and curved connectors** in documents are drawn, and Insert > Shapes inserts them (with or without an arrow).
- **Shapes:** 80 more of Word's presets (cube, can, smiley, bevel, brackets and braces, arcs, frame, donut, the maths signs, action buttons, line callouts, gears, more flowchart symbols, curved and circular arrows, ribbons, scrolls, sun, funnel...), arrowheads at either end of lines in Word's six kinds and nine sizes, line caps, and the shapes' adjustments (an arrow's head, a rounded rectangle's corners, a callout's pointer) read and written.
- **Fonts embedded in a document** (Word's Save fonts in the file) are used while it is open and kept when it is saved; the font table, latent styles and the settings Quill doesn't use (proof state, drawing grid, document variables...) are kept too.
- **Tables in headers and footers** are tables (laid out in their cells, with fills and lines), not just their text.
- **Paragraph marks inserted or deleted** while tracking changes are kept, listed and accepted or rejected (joining the paragraphs).
- **Paragraph marks' own formatting** (and a tracked change to it) is kept through a save and accepted or rejected with the rest.
- **Parts other programs leave for Word to import** (`altChunk`: HTML, RTF, text or a whole Word document inside a .docx, as web applications write them) are read and put in where they stand; Word 2010's and 2013's own settings are kept.
- **Tracked table and section changes** another reviewer made in Word (a table's, row's or cell's properties, a section's page and columns, inserted rows and cells, merges) can be rejected as well as accepted: Quill puts the old properties back. Tables inside a header's table cells are tables too.
- **Restrict Editing's exceptions** in headers, footers and around table rows are kept.
- **Pictures, shapes and text boxes in Word 97-2003 files** (.doc), in the text and floating, are read, with pictures' cropping and borders; so are comments' dates and numbering that restarts or changes a level part way (in .docx files too: Word's numbering instances and level overrides).
- **Text effects:** Word's 3-D contour round letters (a band of colour) is drawn on the screen and in PDFs and kept, as the other text effects (fill, outline, shadow, glow, reflection, bevel) have been.
- **List numbers and bullets** take the paragraph's formatting (its style, its paragraph mark's own, the list level's font), as Word does, not the first word's: an item starting with `code` no longer gets a Courier number or a small bullet (0.16-test4 report, issue 12).
- **Cut, Copy and the whole system slow after Quill started:** building the menus wrote past the end of a block and spoilt the system's free memory list, so every program's use of RAM: and the clipboard took seconds (and memory could go wrong) until a reboot. Fixed; `MEMCHECK=1` with `DEBUG=` checks the lists while Quill runs.
- **Tab stops over ARexx:** `SETPARAGRAPH TABS="R16cm/DOT,C8cm,L2in"` (left, centre, right or decimal, in twips or with units, with a leader) and `HEADER`/`FOOTER ... TABS=`; GETFORMAT gives them back. The Header and Footer styles, when Quill makes them, are Word's: a centre tab in the middle and a right tab at the right margin, so "title, Tab, Tab, page" lines up (0.16-test4 report, issue 13).
- **A style's change reaches paragraphs made later:** a table of contents' title (TOC Heading, based on Heading 1) and a heading split with Return keep the page break before their style gives them, at once rather than after saving and opening the file again (issue 14).
- **Tables from Markdown and web pages** take the whole text width as a share of it (Word's `tblW` in per cent, read and written), so they fit A4 and Letter alike; a table as wide as the text follows a change of paper or margins. With no Locale preferences saved, Automatic region now means A4 and centimetres rather than locale.library's built-in United States, and `DEBUG=` logs the paper chosen (issue 15).
- **Speed and memory:** see docs/performance.md; laying out, typing, Cut and Redo on long documents, saving .docx and PDF export take much less time, and a long document takes about a quarter of the memory it did.

## Since 0.15: Set As Default and more from WordCraft (not released yet)

- **Set As Default:** the Font, Paragraph and Page Setup windows have a Set As Default button, and Modify Style's "New documents based on this template" works without an attached template. The formatting goes to this document only or to the Normal template, `Normal.dotx` beside Quill, which every new blank document now starts from (a Word template, so it can also be edited in Quill or Word). **Format > Reset Default Formatting** (also in File > Options > Advanced) deletes it.
- **Comments:** the Review tab's Delete button has a list: Delete, Delete All Comments in Document, Delete All Resolved Comments (also in Review > Comments).
- **References > Update Generated Lists** brings every table of figures, index, table of authorities and bibliography up to date at once (not the table of contents).
- **Paste as Nested Table** (the Paste list, Edit > Paste Special): copied table rows go into the cell at the caret as a table of their own.
- **Paste spacing:** words pasted right after a full stop, question or exclamation mark get the space that was missing (File > Options > Advanced turns it off).
- **Heading numbering:** Multilevel List adds 1, 1.01, 1.01.01 and the statute style 1, 1(a), 1(a)(1).
- A new table's cells take the font and size set where it was inserted; text files keep footnotes and endnotes ([1] in the text, the notes after it); PDFs of a titled document show the title in the reader's window.

## Since 0.15: what WordCraft has that Quill hadn't, and every command tested (not released yet)

- **LaTeX:** File > Save As LaTeX... writes a .tex file (sections, emphasis, links, lists, quotes, tables, footnotes, equations in TeX's own notation, the title and author for hyperref); Open reads one back, equations included.
- **Mail merge** takes recipient lists from OpenDocument spreadsheets (.ods) and Excel 97-2003 workbooks (.xls) too.
- **Pictures:** WebP files can be inserted (kept as they are, saved in a .docx as PNG).
- **Wrapping:** text can wrap on one side of a floating object only (left, right or the wider side), and wrap-through is kept; an object's alternative text has a title as well as a description (the Layout window).
- **Tracked changes** are dated in local time and in UTC (`w16du:dateUtc`), as WordCraft and Word write them.
- **Options:** ignore words in UPPERCASE and Internet and file addresses when checking spelling; a Custom Dictionary window for the words you added; remove personal information from the file's properties on each save; formatting marks shown one by one (tabs, spaces, paragraph marks, hidden text) even with Show/Hide off; Read Aloud can skip citations; the File page when Quill starts; a zoom for documents opened; how many recent documents are listed; the personal templates folder.
- **The File page's recent list** has a Copy path button beside each document.
- **The menus** now offer every ribbon command (a ribbon list as a menu item with its entries under it), follow a change of interface language at once, and the right-button menu has Paste Options, AutoFit and Distribute in tables, and Remove Table of Contents.
- **Keys:** Shift-F1 opens the Style Inspector, Ctrl-Alt-Space reads aloud; a double-click on the Format Painter keeps it on until Esc.
- **Testing every command:** the editing commands run natively (core/edit.c, tests/test_wp_cmds.c), `tools/cmdcheck.py` checks that every ribbon button, menu item, right-button menu item and dialog button reaches a handler with its words in all five languages, and Quill's `CMDS=` start argument runs a list of commands one after another on an Amiga, logging every window and requester (`tests/amiga/runall.py` drives it in Copperline). See "Testing every command" in CLAUDE.md.

## New in 0.15: closing the gap with WordCraft

Quill 0.15 now has 432 of WordCraft's 531 ribbon commands (0.14 had 236); docs/wordcraft-gap.md lists them one by one, and NEXT.md what is still to come. New: fields (Insert Field, Update, field codes; Zotero/Mendeley fields kept), threaded comments and markup views, tracked formatting changes and moves, character effects and more paragraph tools, advanced Find/Replace and Go To, equations (read, laid out, drawn, edited in place with the Equation tab), charts and SmartArt (kept, drawn, inserted and edited), picture corrections and effects, more shapes, icons and linked text boxes, WordArt and signature lines, the Draw tab with ink and canvases, table styles editor, Quick Tables and drawing tables, columns/page setup/page borders/picture watermarks, footnote options, AutoSave/recovery/version history/properties/accessibility, outline view and window commands, Office themes and the Styles pane, templates and building blocks, grammar/thesaurus/AutoCorrect and per-run proofing languages with Hunspell dictionaries, RTF/ODT/HTML/Markdown files, and PDF export with subset fonts, Unicode text, links and bookmarks, plus page images.

## New in 0.14: arranging, bookmarks, page numbers and the Design tab

These come from comparing Quill with WordCraft's Home, Insert, Draw, Design and Layout tabs.

- **Arranging floating objects** (pictures, shapes, text boxes and groups):
  - **Bring Forward** and **Send Backward** put the selected object in front of or behind the one next to it. Their arrows offer **Bring to Front** and **Send to Back**. Each is one undo step.
  - **Align:** with one object chosen, lines it up with the margins (left, centre, right, top, middle, bottom). With several chosen (Shift-click), lines them up with each other, or **Distribute Horizontally** and **Vertically** spaces them evenly.
  - **Selection Pane:** a window listing every floating object, page by page, the topmost first. Choose one to select it, or move it up and down the stack from there.
  - They're on the **Layout** tab (a new **Arrange** group, with Position, Wrap Text, Group and Rotate) and on the **Picture Format** and **Shape Format** tabs. The stacking order is read from and written to .docx files and kept in PDFs.
- **Bookmarks and cross-references:**
  - **Insert > Bookmark** names the selected text, or the caret's paragraph, so you can come back to it. The Bookmark window lists them, and adds, removes and goes to them.
  - **Insert > Cross-reference** types a reference to a bookmark or a heading: its text, or the number of the page it's on. The page number keeps itself up to date as the document changes. Ctrl-click a reference to go there.
  - Links to a place in the document (`#name`) now work: Ctrl-click one and Quill goes to that bookmark.
  - Bookmarks and REF/PAGEREF fields are read from and written to .docx files.
- **Page numbers and cover pages** (Insert tab):
  - **Page Number** puts the number at the top or foot of every page, left, centre or right, or "Page 1 of 3" at the foot. **Format Page Numbers...** chooses 1, 2, 3, a, b, c, A, B, C, i, ii, iii or I, II, III, and the first number. **Remove Page Numbers** takes them out again.
  - **Cover Page** puts a title page before the text in one of three designs (Simple, Banded and Side Line), with the document's title, a subtitle, your name and today's date to type over. Choosing again swaps the design. **Remove Current Cover Page** takes it out.
- **The Design tab, reworked:**
  - **Themes:** eight looks (Quill, Amiga, Workbench, Boing, Kickstart, Paper, Lagoon and Velvet). Each sets the style set, the fonts and the heading colours together, in one undo step. The list shows each one's title and heading in its own fonts and colours.
  - **Colors:** eight colour sets for the headings, title and subtitle.
  - **Style Set:** the list now shows each set's title and heading, as they'll look.
  - **Page Color:** a colour behind every page. It shows on the screen and is saved in .docx files and PDFs. **More Colours...** picks any colour.
  - **Set as Default:** new blank documents start with this document's style set, fonts, paragraph spacing and colours. The choice is kept in Quill.prefs.
- **Home tab:**
  - **Underline** is a split button. A click underlines. The arrow offers double, thick, dotted, dashed and wavy underlines, words only, and **More Underlines...** (the Font window). Each kind is drawn in the list.
  - **Character Border:** a thin box round the selected characters (also on the Format menu). It's saved in .docx files and drawn in PDFs.
  - The ribbon still fits a 640-pixel-wide screen. Icon buttons are two pixels narrower when space is tight, and the small buttons show their labels whenever the window has room.
- Enclosed characters (a letter in a circle) came later: see "Character and paragraph formatting" above.
- **Bugs fixed:** line numbering started from 1 even when a document asked for another first number.

## New in 0.13: links, right-click menus and the missing pieces

- **Hyperlinks.** Select some text and choose **Insert > Link** (the ribbon's Links group, or the Insert menu) to make it a link to a web page, an e-mail address or a place in the document (`#name`). "www.amiga.org" becomes "https://www.amiga.org" and an address with an @ in it becomes "mailto:". Links are blue and underlined, in Word's Hyperlink style. Rest the pointer on one and its address shows on the status bar. **Ctrl-click** opens it with openurl.library (and your web browser). Without openurl.library, Quill tells you where the link goes. Typing at the end of a link doesn't make it longer. Links are read from and written to .docx files, including the field form that LibreOffice and older Word versions write, and they are kept as clickable links when you export a PDF.
- **Right-click menus:**
  - **On a misspelled word:** the suggestions, then **Ignore All**, **Add to Dictionary** and **Spelling...**
  - **On a picture, shape or group:** Cut, Copy and Paste; **Edit Text**; **Format...**; **Wrap Text** and **Rotate** as submenus; **Size...**; **Crop...**; **Group** and **Ungroup**; **Alt Text...**
  - **On text:** Cut, Copy and Paste; **Font...** and **Paragraph...**; in a table, **Insert** and **Delete** submenus with Merge, Split and Table Properties; **New Comment**; **Select All**
  - **On a link:** **Open Link**, **Edit Link...**, **Copy Link Address** and **Remove Link**
- **Pieces that were missing, found by going through WordCraft's ribbon tab by tab:**
  - **Save** joins Undo and Redo at the right end of the tab strip.
  - **Split buttons.** Paste, Find, Header, Footer and Table of Contents each work at a click on the button. A click on the arrow opens a list:
    - **Paste:** keep the source formatting, merge it or paste the text only
    - **Find:** **Go To**, for a page by its number (also on the Edit menu)
    - **Header** and **Footer:** **Remove Header** and **Remove Footer**
    - **Table of Contents:** **Remove Table of Contents**
  - **Insert > Blank Page.**
  - **References > Add Text** puts the caret's paragraph in the table of contents at level 1, 2 or 3, or leaves it out.
  - **Select Sentence** and **Select Paragraph** in Home's Select list.
  - **Next List Level** and **Previous List Level** in the multilevel list menu.
  - **Inside Borders:** a line between paragraphs, in the paragraph Borders list.
  - **Drop Cap Options...**: where the letter goes and how many lines it covers, from 1 to 10.
  - **Line Numbering Options...**:
    - the first number
    - how far from the text
    - every how many lines
    - whether numbering restarts each page or each section, or runs on
  - **Colours:** six more colours in the font colour list. The font, pen, shading, fill and outline lists end with **More Colours...**, which opens MUI's colour wheel if Coloradjust.mui is installed, or red, green and blue sliders if it isn't.
  - **Paper and margins:** A3, A6, B5, Executive and Tabloid paper, plus a "roomy" margin preset (3.17 cm at the sides). **More Paper Sizes...** and **Custom Margins...** open Page Setup.
- **Bugs fixed:**
  - A drop cap on a paragraph shorter than the cap (a one-line title, say) was drawn too far down, over the next paragraph.
  - Counting by more than one line could make line numbers skip after a widow was moved to the next page.

## New in 0.12: several documents, help and speed

- **Several documents at once.** Each document has a window of its own, with its own ribbon, rulers, navigation pane and status bar. **New** (Amiga-N, or a template on the File page) always opens a new window. **Open** and the recent documents use a new window too, unless the window you're in holds an untouched blank document, which the file then takes over (as Word does). Opening a file that's already open brings its window to the front. **File > Close** (Amiga-W, or the window's close gadget) closes one window, asking first if there are unsaved changes. **Quit** goes through every window. **File > Next Window** (Amiga-`) cycles through them. Up to eight documents can be open at once. The Find, Font, Styles and other windows work on whichever document you're in.
- **Undo and Redo in the ribbon:** two buttons at the right end of the tab strip, always there whatever tab is showing. They grey out when there's nothing to undo or redo.
- **Help bubbles with more to say.** Rest the pointer on a ribbon tool and its bubble shows the name in bold, the keyboard shortcut if it has one, and a sentence or two on what it does. Tools that show only an icon are no longer a puzzle. The status bar (page, word count, Focus, view buttons, zoom), the navigation pane (close box, search, tabs) and the rulers have bubbles now too. On the rulers they say which marker is under the pointer (first-line, left or right indent, a tab stop, a table's column edge) and what dragging it does. All of them are in German, French, Spanish and Italian as well.
- **Spelling, checked over:**
  - **Better suggestions:** they are now ranked by how people actually mistype. A doubled or missing double letter ("speling", "Thiss") comes first, then two letters swapped ("tset"), a letter left out ("cheker"), a neighbouring key or the wrong vowel. Very common words get a small push. Before, the first word found came first, so "speling" offered "spewing" ahead of "spelling".
  - **Change to:** the Spelling window has a **Change to** field. It holds the chosen suggestion and can be edited, or you can type your own word when nothing in the list fits.
  - **Greyed buttons:** the buttons grey out when the check is complete.
- **Faster scrolling and caret movement, with the blitter.** Moving the caret no longer redraws the page at all: only the caret moves. When the view scrolls by less than most of a screen, the picture already drawn is moved with `ScrollRaster` (the blitter on the Amiga's own chips, the graphics card's blitter under Picasso96 or CyberGraphX), and only the newly exposed strip is drawn. In the test below, 90 cursor key presses through a long document cost 6 strip drawings and 4 full drawings (55 ticks in all) instead of 84 full drawings (909 ticks). Anything that depends on the caret's place, such as the word being typed not being underlined yet, is brought up to date with one full drawing once you pause.
- **A bug fixed in multilevel lists:** the Legal style's ninth level ("1.1.1.1.1.1.1.1.1.") overflowed its label and could corrupt memory.
- **A bug fixed in Modify Style:** after the window had been opened a few times, its Font field could no longer be made (so the window failed to open), and picking a font could touch a field that was already gone.
- **Comments for developers.** Every function in the source has a comment saying what it is for, what it returns and what to watch out for: units, memory ownership, undo, and the MUI and Intuition background a newcomer needs.

## New in 0.11: pictures and angles

- **Turning by any angle:** select a picture, shape or text box and drag the **round handle** above it to turn it. An outline follows the pointer; hold **Shift** to turn in steps of 15 degrees. **Rotate > More Rotation Options** takes an exact angle in degrees (the Size tab of the Format window). Objects turn round their centre, and text wraps round where they are once turned. Sizing a turned object stretches it along its own sides.
- **Turned pictures** are drawn turned on the screen, with their border, and go into PDFs turned. Text in shapes and text boxes stays upright for now, on the screen and in PDFs (Word turns it with the shape).
- **More shapes,** 24 in all. New: pentagon, hexagon, octagon, parallelogram, trapezoid, right triangle, left, up and down arrows, plus, heart, speech bubble, chevron, pentagon arrow and four-point star. They are read from and written to Word files as Word's own preset shapes.
- **Groups:** click one floating object, then **Shift-click** others (each gets a dotted frame), and choose **Group** on the Picture Format or Shape Format tab. The group moves, sizes, turns, wraps and is copied as one object. **Ungroup** takes it apart, each object where it was and wrapping as it did. Groups from Word files (wpg:wgp), groups inside groups, and pictures in groups are read, shown, exported to PDF and saved.
- **Tight wrapping round the outline:** with **Tight**, text runs round a shape's own outline (a heart, a star, a turned rectangle) instead of its box. For a picture, Quill finds the outline itself by looking for where the picture differs from its corners' background colour, so text runs round a cut-out figure. Word's wrap polygons (wp:wrapPolygon) are read and written, so the outline is kept between Quill and Word.
- **The view keeps still** when an object is selected: it shows the object, not the place in the text it is anchored to.
- **Not yet:** editing the text of a shape inside a group (ungroup it first), drawing canvases, Word's rarer preset shapes (they still come in as rectangles), and turned text on the screen.

![A picture turned by 75 degrees with the text wrapping tightly round it, and a heart the text runs round](docs/quill-angles.png)

## New in 0.10: page furniture

- **Headers, footers, notes, comments and text boxes are edited in place** with full formatting: fonts, styles, colours, paragraph settings, tab stops, lists, pictures and fields. Everything that works on the main text works here too: the ribbon, menus, Font and Paragraph windows, find, spelling, and undo. The story takes the main text's place on the page, at its own width, with a tab saying what it is. **Close** (or Esc) goes back to the text where you left it; **Discard Changes** leaves the story as it was.
- **To edit a header or footer,** double-click it on the page, use **Insert > Header / Footer**, or press **Amiga-H**. To edit a footnote, double-click it at the bottom of the page. To edit a comment, double-click its balloon. To edit a text box's text, double-click the box or use **Edit Text**. **Insert Footnote** puts in a new note and opens it for editing.
- **The Header & Footer tab** (while one is edited) has:
  - the header and footer of the page, and the previous or next section's
  - page number and number-of-pages fields, the date and pictures
  - **Different First Page** (for each section) and **Different Odd & Even Pages**
  - **This Section's Own**, to give a section its own headers and footers instead of the document's
  - **Page Setup** for the distances from the edge
- **Page fields** are shaded grey while edited, and can go in the text too (they show the page they are on).
- **Sections with their own page setup:** each section can have its own paper size, orientation, margins, and header and footer distances. A landscape page can sit among portrait ones. Pages of different sizes are shown, exported to PDF and saved each at their own size.
- **Layout > Page Setup** sets the size and margins exactly, for the whole document or for the caret's section. With more than one section, the Margins, Orientation and Size choices change only the caret's section.
- **Sections' own headers and footers, and first pages, are read and written as Word keeps them,** including Word's "link to previous". A section without a reference has the one before's, and a first-page header or footer can be on each section's first page.
- **Pictures in notes and comments** are saved too.

## New in 0.9: font hinting

- **Sharper small text** in the fonts Quill draws itself (installed fonts without a font engine, and the font list's previews). Quill hints them its own way, from the outlines, so it works for TrueType and OpenType alike. Each font's alignment zones (baseline, x-height, capitals, ascenders, descenders) are measured from its letters and moved onto whole pixel rows, flattening overshoots at small sizes. Straight stems are moved onto whole pixels with an even width, and the rest of each letter follows between them. Stems come out even, letters sit on one baseline and reach one x-height, and crossbars land on a single row.
- **Dropout control:** a stroke thinner than a pixel, which would fall between two pixels and vanish, keeps its strongest pixel.
- Fonts Quill makes itself are built faster: a font of usual size is read at once rather than glyph by glyph, and the arithmetic stays in 32 bits.
- **Variable OpenType fonts (CFF2)** are drawn at their default design. Variable TrueType fonts already were. PDFs name CFF2 fonts rather than embed them, as PDF readers don't take them.
- `hinting=off` in `Quill.prefs` turns hinting off.

## New in 0.8: fonts, part two

- **OpenType fonts (.otf):** fonts with CFF outlines, the kind most OpenType fonts are, now work like TrueType ones. Quill reads their outlines itself (Type 2 charstrings, with their subroutines, and CID-keyed fonts too), lays documents out with them and embeds them in PDFs (as OpenType, PDF 1.6).
- **Font collections (.ttc):** every face in a collection is found and can be used. A PDF gets the face it uses, taken out of the collection, rather than the whole file.
- Installed fonts are found in `FONTS:_otf` and `FONTS:_ttc` too, and through `.otag` files naming a face of a collection. `Quill.fontcache` is rebuilt once for the new format.
- **Bold and italic in PDFs** for a family without such faces: the regular face, stroked to make it bold and slanted to make it italic, as the screen shows it.
- **Font licences:** a font whose licence doesn't allow embedding ("restricted", or bitmaps only) is no longer put into PDFs; the PDF names it, and a reader uses its own font instead.
- **Dark dialogs:** in the dark theme, the dialogs are dark too, with Quill's own labels, headings and buttons. (MUI's string, cycle and checkbox gadgets keep the colours set in MUI's preferences.)

## New in 0.7: fonts and interface

![The font list, each family in its own face](docs/quill-fonts.png)

- **Every installed TrueType font:** Quill finds the fonts installed in FONTS: (those with a `.otag`, as FTManager, ttf.library's tools and AATextManager install them, and the files in `FONTS:_ttf`). Documents using them are laid out with their own widths, drawn on screen in them, and exported to PDF with them. What each file is gets remembered in `Quill.fontcache`, so only new or changed fonts are opened at the next start.
- **On screen, two ways:** a font installed with a `.font` file is drawn through diskfont.library and the system's font engine (hinted, and smoothed by AAText). Otherwise Quill draws it itself, from the font's outlines, with a TrueType renderer of its own. A family without a bold or italic face gets one made from the regular face.
- **A font list with previews:** the ribbon's font list shows every family in its own face. It lays out in columns when there are more fonts than fit down the screen. The Font and Modify Style windows have a field with the same list, where you can also type any family name.
- **Dialogs in Quill's style:** Find, Paragraph, Font, Tabs, Spelling and the other windows use Quill's interface font and the ribbon's colours, with flat buttons and plain section headings instead of MUI's engraved frames. (In the dark theme they keep MUI's colours, so MUI's own gadgets stay readable.)

## New in 0.6.1

- **Fonts on real AmigaOS, fixed properly:** Quill now reads its screen fonts' files itself and puts them in chip memory, with neither LoadSeg() nor diskfont.library involved. Both had failed on some real Kickstarts (an A1200 under FS-UAE among them), so Quill fell back to the system font. If its fonts still can't be opened, the warning now says which file and why.
- **Started from any shell:** some shells start programs without a program drawer (`PROGDIR:`), so Quill found neither its `Fonts` nor its `TrueType` drawer ("no fonts in PROGDIR:TrueType"). Quill now finds its drawer from the name it was started by.
- **No crash after File:** closing the window after visiting the File page could stop the machine with "Software Failure 8100 0005" (memory freed twice) under real MUI. MUI may set up and clean up objects again when they are hidden or shown. Quill now counts each of its objects once, and the File page is a page of its own, so the window no longer shrinks when File is opened either.
- **Window and screen** (File > Options > Window and screen): the public screen Quill opens on (`PUBSCREEN=name` also works from the Shell or as an icon tooltype), and where its window opens: nearly filling the screen, where it was last closed, or at a place and size you set.
- **AAText:** with [AAText](https://aminet.net/package/util/wb/AAText) running, Quill hands it its fonts: each Quill font gets a small `.otag` file in `T:QuillAAText` (or `RAM:QuillAAText`) that names the TrueType file it was made from. AAText then draws Quill's interface and pages antialiased on RTG screens. Put `aatext=off` in `Quill.prefs` to keep Quill's own bitmap fonts, or blacklist Quill in AATextPrefs.
- **A startup window** shows what Quill is doing as it starts, with a progress bar (and `DEBUG=file` logs each step's time).
- **Starts about ten times faster:** sorting the spelling list took most of the start-up time (51 of 53 seconds in emulation, more on a real 68040). The list now ships in Quill's order, and Quill only sorts lists that aren't in order already, with a sort that doesn't slow down on lists that are almost in order.

## New in 0.6: styles and formatting

- **Styles that inherit:** each style is based on another and sets only what it changes. Change a style and every paragraph in it follows, and so do the styles based on it, while formatting of a paragraph's own is kept. One undo step brings the style and its text back.
- **Managing styles:** **Design > Styles > Manage** lists every paragraph and character style, to apply, modify, delete (its text takes the style it was based on), make a new paragraph or character style from the formatting at the caret, or **Update to Match Selection**.
- **Modify Style:** a style's name, what it is based on, the style that follows it, font, size, colour, bold, italic and underline, alignment, spacing, line spacing, indents, keep with next, and whether it shows in the gallery.
- **Character styles:** Strong, Emphasis, Subtle Emphasis, Intense Emphasis and Hyperlink to begin with, from the gallery; text in one changes when the style does. Word documents' character styles are read and written with their text.
- **The Font window:** font, style, size, colour, seven kinds of underline (single, double, thick, dotted, dashed, wavy, words only), strikethrough and double strikethrough, superscript and subscript, small capitals and all capitals, and character spacing: expanded or condensed, scaled from 33% to 200%, raised or lowered.
- **The Paragraph window:** alignment, indents with a first-line or hanging indent, spacing before and after, line spacing (single, 1.5, double, at least, exactly, multiple), no space between paragraphs of the same style, widow and orphan control, keep with next, keep lines together, and a page break before.
- **Borders and shading for paragraphs:** a line above, below, left, right or between paragraphs, in any kind, width and colour, and a fill behind them (**Home > Borders**, **Shading**, or **Borders and Shading**). Paragraphs with the same borders share one box.
- **Multilevel lists:** 1. a. i., 1) a) i), I. A. 1. a), 1. 1.1. 1.1.1. and bullets ready made; **Define New List** sets each level's numbering, start and indents; **Restart at 1**, **Continue Numbering** and **Set Numbering Value**.
- **Heading numbering:** 1, 1.1, 1.1.1 on the headings through their styles, so new headings are numbered as they are made.
- **Document formatting:** **Design > Style Set** (Quill, Modern, Classic, Elegant, Simple, Bold), **Fonts** for the text and headings, and **Paragraph Spacing** (none, compact, tight, open, relaxed, double) for the whole document at once.
- **Copy and paste with formatting:** text copied in Quill is pasted with its formatting, styles, lists and pictures, into the same document or another; **Edit > Paste Special** keeps the source formatting, merges it with the text around (keeping bold, italic and underline), or pastes the text only. Other programs still get the text through the clipboard.
- **Word files:** styles with w:basedOn and only their own settings, document defaults, character styles and w:rStyle, w:pBdr, w:shd, w:keepLines, w:widowControl, w:contextualSpacing, w:smallCaps, w:dstrike, the kinds of w:u, w:spacing, w:w and w:position, read and written. LibreOffice opens Quill's styles and formatting as Quill draws them.
- **Not yet:** borders round headers' and footers' paragraphs, linked styles shown as one, a style's tab stops and borders in the Modify Style window (they are kept), and selecting all text with the same formatting.

![A document in the Modern style set: numbered headings, character styles, a boxed and shaded style, character effects](docs/quill-styles.png)

## New in 0.5: pictures and objects

- **Floating pictures:** a picture can float on the page with the text running round it: **Square**, **Tight**, **Top and Bottom**, **Behind Text** or **In Front of Text**, or back **In Line with Text** (**Picture Format > Wrap Text**). Lines beside it stop short of it, at the distance from the text it asks for, and carry on past it on the other side; lines above its anchor on the same page wrap round it too.
- **Position:** nine places on the page from **Position** (top left to bottom right of the margins), or exactly, in **Layout Options**: left, centred, right or an offset, from the column, the page or the margin across, and from the paragraph, the page or the margin down.
- **Drag to move, drag to size:** click a picture, shape or text box to select it (eight handles appear), drag it to move it, or drag a handle to size it. A picture's corners keep its shape. Each drag is one undo step.
- **Turning and flipping:** **Rotate** turns a quarter right or left, or flips it vertically or horizontally.
- **Cropping:** **Crop** cuts a share off each side of a picture.
- **Borders:** a line round a picture in any colour, weight (1/4 to 3 points) and kind (single, double, thick, dotted, dashed).
- **Alt text:** a description of a picture or shape, kept in Word files, for people who can't see it.
- **Shapes:** **Insert > Shapes**: rectangle, rounded rectangle, oval, line, arrow, triangle, diamond, right arrow and star, with **Shape Fill** and **Shape Outline** colours, outline weight and dashes. They float like pictures.
- **Text boxes:** **Insert > Text Box** puts a box of text the page's text runs round. Double-click it (or **Edit Text**) to write its text, a paragraph to a line. Shapes from Word files keep any text in them.
- **More JPEGs:** progressive JPEGs and CMYK (and YCCK) JPEGs from Photoshop are decoded now, with restart markers and any sampling.
- **New ribbon tabs:** Picture Format and Shape Format appear while a picture or shape is selected, as in Word; the Insert menu has Shape and Text Box, the Format menu Picture or Shape.
- **Word files:** floating pictures and shapes (wp:anchor, wps:wsp) with their position, wrapping, distance from the text, crop (a:srcRect), turning and flipping, outline, fill (theme colours with their tints and shades too), alt text and text box text, read and written; pictures and shapes in headers float there too. LibreOffice opens Quill's pictures, shapes and text boxes where Quill puts them.
- **PDF:** floating pictures, shapes and text boxes as on the screen, cropped and turned; JPEGs still go in as they are.
- **Not yet:** turning by any angle (only quarter turns), Word's other preset shapes (they come in as rectangles), grouped shapes and drawing canvases, wrapping round a picture's outline (Tight wraps round its box), editing a text box's text in place, cropping by dragging, and the order objects overlap in (the selected one is drawn on top).

![Picture Format: a picture floating at the top right with the text round it, a cropped and turned picture, shapes and a text box](docs/quill-objects.png)

## New in 0.4: tables

- **Table styles:** a look for the whole table (lines, fills, the heading row's text) from **Table Design > Table Styles**, each shown as a little picture of itself: Table Grid, Quill Lines, Quill List, and Banded and Grid styles in seven colours. Word's own table styles in a document (Grid Table 4, Light List, Medium Shading...) are read as Word draws them, with their heading row, total row, first and last columns, banded rows and columns, and corner cells.
- **Table Style Options:** Header Row, Total Row, Banded Rows, First Column, Last Column and Banded Columns turn the style's parts on and off.
- **Borders:** a pen (single, double, thick, dotted or dashed line; 1/4 to 3 points; a colour), then All, Outside, Inside, Inside Horizontal, Inside Vertical, Top, Bottom, Left or Right borders, or none, on the selected cells (**Table Design > Borders**). Each cell edge keeps its own kind of line, width and colour, in Word files too.
- **Merging any block of cells:** across, down, or both at once (**Table Layout > Merge Cells**); the cells' text goes into the merged one.
- **Splitting cells** into any number of columns and rows, a merged cell back into the cells it covered (**Split Cells**), and **splitting a table** in two at the caret's row (**Split Table**).
- **Tables inside tables:** **Insert > Table** in a cell puts a table in the cell, one level deep. Word documents with them are read and written as they are (deeper ones are flattened into the inner table's cells).
- **Selecting cells:** a selection over several cells is a block of whole cells, shown as cells; formatting, deleting and copying take just those cells, so a column can be made bold on its own. **Table Layout > Select** selects the cell, its column, its row or the table.
- **Column widths by dragging:** drag a column's edge on the page, or its marker on the ruler. **Height** and **Width** set the row's height and the column's width; **Distribute Rows** and **Distribute Columns** even them out.
- **AutoFit:** columns as wide as their text, the table as wide as the page, or fixed widths.
- **Table Properties:** the table's alignment (left, centred, right) and indent, cell margins on all four sides, the row's height (automatic, at least or exactly), whether a row may break across pages, and heading rows.
- **Rows across pages:** a row that doesn't fit now runs on to the next page, as in Word, unless it is set not to break; the heading rows repeat above the part that runs on.
- **Sort:** the rows by any column, as text or as numbers (commas, decimals and minus signs understood), up or down, the heading rows staying put.
- **Formula:** Word's =SUM(ABOVE), =AVERAGE(LEFT), =MAX(B2:B5), COUNT, MIN, PRODUCT, ABS and INT, cell names and + - * /, worked out for the caret's cell and put in as its result.
- **Converting:** a table to text, its cells separated by tabs, commas or semicolons; and text back to a table (**Insert > Text to Table**), split at tabs, commas, semicolons or by paragraph.
- **View Gridlines:** dotted lines where cells have no borders.
- **New ribbon tabs:** Table Design and Table Layout appear while the caret is in a table, as in Word; the Table menu has the new commands too.
- **Word files:** table styles with their conditional formatting (w:tblStylePr), w:tblLook, cell borders with their kind, width and colour, w:jc, top and bottom cell margins, w:cantSplit, w:tblLayout and nested tables, read and written. LibreOffice opens Quill's tables with their styles, merged cells, lines and nested tables as Quill draws them.
- **Table styles of your own:** New, Modify and Delete Table Style (Table Design, or Table > Table Styles): every part of a style, as Word's window has them (the whole table, heading and total rows, first and last columns, odd and even banded rows and columns, the four corner cells), each with bold, italic, underline, size, colour, shading, borders in any pen and a 9-way alignment, shown in a picture as you go. Changing a style changes every table in it; they are saved to Word files as custom table styles.
- **Border Painter, Quick Tables, spreadsheets:** the Border Painter puts the Borders group's pen on cell edges you click or drag along; Insert > Quick Tables makes calendars, lists, a matrix and tables with subheadings; Insert > Spreadsheet makes a table from a CSV file.
- **Drawing tables:** Draw Table draws a table where you drag a box, and splits cells along the lines you draw through them; the Eraser merges the cells either side of a line you click; Esc ends either.
- **Cells:** Delete Cells (shift left, shift up, the whole row or column), a 9-way alignment, text turned to read down or up (laid out, drawn and exported turned), each cell's own margins, and a table's alternative text (title and description).
- **Floating tables:** Table Positioning floats a table (from the column, margin or page, aligned or at a distance) with the text wrapping round it, as Word's w:tblpPr; read and written.

![Table Design: a table style, merged cells, lines of several kinds and a table inside a cell](docs/quill-tables.png)

## New in 0.3.2

- **Fonts on real AmigaOS, again:** Quill now loads its screen fonts itself, straight from the size files in its `Fonts` drawer, rather than asking diskfont.library for them. On some real Kickstart/diskfont setups (an A1200 under FS-UAE among them) diskfont.library still wouldn't open them from the program's drawer, so Quill showed its warning and fell back to the system font. diskfont.library is now only used to scale a font beyond the biggest size Quill ships, and as a last resort.

## New in 0.3.1

- **Fonts on real AmigaOS:** Quill now opens its screen fonts straight from its own `Fonts` drawer (`PROGDIR:Fonts/...`) instead of relying on that drawer joining `FONTS:`, and the font files ask for chip memory, which the blitter needs to draw them on AGA and ECS screens. Before, on some systems the fonts didn't open: text came out tiny in the system font, its letters spread apart at the places the layout gave them.
- **A warning** if the fonts still can't be opened, saying where they should be.
- **Text size:** **File > Options > Text size** makes the interface's text large (15 pixels instead of 11).
- **The File page** in a short window: the Options and About entries no longer overlap the others.

## New in 0.3: pages

- **Columns:** a section's text in one, two or three columns (up to six read from files), with a line between them if you like (**Layout > Columns**). The ruler follows the column the caret is in.
- **Section breaks:** next page, continuous, even page and odd page (**Layout > Breaks**). Each section has its own columns; a continuous one starts below the last on the same page. With formatting marks on, a dotted line says where a section ends and how the next begins.
- **Column breaks:** **Layout > Breaks > Column break** sends the text on to the next column.
- **Line numbers:** beside the lines, continuous or starting again on each page or section (**Layout > Line Numbers**). Files can number every nth line.
- **Vertical alignment:** the text at the top, middle or bottom of the page (**Layout > Vertical Align**), for title pages.
- **Automatic hyphenation:** long words broken with a hyphen at the ends of lines (**Layout > Hyphenation**), with British English patterns (Liang's method, TeX's patterns as LibreOffice ships them), only where the gap left would be at least a quarter of an inch, as Word does.
- **Drop caps:** the paragraph's first letter large over three lines, in the text or in the margin (**Insert > Drop Cap**).
- **A new Design tab:**
  - **Watermark:** DRAFT, CONFIDENTIAL, SAMPLE, DO NOT COPY, URGENT or your own words, diagonal or across, light behind the text on every page.
  - **Page Borders:** a single, double, thick, dotted or dashed line round every page.
- **Headers and footers for even pages:** **Insert > Header** has "Different odd and even pages" and the even pages' own header and footer.
- **Bubble help:** resting the pointer on a ribbon tool says what it does (handy when a narrow window shows only its icon).
- **Word files:** all of these are read and written as Word does it (w:sectPr in paragraphs and the body, w:cols, w:lnNumType, w:vAlign, w:pgBorders, column breaks, framed drop caps, the watermark's VML shape in the header, w:autoHyphenation). LibreOffice opens Quill's files with the columns, line numbers, drop cap, watermark and border in place.
- **Not yet:** sections share one page size, orientation and set of margins, and one set of headers and footers; columns are of equal width and aren't balanced before a continuous break; a page border is the same on all four sides; watermarks are words only (not pictures).

![Columns, line numbers, a drop cap, a watermark and a page border](docs/quill-pages.png)

## New in 0.2

- **Views:** Read Mode, Print Layout, Web Layout and Draft, from the View tab, the View menu or the buttons on the status bar.
- **Several pages side by side:** **View > Multiple Pages** shows two pages a row; Read Mode does too.
- **Gridlines** over the page, to line things up.
- **Dark Mode:** a dark page with light text on screen. The document itself doesn't change, and printing and PDFs stay black on white.
- **A dark interface:** **File > Options > Theme** sets the ribbon, panes and File page light or dark.
- **Other languages:** the interface in English, German, French, Spanish or Italian (**File > Options > Language**). Quill starts in the language Locale prefers, if it has it. The ribbon, panes and windows change at once; the menus change the next time Quill starts.
- **Long documents in less memory:** laying a document out again (in Web Layout, say) no longer needs room for two copies of its layout, and if memory runs out the layout stays usable as far as it got.
- **Fixes:** Esc no longer closes the window under Zune, and the File page's Home and back icons show again.

| Part | What it is |
|---|---|
| `Quill` | The program: 4.2 MB, for AmigaOS 3.x with MUI 3.8 or later (MUI 5, or AROS's Zune). |
| `Fonts/` | Screen fonts: Amiga bitmap fonts made from the same TrueType fonts the layout measures with. Quill loads them from this drawer itself, so nothing needs installing. |
| `TrueType/` | The TrueType fonts the layout measures text with, `fonts.list`, and their licence. |
| `Dict/` | The word list spelling is checked against (British English, from SCOWL), the English thesaurus (`th_en.dat`, from WordNet), the hyphenation patterns (British English, BSD-style licence; German, French, Spanish, Italian, Portuguese, Dutch and Polish from hyph-utf8, MIT or BSD; Russian and Turkish made by Quill from their syllable rules), and their licences. Hunspell dictionaries (`xx_YY.aff`, `xx_YY.dic`) you add here are used for text in their language. |
| `Rexx/` | ARexx scripts (double-click one, or `rx Rexx/Letter.rexx` in a Shell, with Quill running): Letter, WordCount, FindReplace, MakeBook, Table, MailMerge, ExportAll, and TestAll, which runs every ARexx command and checks what comes back (see "ARexx" below). |
| `Example.docx` | A sample document. |
| `Styles.docx` | A sample of 0.6's styles and formatting: the Modern style set, headings numbered through their styles, character styles, a boxed and shaded style of its own, character effects and a multilevel list. |
| `Objects.docx` | A sample of 0.5's pictures and objects: a floating photograph with the text round it, a cropped and turned CMYK picture, a row of shapes, a text box and a star behind the text. |
| `Tables.docx` | A sample of 0.4's tables: a table style with a formula's total, cells merged across and down, lines of several kinds, a table inside a table. |
| `Pictures.docx` | A sample with pictures: a PNG, a JPEG in a line of text, a logo in the header. |
| `Review.docx` | A sample with comments from two people and tracked changes, to accept or reject. |
| `Pages.docx` | A sample of 0.3's page features: two columns with a line between, line numbers, a drop cap, hyphenation, a watermark and a page border. |
| `Source/` | The source: `core/` (the portable core in C99, tested natively), `amiga/` (the MUI front end), `tests/` (382 native tests, with AddressSanitizer and UBSan, and sample documents), `tools/` and `build.sh`. |

## What it does

### Word documents

- **Formatting it reads and writes:**
  - **Characters:** bold, italic, underline of seven kinds, strikethrough and double strikethrough, capitals and small capitals, superscript and subscript, raised and lowered text, character spacing and scale, size, font, colour and highlighting.
  - **Styles:** paragraph and character styles based on one another, document defaults, and theme fonts.
  - **Paragraphs:** alignment, indents, spacing and line spacing, contextual spacing, borders and shading, tab stops (left, centred, right and decimal, with leaders), keep with next, keep lines together, widow control, and page breaks.
  - **The rest:** bulleted and numbered lists, page size and margins, and title and author.
- **Tables:** column widths, merged cells (across and down), borders with their kind, width and colour, cell shading, vertical alignment, row heights, rows that mustn't break, heading rows that repeat on each page, alignment and indent, cell margins, table styles with their conditional formatting, and tables inside tables (one level; deeper ones go into the inner table's cells).
- **Pictures:** PNG, JPEG, GIF, BMP and IFF ILBM pictures, in the text or floating with the text wrapping round them, cropped, turned, flipped and outlined, with alt text. Quill decodes them itself, at the size they are shown, and dithers them to the screen's colours: every kind of PNG, baseline, progressive and CMYK JPEG, and ILBM with EHB, HAM6/HAM8 and 24-bit. Their adjustments (brightness and contrast, sharpen and soften, greyscale, sepia, washout, black and white, recolouring, saturation, tone, transparency, artistic effects, a removed background) and picture styles (frames, shadows, rounded and snipped corners, ovals, soft edges) are read and written: those Word draws itself as `a:lum`, `a:grayscl`, `a:duotone`, `a:alphaModFix`, `a:clrChange`, the others drawn into the picture saved, the original kept for changing them again, as Word does.
- **Shapes and text boxes:** Word's preset shapes (basic shapes, block arrows, flowchart, callouts, stars and explosions: 93 of them) with their fill (a colour, a gradient or a picture), outline, shadow, glow and soft edges; text boxes with their text, its direction (turned 90 or 270 degrees), its place (top, middle, bottom) and margins, and linked text boxes whose text flows from one to the next; and icons.
- **Headers and footers:** including a different first page and even pages, page numbers ("Page 2 of 3"), pictures (logos) and text watermarks.
- **Pages and sections:** section breaks of each kind, columns (of their own widths, with a line between; balanced before a continuous break as Word does), column breaks, line numbers and page borders for each section, page borders in each of Word's line kinds with each side its own (its art borders drawn as a pattern), the gutter, mirror margins, two pages per sheet and book folds, vertical alignment (Justified too), drop caps, picture and text watermarks (washed out, solid or half transparent), and hyphenation with its zone, capitals and consecutive-hyphens settings.
- **Notes:** footnotes at the bottom of the page that refers to them, and endnotes (i, ii, iii) after the text, each under a short line.
- **Comments:** in balloons beside the page, joined to the text they are about.
- **Tracked changes:** insertions and deletions, with who made them and when.
- **A table of contents:** saved as Word's TOC field, so Word can update it too.
- **Text it keeps:** hyperlinks and content controls keep their text.
- **Fields:** every field keeps its code and its result (DATE, SEQ, MERGEFIELD, Zotero and Mendeley citations, IF, DOCPROPERTY, XE, REF, form fields...) and is written back, so nothing is lost when the document goes back to Word. **Insert > Field** (Ctrl-F9) puts in any of Word's fields, **Document Property** and **Date and Time** (as text or a field that updates) too. **Update Fields** (F9) works out dates, times, the document's properties, page and word counts, sections, sequence numbers (captions), cross-references, IF and more, with Word's \\@ \\* and \\# formats; **Show Field Codes** (Alt-F9), **Toggle** (Shift-F9), **Edit Field Code**, **Unlink** (Ctrl-Shift-F9), **Lock** and **Unlock** (Ctrl-3, Ctrl-4), **Next** and **Previous Field** and field shading are on the References tab.
- **Not read yet:** VML shapes other than rectangles, ovals, lines, polylines and text boxes (from older Word versions). Quill says when a document had any.
- **What it writes:** complete .docx files with the document's styles. LibreOffice and python-docx open them; Word itself hasn't been tried yet.

### Other files

- **PDF:** **Export** writes the pages as laid out. Each font goes in as a subset (only the letters used, so a PDF is kilobytes rather than the whole font files: a one-page letter about 30 KB instead of 370 KB), and any character the font has prints, Greek, Cyrillic and symbols as well as Western European text; copying and searching in a PDF reader find the words. Links to places in the document jump there (bookmarks, cross-references, table of contents entries, footnotes and endnotes and back), web links open, the headings make the reader's bookmarks panel, and the title, author, subject and keywords are in the document properties. **Export Options** (File page or File menu) chooses the pages, whether headings make bookmarks, and the subject and keywords.
- **Pictures of the pages:** **Export Image** (File page or File menu) saves each page as a PNG or IFF ILBM picture (24 bit), at 72 to 300 dpi, drawn by Quill itself exactly as the PDF shows it.
- **Plain text:** opened as UTF-8 or Latin-1 (Amiga text). **Save As Text** writes Latin-1.
- **RTF (.rtf):** opened and saved (**Save As**, or **File > Save As Rich Text...** for a copy) with styles, character and paragraph formatting, lists, tables with merged cells, pictures (PNG, JPEG and the Windows metafiles WMF and EMF, drawn by Quill), headers and footers, footnotes and endnotes, links, bookmarks, page-number fields, sections and page setup, and tracked changes. Text in the single-byte Windows, DOS and Mac code pages and in Unicode. Shapes, text boxes and comments are left out when saving.
- **Word 97-2003 (.doc):** opened (Save writes a .docx) with styles, character and paragraph formatting, lists, tables with merged cells, borders and shading, sections and page setup, headers and footers, footnotes and endnotes, links, fields, comments and pictures (in the text and floating). Drawn shapes and text boxes are left out; encrypted .doc files are refused with a message. Word 6.0 and Word 95 files open too (their automatic numbering as plain text, comments left out).
- **Encrypted documents:** a .docx with a password (File > Protect Document > Encrypt with Password) is saved with Office's agile encryption (AES-256, SHA-512), and encrypted .docx files (agile or Office 2007's standard encryption) open after asking for the password; checked both ways with LibreOffice and msoffcrypto-tool.
- **Web pages (.html, .htm):** opened and saved (**File > Save As Web Page...** for a copy) with headings, styles as CSS, paragraph and character formatting, lists, tables with merged cells, links, bookmarks and footnotes. Pictures are saved inside the page (data: URIs) and read from there or from files next to the page; nothing is fetched from the web. Headers, footers and page setup have no place in a web page.
- **Markdown (.md):** opened and saved (**File > Save As Markdown...** for a copy): CommonMark with GitHub's tables, strikethrough and footnotes. Headings, bold, italic, code, links, pictures, lists, block quotes and code blocks (in a Code style) come and go; fonts, colours and layout don't exist in Markdown. Since 0.16: YAML front matter (`---` lines at the top) gives the document's title, subtitle, author, description and keywords, and Title and Subtitle paragraphs, and is written back for a document that starts with its title; code in a line of text takes the HTML Code character style (Courier New two points under the body); a code block keeps its space after; a picture alone in its paragraph gets its alt text as a caption under it; code blocks inside list items keep the item's indent and the list goes on after them; pictures read from files are written back by those files' names while they are unchanged (data: URIs otherwise).

### Layout like Word's

- **Fonts:** text is measured with the metrics of TrueType fonts, not the screen's. Liberation Serif, Sans and Mono have the same character widths as Times New Roman, Arial and Courier New; Carlito matches Calibri and Caladea matches Cambria. So a document breaks its lines where Word breaks them.
- **Line heights:** single spacing uses Windows' font metrics, as Word does.
- **Pagination:** with widow and orphan control and keep with next. A table row that doesn't fit runs on to the next page below the repeated heading rows (one that mustn't break moves there whole). A tall header or footer pushes the text in.
- **Also:** justification, tab stops and leaders, and list labels with their counters (1., a., i., %1.%2.).

### Editing

- **Typing:** typing, selecting with the mouse or keys, and cut, copy and paste through the clipboard.
- **Undo:** undo and redo, with typing undone a word at a time.
- **Formatting:** from the ribbon, menus and keys: fonts, sizes (grow and shrink a step at a time), colours, highlighting, underline kinds, small capitals, character spacing, raised and lowered text, change case (sentence, lower, UPPER, Capitalise Each Word, tOGGLE), clear formatting, the format painter, and paragraph and character styles from the styles gallery.
- **Styles:** make, modify, delete and update styles; whole-document style sets, fonts and paragraph spacing.
- **Paragraphs:** alignment, indents and spacing, line spacing, borders and shading, keeping lines together, tab stops (on the ruler or in **Layout > Tabs**), sorting paragraphs A to Z, and formatting marks.
- **Lists:** bullets, numbering and multilevel lists, defined level by level, restarted or continued; Tab and Shift-Tab change the level, and Return in an empty item ends the list.
- **Tables:** insert a table (in a cell: a table inside it), then insert and delete rows and columns, merge any block of cells and split cells into columns and rows, split the table, apply a table style and its options, borders and shading, set heading rows, alignment, row heights and column widths (or drag the columns' edges), AutoFit, sort the rows, work out formulas, and convert between tables and text. Tab and Shift-Tab move between cells (Tab in the last cell adds a row), and deleting never joins cells.
- **Pictures and objects:** insert pictures, shapes, icons and text boxes; float them with the text wrapping round them, place them, drag to move and size them, turn, flip, crop (by numbers, by dragging the handles, to a shape or an aspect ratio) and outline them, fill shapes, and give them alt text. **Picture Format** adjusts pictures (Remove Background, Corrections, Color, Artistic Effects, Transparency, Picture Styles and Effects, Compress, Change and Reset Picture); **Shape Format** fills shapes with gradients and pictures, adds shadows, glows and soft edges, turns and places text in text boxes and links them (Create Link: click the empty box next). The **Format Shape pane** (Format Pane) stays beside the page and changes the selected object as you set it. Text turns with its shape.
- **Headers, footers and notes:** headers and footers (first page, odd and even pages, for each section), page numbers, footnotes and endnotes, edited in place with full formatting.
- **Find and Replace:** matching case and whole words, finding backwards, replacing one match or all of them (one undo step).
- **Review:**
  - **Comments:** new, delete, previous and next; click a balloon to select what it is about.
  - **Tracked changes:** with Track Changes on, what you type is marked as yours and what you delete stays, struck through. Accept or reject changes one at a time, moving on to the next, or all at once.
  - **Spelling:** words not in the dictionary get a red wavy line, and **Review > Spelling** goes from one to the next with suggestions (Change, Change All, Ignore, Ignore All, Add to Dictionary).
  - **Word count:** pages, words, characters with and without spaces, paragraphs and lines.
- **Page setup:** A4, Letter, A5 or Legal paper, portrait or landscape, and four sets of margins; **Page Setup** with the gutter (left or top), mirror margins, two pages per sheet and book fold, the section's start, headers and footers and vertical alignment (top, centre, bottom, justified), for the whole document, the section or from the caret on; **Columns** (presets One, Two, Three, Left and Right, up to six columns of their own widths and spacing, a line between, for the whole document, the section, from the caret on or the selected text); section and column breaks; **Line Numbers** for each section; **Hyphenation** automatic or manual (each word that could break at a line's end, with the place to break), with its zone, capitals and limit of consecutive hyphens; **Printed Watermark** (a picture at a scale, washed out, or words in a font and colour) and **Page Borders** (each side, every line kind and a few art borders, colour, width, distance from the text or the page's edge, the section's first page only or the others, round the header and footer or not).
- **Templates:** start from Blank, Welcome (a tour of Quill), Letter, Résumé or Report.
- **Also:** page and line breaks, the date, symbols, and zoom.

### The screen

- **Fonts:** pages are drawn with Amiga bitmap fonts rendered from the very fonts the layout uses, so the screen matches the page.
- **Drawing:** drawing goes to an off-screen buffer and is copied in one go, so there is no flicker.
- **Long documents:** the first pages are laid out at once and the rest in the background, and typing re-lays out only the paragraph typed in.

## The window

Quill draws its own window, as WordCraft does, in WordCraft's light colours, with a sans-serif interface font and icons drawn in code (Quill's own: no icon from any other product is copied).

- **Ribbon:** flat, with text tabs, bubble help on each tool, groups with their names underneath, large and small buttons, lists that drop down, and the styles gallery (at 640 pixels wide it folds into a Styles button). File opens the File page; the other tabs:
  - **Home:** the clipboard and format painter; font, size, grow and shrink, change case, clear formatting, bold to superscript, highlight and font colour, the Font window; lists and multilevel lists, indents, sort, formatting marks, alignment, line spacing, paragraph shading and borders, the Paragraph window; the styles gallery (paragraph and character styles); Find, Replace and Select.
  - **Insert:** page and line breaks, a table, a picture and its size, shapes and a text box, a comment, the header, footer and page number, the date, a drop cap, a symbol.
  - **Design:** style sets, fonts and paragraph spacing for the whole document; managing, making and modifying styles; the watermark and page borders.
  - **Layout:** margins, orientation, paper size, columns, breaks (page, column, line, section), line numbers, hyphenation and vertical alignment; the paragraph's indents and spacing; tab stops.
  - **References:** the table of contents; footnotes and endnotes.
  - **Review:** spelling and word count; comments; tracking, accepting and rejecting changes.
  - **View:** the views (Read Mode, Print Layout, Web Layout, Draft); the rulers, gridlines and the navigation pane; zoom (a list, one page, multiple pages, page width); Dark Mode.
  - **Table Design** (while the caret is in a table): the table style and its options, shading, and borders with their pen.
  - **Table Layout** (while the caret is in a table): select, gridlines and properties; delete and insert rows and columns; merge and split cells and the table; AutoFit, row height and column width, distributing; alignment and cell margins; sort, heading rows, convert to text and formulas.
  - **Picture Format** (while a picture is selected): its border, weight and dashes; position, wrapping, rotating and layout options; crop and size; alt text.
  - **Shape Format** (while a shape or text box is selected): more shapes, a text box, editing the text; fill, outline, weight and dashes; position, wrapping, rotating and layout options; size; alt text.
- **Menus:** the commands are in the menus too, as is usual on the Amiga: File, Edit, Insert, Format, Table, View, Review and Layout.
- **Navigation pane:** a search box and three tabs: **Headings** (click one to go there; the one you are under is marked), **Pages** (a small picture of each page) and **Results** (each match, with the text around it). Its × closes it (View > Navigation Pane brings it back).
- **Rulers:**
  - **Margins and indents:** the page's margins and the indents of the caret's paragraph (in a table, of its cell), and in a table the columns' edges to drag.
  - **Changing indents:** drag the marker at the top for the first-line indent, and the ones at the bottom for the left and right indents.
  - **Tab stops:** click the lower half to add one of the kind chosen at the corner, drag one along to move it, or off the ruler to remove it.
- **Status bar:** the page ("+" while a long document is still being laid out), the word count (click it for the full count) and the language; Focus, the Read Mode, Print Layout and Web Layout buttons, and the zoom: the slider, its − and +, and the percentage (click it for 100%).
- **Scroll bars:** flat ones, and a horizontal one when the page is wider than the window.
- **Comments:** shown in a column beside the page while **Show Comments** is on. Click a balloon to select what it is about.
- **Views:**
  - **Print Layout:** the pages as they print, one under another, or two a row with **Multiple Pages** (and more when the window is wide enough at the zoom chosen).
  - **Web Layout:** the text as wide as the window, without pages, headers or footers.
  - **Draft:** just the text, without margins, headers or footers; dotted lines mark where pages break.
  - **Read Mode:** two pages a row with the ribbon, pane and rulers out of the way. The keys turn the pages (cursor keys, Page Up and Down, space) and nothing can be changed by accident; Esc goes back.
  - **Outline:** the document as an outline: each paragraph indented by its outline level, body text under its heading, a plus beside a heading with something under it. The **Outlining** tab promotes and demotes headings (by the Heading styles, as Word does), makes a paragraph a Heading 1 or body text, moves paragraphs up and down (a collapsed heading with everything under it), expands and collapses headings (or double-click a plus), shows the headings down to a level, with or without the text's formatting, and body text's first lines only. A click on a symbol selects the heading and what is under it.
  - **Outline levels:** any paragraph can have one (the Paragraph and Modify Style windows; the Heading styles have theirs), kept in Word files; the navigation pane, the table of contents and the PDF outline take them. Drag a heading in the navigation pane to move it with what is under it.
  - **Page movement and pages:** **Side to Side** puts the pages in one row, a page high (the wheel turns them); **Many Pages** fits 2, 3 or 4 pages, or 2 rows of 2 to 4, in the window; the **Zoom** window offers 200%, 100%, 75%, page width, a whole page, many pages or any percentage.
  - **Read Mode options:** the text in a narrow or wide column instead of the pages, a sepia or inverse page, a smaller or larger text size and wider line spacing (View tab, View > Read Mode Options, or the right mouse button in Read Mode).
- **Windows:** **New Window** opens another window on the same document (Doc:1, Doc:2 in the titles; what you change in one shows in the other, and closing one keeps the document open in the other). **Split** divides a window into two panes, each with its own scroll bar; the one you click into is the one you work in. **Arrange All** puts the windows one above another. **View > Window** and **Switch Windows** list the open windows.
- **Dark Mode** and **Gridlines:** see "New in 0.2". Both are remembered.
- **The ribbon in less room:** when a tab's tools don't fit (a narrow window, or longer words in another language), small buttons show just their icons and the labels of large ones go onto two lines.

![Comments and tracked changes](docs/quill-review.png)

![Two pages side by side, with the dark interface](docs/quill-views.png)

- **The File page:** a blue column (Home, New, Open, Info, Save, Save As, Print, Export, Options, About) beside the templates and recent documents. **Info** shows the document's pages, words, characters, paper, title and author; **Options** sets centimetres or inches, the theme (light or dark), the text size, the language, and your name for comments and tracked changes.

![The File page](docs/quill-file.png)

## Setting up

1. Unpack the archive (`lha x Quill-0.16-test6.lha`). You get a **Quill** drawer with its own icon. Open it and either:
   - **double-click Install-Quill** (it needs Installer, which comes with Workbench 3.x and AROS). It asks where to put Quill, makes a Quill drawer there and copies everything with its icons. The example documents and the source code are optional. Installing over an older Quill updates it and keeps your settings and spelling words. It can also remove an installed Quill. If Workbench can't find Installer, select the Install-Quill icon, choose **Icons > Information...** and set its Default Tool to where Installer is (`C:Installer`, `SYS:Utilities/Installer` or `SYS:System/Installer`). On AROS, start it from a Shell in the Quill drawer instead: `Installer SCRIPT Install-Quill APPNAME Quill`;
   - or just use the drawer where it is, or drag it anywhere. Quill needs `Quill`, `Fonts`, `TrueType` and `Dict` kept together (`Dict` holds the spelling list and the hyphenation patterns).

   Quill keeps its options, recent documents and your own words in `Quill.prefs`, `Quill.recent` and `Quill.words` next to it. Every file has an icon: the drawers, Quill, the installer, the README (shown with MultiView) and the example documents (which open in Quill when double-clicked).
2. You need MUI 3.8 or later (MUI 5 for 68k, or AROS's Zune).
3. Start Quill from a Shell, optionally with a document: `Quill Work:Letter.docx`.
   - `DEBUG=file` writes a trace of commands and timings.
   - `PUBSCREEN=name` opens Quill on that public screen (also as a tooltype in Quill's icon, or set in File > Options > Window and screen).
4. More memory helps long documents: 32 MB or more is comfortable.
5. Graphics:
   - **RTG:** an RTG screen (Picasso96 or CyberGraphX) shows the pages best.
   - **AGA:** works too, on fewer colours.

### Bureau

Quill is also part of **Bureau**, one package of the five MUI programs (Quill, Ledger, Easel, Folio and
Dispatch) with a single installer that puts the files they share there once: the screen fonts in
`FONTS:`, the TrueType fonts in `Bureau:TrueType`, the dictionaries, hyphenation patterns and thesaurus
in `Bureau:Dict`, and each program in a drawer of its own (`Bureau:Quill`), with `Assign Bureau: ...`
added to `S:User-Startup`. Quill looks for each drawer in turn and takes the first there is:

| Files | First | Then | Last |
|---|---|---|---|
| Screen fonts | `PROGDIR:Fonts` | `Bureau:Fonts` | `FONTS:` |
| TrueType fonts | `PROGDIR:TrueType` | `Bureau:TrueType` | |
| Dictionaries | `PROGDIR:Dict` | `Bureau:Dict` | |

So Quill unpacked on its own, with its drawers beside it, works as before, and with Bureau installed it
needs nothing beside it. Its own files (`Quill.prefs`, `Quill.words`, `Quill.fontcache`...) stay next to
it either way. Install-Quill installs into `Bureau:Quill` and leaves out the shared drawers when it finds
Bureau's.

## Keys

| Keys | Action |
|---|---|
| Cursor keys | Move. Hold Shift to select. |
| Home, End | Start and end of the line (with Ctrl: of the document) |
| Page Up, Page Down | A screenful up or down |
| Alt-Left, Alt-Right | A word left or right |
| Ctrl-Left, Ctrl-Right | Start and end of the line |
| Alt-Up, Alt-Down | A paragraph up or down |
| Ctrl-Up, Ctrl-Down | A screenful up or down |
| Ctrl-Alt-Up, Ctrl-Alt-Down | Start and end of the document |
| Backspace, Del | Delete a character. With Alt: a word. |
| Return | New paragraph. In an empty list item: end the list. |
| Shift-Return | A line break |
| Esc | In Read Mode: back to Print Layout. Otherwise: drop the selection. |
| Tab, Shift-Tab | A tab. At the start of a list item: one level deeper or higher. In a table: the next or previous cell (Tab in the last cell adds a row; Alt-Tab types a tab). |
| Ctrl-Alt-Shift-Up, -Down | Move the paragraph (or the selected ones) up or down. In Outline view also Alt-Shift-Up and -Down. |
| Ctrl-Alt-Shift-Left, -Right | Promote or demote a heading (body text promoted becomes a heading). In Outline view also Alt-Shift-Left and -Right, Tab and Shift-Tab. |
| Alt-Shift-+, Alt-Shift-- | In Outline view: expand or collapse the heading. Alt-Shift-1 to 9 shows the headings down to that level, Alt-Shift-A everything. |
| Mouse | Click, drag, double-click (a word), triple-click (a paragraph), Shift-click (extend) |
| Right mouse button | The menu for what's under the pointer: a misspelled word, a link, a picture or shape, a table, text |
| Ctrl-click | On a link: open it |
| Amiga-N, O, S, A, Q | New (a new window), Open, Save, Save As, Quit (every window) |
| Amiga-W | Close this window |
| Amiga-` | Next window |
| Amiga-D | Export PDF |
| Amiga-T | Insert a table |
| Amiga-H | Edit the header (again: back to the text) |
| Amiga-Z, Y | Undo, Redo |
| Amiga-X, C, V, L | Cut, Copy, Paste, Select All |
| Amiga-F, G | Find and Replace, Find Next |
| Amiga-B, I, U | Bold, Italic, Underline |
| Amiga-+, Amiga-- | Superscript, Subscript |
| Amiga-[, E, ], J | Align left, centre, align right, justify |
| Amiga-1, 5, 2 | Single, 1.5 and double line spacing |
| Amiga-M, K | Increase and decrease indent |
| Amiga-P | Page break |
| Amiga-0 | Fit the page width |
| Amiga->, Amiga-< | Grow and shrink the font |
| Amiga-* | Formatting marks |
| Amiga-=, F7 | Spelling & Grammar |
| Shift-F7 | Thesaurus |
| Ctrl-Shift-J | Distributed alignment |
| Ctrl-0 | Space before the paragraph on or off |
| Ctrl-T, Ctrl-Shift-T | Hanging indent, one step more or less |
| Ctrl-Shift-C, Ctrl-Shift-V | Copy and paste formatting |
| Ctrl-Shift-Space | A nonbreaking space |
| Ctrl-Shift-minus, Ctrl-minus | A nonbreaking hyphen, an optional hyphen |

## ARexx

Quill's ARexx port is `QUILL.1` (`QUILL.2` for a second copy). It has 115 commands of its own and
every menu and ribbon command by name (821 of them, made from the command tables so they can't fall
behind). [docs/arexx.md](docs/arexx.md) describes every command: its template, what it gives back and
its return codes; [docs/arexx-commands.md](docs/arexx-commands.md) lists the menu and ribbon names. The
`Rexx` drawer has example scripts and `TestAll.rexx`, which runs every command and checks the answers.

- **Documents and windows:** `NEW`, `OPEN`, `SAVE`, `SAVEAS FILE FORMAT=...`, `EXPORT` (PDF, ODT, RTF,
  HTML, Markdown, text...), `EXPORTPDF FROM= TO=`, `CLOSE`, `WINDOWS`, `WINDOW n`, `DOCINFO`,
  `PROPERTIES TITLE= AUTHOR= SUBJECT=`, `MODIFIED`.
- **Text and the selection:** `TEXT`, `NEWPARAGRAPH`, `DELETE`, `GETTEXT`, `SELECT`, `GETSELECTION`,
  `GOTO PARAGRAPH= CHAR= BOOKMARK=`, `MOVE`, `FIND`, `REPLACE ... ALL`, `CUT`, `COPY`, `PASTE`, `UNDO`.
- **Formatting and styles:** `BOLD ON`, `FONT`, `SIZE`, `COLOR`, `GETFORMAT`, `SETFORMAT`,
  `SETPARAGRAPH`, `ALIGN`, `STYLE`, `GETSTYLE`, `STYLES`, `NEWSTYLE`, `STYLEPAGEBREAK`, `STYLESET`,
  `THEMEFONTS`, `COLORSET`.
- **A book:** `TOC` (and `TOC UPDATE`), `HEADER` and `FOOTER` (`%p` the page, `%n` the pages,
  `FIRSTPAGE` for a different first page), `PAGEBREAK`.
- **Tables, fields, review, mail merge:** `INSERTTABLE`, `GETCELL`, `SETCELL`, `TABLESORT`...;
  `INSERTFIELD`, `UPDATEFIELDS`, `BOOKMARK`, `LINK`, `COMMENT`, `TRACKCHANGES`, `ACCEPTALL`;
  `MERGEDATA`, `MERGEFIELD`, `MAILMERGE` (to a document or PDFs).
- **The rest:** `WORDCOUNT`, `CHECKWORD`, `VERSION`, `LASTERROR`, `COMMANDS`, `QUILLHELP`,
  `REQUESTERS`, and `CMD name` (or the name alone) for any menu or ribbon command.

Results come in `RESULT` (with `OPTIONS RESULTS`), or in `VAR name` or `STEM name.`. Return codes: 0
done, 5 nothing found, 10 an error (`LASTERROR` says which), 20 an unknown command. While a script's
command runs, Quill shows no requesters (the last button is taken and the text kept for
`LASTERROR`); `REQUESTERS ON` shows them again.

```rexx
/* a letter from a template */
ADDRESS 'QUILL.1'
OPTIONS RESULTS
'OPEN Work:Letters/Template.docx'
'GOTOEND'
'TEXT Yours sincerely,'
'EXPORTPDF RAM:Letter.pdf'
'WORDCOUNT STEM wc.'
SAY wc.WORDS 'words on' wc.PAGES 'pages'
```

## Converting on a PC

`tools/quillconv.c` is Quill's converter for a PC's Shell (Linux, macOS, Windows with a C compiler):
the same core code as Quill on the Amiga, without the window.

```
cc -std=c99 -O2 core/*.c tools/quillconv.c -o quillconv
./quillconv [-from N] [-to N] [-dpi N] [-title T] [-author A] [-subject S] [-q] FONTDIR IN OUT
./quillconv fonts Guide.md Guide.pdf          # laid out with the TrueType fonts in fonts/
./quillconv fonts Report.docx Report.odt
```

It reads every format Quill reads (by its contents, else its name) and writes the format OUT's name
ends in: `.docx`, `.odt`, `.rtf`, `.html`, `.md`, `.txt` and the rest of Save As, `.pdf` through the
layout, `.png` or `.iff` page pictures. Exit status 0 when written, 5 when something was left out on
reading (said on the standard error), 10 when it couldn't be read or written. `build.sh` builds it
and tries it beside the native tests.

## Printing

- **How:** **Print** draws each page at 150 dpi with the same code as the screen. It sends the page to printer.device as a graphic dump in bands, so it uses the printer chosen in Prefs/Printer, or TurboPrint if that is installed.
- **Tested:** only as far as opening printer.device. The emulated AROS used for testing has no printer, and Quill reports that properly. The printing code itself has not run yet.
- **For the best output:** **Export PDF** gives the best result where a PDF can be printed.

## Speed

Measured on a 158-page document of 78,000 words (WordCraft's own output), in FS-UAE emulating a 68040 without its JIT:

- **Opening:** reading the .docx takes 2.8 s.
  - **First pages:** laying out the first seven pages takes 0.12 s, and the window is ready 2 s after the file is read.
  - **The rest:** the other pages are laid out in the background in about 25 s, while you can already work.
- **PDF:** exporting a page with a table takes a few seconds, mostly compressing the embedded fonts.
- **Typing:** about 10 keystrokes a second, with no keystrokes lost. When keys arrive faster than the screen can follow, Quill takes them all first and draws once.
- **Moving and scrolling:** moving the caret within the view draws only the caret. A full drawing of the view takes about 0.2 s. A scroll by the cursor keys or the scroll bar moves the picture with the blitter and draws just the new strip, in about 0.09 s.
- **Native comparison:** the same layout takes 0.006 s on a 2.8 GHz PC, against 0.48 s for WordCraft to make the PDF.
- **Numbers:** layout uses no floating point. All lengths are integer twips (1/20 point), as in Word's own files, and widths come from per-size tables of character widths, so measuring text is a table lookup.

## Why C, not a port

WordCraft is 296,000 lines of Rust with an interface drawn by egui on the GPU. Porting it as it stands to a 68040 doesn't work well:

- **No target:** Rust has no AmigaOS target.
- **No FPU code:** the 68k backend of current Rust (LLVM 23) emits no FPU instructions at all, even for a 68040 with `+isa-68882`. Every floating-point operation becomes a software call, in a layout engine made of floating point.
- **Size:** the command-line tool alone is a 36 MB binary.
- **The interface:** it would need replacing anyway.

Quill takes WordCraft's ideas instead and keeps everything in integers:

- **Commands:** everything is a command.
- **Layout:** paragraph layout is cached, and line spacing and pagination follow Word's behaviour.
- **Fonts:** metric-compatible fonts stand in for Word's.

## Building

```
./build.sh          # native tests, then the Amiga binary (vbcc, NDK 3.2, MUI 3.8 developer headers)
python3 tools/mkamigafonts.py fonts-amiga     # the screen fonts (needs fontTools and Pillow)
```

The MUI headers come from Aminet's `dev/mui/mui38dev.lha`. That archive may only be redistributed whole, so it is not included. `build.sh` expects its `C/Include` in `/opt/amiga/mui/include` (or set `MUI=`).

## Roadmap

- **Pictures and objects:**
  - editing text in grouped shapes
  - drawing canvases
  - adjust handles on shapes (their yellow diamonds)
- **Page furniture:**
  - tables in headers and footers (read now as their text)
  - comment balloons showing their formatting (it is kept and saved)
- **Styles:** linked paragraph and character styles; tab stops and borders in the Modify Style window; selecting text with the same formatting.
- **Fonts:** choosing a variable font's other designs (weights, widths); antialiased text on RTG screens without AAText.
- **Review:** replies to comments; tracked formatting changes.
- **PDF:** font subsetting, so files are smaller (whole fonts are embedded now).
- **Speed:** blitter scrolling sideways too, and for pages whose headers have pictures in them without laying the headers out again.

## Licences

- **Quill:** the code is new, written for this project. It borrows WordCraft's ideas but none of its code. The GIF, BMP and IFF ILBM readers and the PNG and JPEG writers (core/picfmt.c) come from Easel, the Amiga paint program by Quill's author.
- **WordCraft:** one exception to the above: core/smartedit.c (SmartArt, WP15c) ports parts of WordCraft's SmartArt code (its diagram parts and several layouts, crates/docx/src/smart_art.rs), MIT licence, Copyright (c) 2026 ArtCraft Team and the WordCraft contributors, as the file says.
- **WordCraft** (MIT OR Apache-2.0, © its authors; see its LICENSE-MIT, NOTICE and ATTRIBUTION.md): core/protect.c hashes a Restrict Editing password the way WordCraft's crates/docx/src/crypt.rs does (Word's legacy key as reversed hex, the iteration number after the hash), written again in C.
- **Its licence:** the GNU General Public License, version 2 (GPL-2.0-only); see `LICENSE`. The parts by other people listed here keep their own licences, all of which allow this.
- **WordCraft (MIT OR Apache-2.0, © the WordCraft authors):** the equation editor (WP14b) takes its gallery templates and symbol sets from WordCraft's `math_gallery.rs` (core/mathgal.c) and follows its `math_edit.rs` rules for moving and deleting in an equation, written again in C (core/mathedit.c). WordCraft's MIT licence asks that its copyright notice and licence go with copies of that material.
- **TrueType fonts:** Liberation (Red Hat, Google), Carlito and Caladea, under the SIL Open Font License 1.1. See `TrueType/LICENSE-fonts.txt`.
- **Word list:** `Dict/british-english` is SCOWL's British English list (Copyright 2000-2011 Kevin Atkinson and others), used under its permissive licence: see `Dict/LICENSE-dict.txt`.
- **Thesaurus:** `Dict/th_en.dat` is made (by `tools/mkthes.py`) from LibreOffice's `th_en_US_v2`, a MyThes thesaurus made from WordNet. WordNet is Copyright Princeton University, used under the WordNet licence: see `Dict/LICENSE-thesaurus.txt`.
- **Hyphenation patterns:** besides the British English ones (`Dict/README_hyph_en_GB.txt`), `Dict/hyph_de_DE.dic`, `hyph_fr_FR.dic`, `hyph_es_ES.dic`, `hyph_it_IT.dic`, `hyph_pt_PT.dic`, `hyph_nl_NL.dic` and `hyph_pl_PL.dic` are made (by `tools/mkhyph.py`) from the hyph-utf8 project's patterns, under the MIT licence (Portuguese: BSD 3-clause; Italian and Polish offer MIT among others). Each one's authors, copyright and licence are in the `.txt` beside it, and the licences' texts in `Dict/LICENSE-hyph.txt`.
- **Hunspell:** Quill reads Hunspell's dictionary format with code of its own, written from the format's documentation (hunspell(5)); no Hunspell code is in Quill, and no Hunspell dictionary ships with it.
- **Screen fonts:** the screen fonts in `Fonts/` are renderings of those fonts, so they are modified versions under the same licence. They are renamed QuillSerif, QuillSans, QuillMono, QuillSansC and QuillSerifC, as the licence requires of modified versions.
