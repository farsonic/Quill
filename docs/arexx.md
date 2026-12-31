# Quill's ARexx port

Quill opens an ARexx port named `QUILL.1` when it starts (`QUILL.2`, `QUILL.3`... for more copies) on MUI; AROS's Zune is said not to number ports, so there it would be `QUILL` (only MUI 3.8 on Copperline has been checked; `DEBUG=` logs the name). The scripts in Rexx/ try `QUILL.1`, then `QUILL`.
Scripts send it commands with `ADDRESS 'QUILL.1'`; RexxMast must be running (`SYS:System/RexxMast`, or
`RexxMast` in the startup-sequence). Run a script from a Shell with `rx script.rexx`, or from Quill's
own menus where your MUI settings offer it.

The commands are done by `core/rexx.c`, the same code on the Amiga and in the native tests
(`tests/test_wp_arexx.c`); `Rexx/TestAll.rexx` runs every one of them on a real Quill and checks the
answers. This page describes Quill's own 115 commands; every menu and ribbon command can also be run by
its name (821 of them, listed in [arexx-commands.md](arexx-commands.md), made by `tools/mkrexx.py`
from the command tables).

## Conventions

- **Arguments** follow AmigaDOS ReadArgs templates, as Shell commands do: `/A` must be given, `/K`
  needs its keyword (`FROM=2` or `FROM 2`), `/S` is a switch, `/N` a number, `/F` takes the rest of the
  line, `/M` several values. Keywords may be in any case. Put text with spaces in "double quotes"
  (`*"` inside them is a quote, `*N` a new line, `*E` an escape) or give it last to an `/F` argument (spaces at its start are dropped unless it is quoted).
- **Text** is Latin-1, as ARexx's strings are; Quill converts to and from its UTF-8 documents.
- **Positions:** paragraphs are counted from 1, characters within a paragraph from 0. A picture, a
  note's number or a field's mark counts as one character; fields' hidden marks are not counted.
- **Lengths** are points unless they say `cm`, `mm`, `in`, `pt`, `pi` or `tw` (twips): `LEFT=2.5cm`.
- **Colours** are `RRGGBB` in hex (`FF0000`, `#FF0000` or `$FF0000`), or `AUTO` (`NONE` for highlight).
- **Results** go into `RESULT` when the script has `OPTIONS RESULTS`. Commands that take `VAR` put the
  result in the variable named instead; commands that take `STEM` put lists in `stem.1`, `stem.2`...
  with `stem.COUNT` and `stem.0` the count, and records in `stem.FIELD`. Without `STEM`, a list comes
  in `RESULT` one entry a line (lines joined with a line feed, `'0a'x`), a record as
  `KEY=value KEY="value with spaces"`.
- **Return codes** (`RC`): 0 done; 5 nothing to do or nothing found (FIND, REPLACE, GOTO a bookmark,
  DELETE at the end, TOC UPDATE without one...); 10 an error: a bad argument, a file that couldn't be
  read or written, out of memory (`LASTERROR` gives the sentence); 20 a command or template Quill
  doesn't know.
- **Requesters:** while a command from a script runs, Quill shows no requesters: the last button
  (Cancel, No) is taken, file requesters are cancelled, and the requester's text becomes `LASTERROR`.
  `REQUESTERS ON` shows them to the user again; `REQUESTERS OFF` hides them.
- **Undo:** every editing command is one undo step, as the same command from the menus is.
- A header, footer or note being edited is closed first: commands work on the document's body.

MUI's own commands are there too: `QUIT`, `HIDE`, `SHOW`, `INFO`, `HELP` (see MUI's documentation).

## Documents and windows

| Command | Template | What it does, what it gives |
|---|---|---|
| `NEW` | | A new blank document (in the window if it is empty and untouched, else a new window). |
| `OPEN` | `FILE/A` | Opens a file in any format Quill reads. RC 10 with the reason if it can't. |
| `SAVE` | | Saves the document to its file (RC 10 if it has none yet: use SAVEAS). |
| `SAVEAS` | `FILE/A,FORMAT/K` | Saves to FILE, which becomes the document's file. The format is FILE's ending, or FORMAT (`docx`, `odt`, `rtf`, `html`, `md`, `txt`, `pdf`... the ending is then put on FILE). |
| `EXPORT` | `FILE/A,FORMAT/K,FROM/K/N,TO/K/N` | A copy in another format; the document keeps its own file and stays changed if it was. FROM and TO: pages of a PDF. |
| `EXPORTPDF` | `FILE/A,FROM/K/N,TO/K/N` | The document as a PDF (Export PDF's options), pages FROM to TO (from 1; all by default). |
| `CLOSE` | `FORCE/S` | Closes the window (FORCE: without asking to save). RC 5 if it wasn't closed; the last window: use QUIT. |
| `PRINT` | | Prints (RC 10 if the printer can't be used). |
| `ACTIVATE` | | The window to the front, activated. |
| `WINDOWS` | `VAR/K,STEM/K` | The open windows' files (`(Untitled)` for new ones), in order. |
| `WINDOW` | `NUMBER/A/N` | Window NUMBER (from 1, as WINDOWS lists them) becomes the one commands act on. |
| `GETFILENAME` | `VAR/K` | The document's file, `""` if none. |
| `DOCINFO` | `VAR/K,STEM/K` | A record: FILENAME, TITLE, AUTHOR, SUBJECT, KEYWORDS, COMMENTS, CATEGORY, COMPANY, MANAGER, PARAGRAPHS, WORDS, CHARACTERS, PAGES, STYLES, TABLES, COMMENTCOUNT, MODIFIED (0/1), TRACKING (0/1). |
| `PROPERTIES`, `SETPROPERTY` | `TITLE/K,AUTHOR/K,SUBJECT/K,KEYWORDS/K,COMMENTS/K,CATEGORY/K,COMPANY/K,MANAGER/K,STATUS/K` | Sets the document's properties (File > Info). |
| `MODIFIED` | `VAR/K` | 1 if the document has changes not saved, else 0. |

## Text and the selection

| Command | Template | What it does, what it gives |
|---|---|---|
| `TEXT`, `INSERT` | `TEXT/A/F` | Types the text at the caret (replacing the selection), as typing does. |
| `NEWPARAGRAPH`, `TAB`, `LINEBREAK`, `PAGEBREAK` | | A new paragraph, a tab, a line break, a page break. |
| `DELETE` | `COUNT/N` | The selection, else COUNT (1) characters after the caret. RC 5 at the end. |
| `BACKSPACE` | `COUNT/N` | The selection, else COUNT characters before the caret. |
| `GETTEXT` | `ALL/S,PARAGRAPH/K/N,VAR/K,STEM/K` | The selection's text, else the caret's paragraph; ALL: the whole document; PARAGRAPH=n: that paragraph. Paragraphs joined by a line feed; with STEM a paragraph an entry. |
| `SELECT` | `ALL/S,NONE/S,WORD/S,SENTENCE/S,WHOLEPARAGRAPH/S,PARAGRAPH/K/N,CHAR/K/N,TOPARAGRAPH/K/N,TOCHAR/K/N,COUNT/K/N` | Selects: everything, nothing (the caret stays), the caret's word, sentence or paragraph, or from PARAGRAPH/CHAR to TOPARAGRAPH/TOCHAR (its end if TOCHAR isn't given), or COUNT characters from PARAGRAPH/CHAR. |
| `SELECTALL` | | Everything. |
| `GETSELECTION`, `GETCURSOR` | `VAR/K,STEM/K` | A record: PARAGRAPH, CHAR (the caret), ANCHORPARAGRAPH, ANCHORCHAR (the other end), SELECTED (0/1), PARAGRAPHS (how many), INTABLE (0/1). |
| `GOTO` | `PARAGRAPH/N,CHAR/K/N,TOP/S,END/S,BOOKMARK/K` | The caret to a paragraph (and character), the top, the end, or a bookmark (selected). RC 5 if there's no such paragraph or bookmark. |
| `GOTOTOP`, `GOTOEND` | | The caret to the start or the end. |
| `MOVE` | `BY/N,WORDS/S,PARAGRAPHS/S,EXTEND/S` | The caret BY characters (words, paragraphs; negative: back); EXTEND keeps the selection's other end. |
| `FIND` | `TEXT/A,CASE/S,WORDS/S,BACKWARDS/S,VAR/K` | Selects the next match after the selection (before it, BACKWARDS); CASE: match case, WORDS: whole words. 1, or RC 5 if not found. |
| `REPLACE` | `FIND/A,WITH/A,CASE/S,WORDS/S,ALL/S,VAR/K` | Replaces the selection if it matches, else the next match; ALL: every match (one undo step). How many; RC 5 if none. |
| `CUT`, `COPY`, `PASTE` | | Through the clipboard, as the menus do. |
| `UNDO`, `REDO` | | One step. |

## Formatting

| Command | Template | What it does, what it gives |
|---|---|---|
| `BOLD`, `ITALIC`, `UNDERLINE`, `STRIKE`, `SUPERSCRIPT`, `SUBSCRIPT`, `CAPS` | `ON/S,OFF/S` | Turned on or off for the selection (or what is typed next); neither: turned over, as the button does. |
| `FONT` | `NAME/A/F` | The font. |
| `SIZE` | `POINTS/A` | The size: `12`, `10.5`, `14pt`, `0.5cm`. 1 to 1600 points. |
| `COLOR`, `COLOUR` | `RGB/A` | The text colour (`AUTO`: automatic). |
| `HIGHLIGHT` | `RGB/A` | The highlight (`NONE`: none). |
| `GETFORMAT` | `VAR/K,STEM/K` | A record of the formatting at the caret (the selection's start): FONT, SIZE, BOLD, ITALIC, UNDERLINE, STRIKE, SUPERSCRIPT, SUBSCRIPT, CAPS, SMALLCAPS, HIDDEN (0/1), COLOR, HIGHLIGHT, CHARSTYLE, STYLE, ALIGN (LEFT CENTER RIGHT JUSTIFY DISTRIBUTE), LEFT, RIGHT, FIRST, BEFORE, AFTER (points), LINESPACING (lines, or points), LINERULE (LINES ATLEAST EXACT), LIST, LEVEL, KEEPNEXT, KEEPLINES, PAGEBREAK, OUTLINELEVEL. |
| `SETFORMAT` | `FONT/K,SIZE/K,BOLD/K,ITALIC/K,UNDERLINE/K,STRIKE/K,SUPERSCRIPT/K,SUBSCRIPT/K,CAPS/K,SMALLCAPS/K,HIDDEN/K,COLOR=COLOUR/K,HIGHLIGHT/K` | Several at once; switches take 1/0 (or ON/OFF, YES/NO). One undo step. |
| `SETPARAGRAPH` | `ALIGN/K,LEFT/K,RIGHT/K,FIRST/K,BEFORE/K,AFTER/K,LINESPACING/K,KEEPNEXT/K,KEEPLINES/K,PAGEBREAK/K,OUTLINELEVEL/K,TABS/K` | The selected paragraphs: alignment, indents (FIRST negative: hanging), space before and after, line spacing (`1`, `1.5`, `2` lines; `14pt` at least; `=14pt` exactly), keep with next, keep lines together, page break before (1/0), outline level (0 body text to 9), tab stops (TABS, below). |
| `ALIGN` | `MODE/A` | LEFT, CENTER (CENTRE), RIGHT, JUSTIFY or DISTRIBUTE. |
| `BULLETS`, `NUMBERING` | | Bullets or numbering on or off, as the buttons. |
| `INDENT`, `OUTDENT` | | The indent a step more or less (a list's level in a list). |
| `CLEARFORMAT` | | Clear All Formatting. |

## Styles and the document's look

| Command | Template | What it does, what it gives |
|---|---|---|
| `STYLE` | `NAME/A/F` | Applies a paragraph style to the selected paragraphs, or a character style to the selection, by its name as Quill shows it (`Heading 1`) or its id (`Heading1`). |
| `GETSTYLE` | `VAR/K` | The caret's paragraph style. |
| `STYLES` | `PARAGRAPH/S,CHARACTER/S,VAR/K,STEM/K` | The document's styles (only paragraph or character ones). |
| `NEWSTYLE` | `NAME/A,BASEDON/K,CHARACTER/S` | A new paragraph (CHARACTER: character) style from the formatting at the caret, based on BASEDON. RC 10 if the name is taken. |
| `DELETESTYLE` | `NAME/A/F` | Deletes a style (not Normal or the built-in ones Quill needs). |
| `STYLEPAGEBREAK` | `NAME/A,ON/S,OFF/S` | Page break before on (or off) in a paragraph style: every chapter on a new page. |
| `STYLESET` | `NAME/A/F` | A style set from the Design tab, by name (Quill, Modern, Classic, Elegant, Simple, Bold) or number (from 1). |
| `THEMEFONTS` | `NAME/A/F` | The fonts for headings and body: `Times New Roman / Arial`, `Calibri / Cambria`, `Calibri`, `Cambria / Calibri`, `Arial`, `Times New Roman` (or 1-6). |
| `COLORSET`, `COLOURSET` | `NAME/A/F` | The headings' colours: Quill, Blue, Blue Green, Green, Orange, Red, Violet, Grey (or 1-8). |

## A book: contents, headers and footers

| Command | Template | What it does, what it gives |
|---|---|---|
| `TOC` | `UPDATE/S` | A table of contents at the caret (a "Contents" title and the headings with their pages); the caret goes after it. UPDATE: the existing one brought up to date wherever it is (RC 5 if there is none). |
| `HEADER`, `FOOTER` | `TEXT/F,ALIGN/K,TABS/K,FIRSTPAGE/S,SAMEFIRST/S` | The document's header or footer (and every section's own), one paragraph in the Header or Footer style: `%p` the page number, `%n` the number of pages, `%%` a percent sign. ALIGN LEFT (headers' default), CENTER (footers'), RIGHT. FIRSTPAGE: a different first page, left empty; SAMEFIRST: the first page like the others. No text: none. The Header and Footer styles, made as Word's when the document has none, have a centre tab at the middle of the text width and a right tab at its right edge, so `HEADER ALIGN=LEFT 'Title'||'09'x||'09'x||'%p'` puts the page number against the right margin; TABS (below) gives the paragraph other stops instead. |

**Tab stops (TABS=).** A list of stops separated by commas or spaces, each a kind, a position and
an optional leader: `L` left (the default), `C` centre, `R` right, `D` decimal; the position in whole
twips (`R9026`) or a length with its unit (`C8cm`, `L2in`, `R450pt`, `12.5mm`); the leader after a slash:
`/DOT`, `/HYPHEN`, `/LINE` or `/NONE`. For example `SETPARAGRAPH TABS="R16cm/DOT,C8cm,L2in"`. Stops are
put in order; up to 16; two at one place, or a bar tab (`B`, which Quill doesn't keep), are refused with
RC 10. `TABS=NONE` (or `TABS=""`) clears them. GETFORMAT gives them back in the same form, in
`TABS` (twips: `L2880,C4536,R9072/DOT`).

## Tables

| Command | Template | What it does, what it gives |
|---|---|---|
| `INSERTTABLE` | `ROWS/A/N,COLUMNS/A/N` | A table at the caret (1-255 rows, 1-64 columns); the caret goes into the first cell. |
| `TABLEINFO` | `TABLE/K/N,VAR/K,STEM/K` | A record: TABLES (in the document), INTABLE, ROWS, COLUMNS, ROW, COLUMN (the caret's cell, 0 outside) of the caret's table or table TABLE (from 1). |
| `GETCELL` | `ROW/A/N,COLUMN/A/N,TABLE/K/N,VAR/K` | A cell's text (rows and columns from 1, of the caret's table or TABLE, else the first). |
| `SETCELL` | `ROW/A/N,COLUMN/A/N,TABLE/K/N,TEXT/F` | A cell's text replaced. |
| `GOTOCELL` | `ROW/A/N,COLUMN/A/N,TABLE/K/N` | The caret into a cell. |
| `TABLEROW` | `ABOVE/S,BELOW/S,DELETE/S` | A row above or below the caret's (below by default), or the row deleted. |
| `TABLECOLUMN` | `LEFT/S,RIGHT/S,DELETE/S` | A column left or right of the caret's (right by default), or the column deleted. |
| `DELETETABLE`, `MERGECELLS` | | The caret's table deleted; the selected cells merged. |
| `SPLITCELL` | `COLUMNS/N,ROWS/K/N` | The caret's cell split (1-20 each; 2 columns by default). |
| `TABLESORT` | `COLUMN/N,DESCENDING/S,NUMERIC/S,HEADER/S` | The table's rows sorted by a column (1 by default); HEADER keeps the first row. |
| `TABLESTYLE` | `NAME/A/F` | A table style by name (`Table Grid`, `Grid Table 4 - Accent 1`...). |
| `TABLETOTEXT` | `SEPARATOR/K` | The table as text, cells separated by TAB (default), COMMA, PARAGRAPH or a character. |
| `TEXTTOTABLE` | `SEPARATOR/K` | The selected paragraphs as a table, split at the separator. |

## Fields, bookmarks, links, comments, tracked changes

| Command | Template | What it does, what it gives |
|---|---|---|
| `INSERTFIELD` | `CODE/A/F` | A field with its code (`DATE \@ "d MMMM yyyy"`, `PAGE`, `NUMPAGES`, `MERGEFIELD Name`...), its result worked out. |
| `UPDATEFIELDS` | `ALL/S,VAR/K` | The selection's fields (ALL, or no selection: every field) brought up to date; how many. |
| `FIELDS` | `VAR/K,STEM/K` | Every field's code, in order. |
| `FIELDCODES` | `ON/S,OFF/S` | Field codes shown or results (neither: turned over). |
| `BOOKMARK` | `NAME/A` | A bookmark on the selection (or at the caret). |
| `BOOKMARKS` | `VAR/K,STEM/K` | The bookmarks' names (not Quill's hidden `_` ones). |
| `LINK` | `URL/A,TEXT/K/F` | A link on the selection, or TEXT put in as a link. |
| `COMMENT` | `TEXT/A/F,AUTHOR/K` | A comment on the selection (the caret's paragraph if nothing is selected). Give AUTHOR before the text. |
| `COMMENTS` | `VAR/K,STEM/K` | Each comment as `author: text`. |
| `TRACKCHANGES` | `ON/S,OFF/S` | Track Changes on or off (neither: turned over). |
| `ACCEPTALL`, `REJECTALL` | | Every tracked change accepted or rejected. |
| `NEXTCHANGE` | | The next tracked change selected. |

## Mail merge

| Command | Template | What it does, what it gives |
|---|---|---|
| `MERGEDATA` | `FILE/A,VAR/K` | The recipients from a file (CSV, tab-separated, .xlsx, .docx table...); how many records. |
| `MERGEFIELD` | `NAME/A` | A merge field for column NAME at the caret. |
| `MERGEINFO` | `VAR/K,STEM/K` | A record: SOURCE, RECORDS, COLUMNS, NAMES (the columns' names, comma-separated). |
| `MAILMERGE` | `OUTPUT/A,FROM/K/N,TO/K/N,EACH/S,VAR/K` | Records FROM to TO (from 1; all by default) merged into OUTPUT: a document in OUTPUT's format, or a PDF (EACH: a PDF a record, named OUTPUT with `_1`, `_2`... before its ending). How many records. |

## Counts, spelling and the program

| Command | Template | What it does, what it gives |
|---|---|---|
| `WORDCOUNT` | `VAR/K,STEM/K` | A record: WORDS, CHARACTERS, CHARACTERSNOSPACES, PARAGRAPHS (not empty ones), PAGES. |
| `GETWORDS`, `GETPAGES` | `VAR/K` | The number of words, of pages. |
| `CHECKWORD` | `WORD/A,VAR/K,STEM/K` | 1 if the spelling dictionary knows the word, else 0; with STEM, suggestions in it. |
| `VERSION` | `VAR/K` | `Quill 0.16-test6` (the program's name and version). |
| `REQUESTERS` | `ON/S,OFF/S` | Requesters shown during commands or not (off at start). |
| `LASTERROR` | `VAR/K` | The sentence for the last command that gave RC 5 or 10 (`""` after one that worked). |
| `COMMANDS` | `MENUS/S,VAR/K,STEM/K` | Every command's name: Quill's own, then the menus' and ribbon's (MENUS: only those). |
| `QUILLHELP` | `COMMAND/A,VAR/K` | A command's template (for a menu or ribbon command, `ENTRY/K/N` and its label). |
| `CMD` | `NAME/A,ENTRY/K/N` | A menu or ribbon command by name (as arexx-commands.md lists them) or number; ENTRY chooses entry n (from 0) of a ribbon list. Done as choosing it from the menus: dialogs it opens stay open. |
| any name in arexx-commands.md | `ENTRY/N` | The same as `CMD name`: `'ZOOM100'`, `'STYLESDD 3'`. |

## Examples

The `Rexx` drawer holds:

- `Letter.rexx`: a letter from a template, exported as a PDF.
- `WordCount.rexx`: the document's counts and properties.
- `FindReplace.rexx OLD NEW`: replaces every OLD by NEW and says how many.
- `MakeBook.rexx`: a book from chapters (headings with page breaks, a table of contents, page numbers).
- `Table.rexx`: a table filled from ARexx and sorted.
- `MailMerge.rexx DATA OUTPUT`: letters from a CSV file into a PDF.
- `ExportAll.rexx`: the document in every format Quill writes, beside it in `RAM:`.
- `TestAll.rexx`: runs every command and checks what comes back (`rx TestAll.rexx` with Quill
  running; it writes `RAM:QuillRexxTest.log` and says how many checks passed).

```rexx
/* every heading of the document */
ADDRESS 'QUILL.1'
OPTIONS RESULTS
'DOCINFO STEM info.'
DO p = 1 TO info.PARAGRAPHS
  'GOTO PARAGRAPH' p
  'GETSTYLE'
  IF LEFT(RESULT, 7) = 'Heading' THEN DO
    'GETTEXT PARAGRAPH' p
    SAY RESULT
  END
END
```
