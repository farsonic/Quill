/* TestAll.rexx - runs every one of Quill's ARexx commands and checks what comes back.
   With Quill running: rx TestAll.rexx [PORT]   (QUILL by default)
   It works in a new document of its own, writes its files to RAM:, logs each check to
   RAM:QuillRexxTest.log and ends with "TestAll: n checks, m failed" (RC 0 when none failed).
   It doesn't print. Requesters are off while it runs (REQUESTERS OFF). */
OPTIONS RESULTS
PARSE ARG port .
IF port = '' THEN port = 'QUILL'
IF ~SHOW('P', port) & SHOW('P', 'QUILL.1') THEN port = 'QUILL.1'     /* (a second copy's port is numbered) */
IF ~SHOW('P', port) THEN DO; SAY 'TestAll: Quill''s port' port 'isn''t open'; EXIT 20; END
ADDRESS VALUE port
CALL OPEN('log', 'RAM:QuillRexxTest.log', 'W')
pass = 0; fails = 0; nl = '0a'x

'REQUESTERS OFF';                         CALL chk 'REQUESTERS OFF', rc = 0
'VERSION';                                CALL chk 'VERSION', rc = 0 & LEFT(RESULT, 6) == 'Quill '
CALL note 'testing' RESULT 'through' port
'WINDOWS STEM w.'
nw = w.COUNT
'NEW';                                    CALL chk 'NEW', rc = 0
'WINDOWS STEM w.';                        CALL chk 'WINDOWS', rc = 0 & w.COUNT >= 1 & w.0 = w.COUNT
'GETFILENAME';                            CALL chk 'GETFILENAME of a new document', rc = 0 & RESULT == ''
'MODIFIED';                               CALL chk 'MODIFIED of a new document', rc = 0 & RESULT = 0

/* ---- text and the selection */
'TEXT Alpha beta gamma.';                 CALL chk 'TEXT', rc = 0
'NEWPARAGRAPH';                           CALL chk 'NEWPARAGRAPH', rc = 0
'INSERT Second paragraph here.';          CALL chk 'INSERT', rc = 0
'NEWPARAGRAPH'
'TEXT third one'
'GETTEXT ALL';                            CALL chk 'GETTEXT ALL', rc = 0 & RESULT == 'Alpha beta gamma.' || nl || 'Second paragraph here.' || nl || 'third one'
'GETTEXT PARAGRAPH 2';                    CALL chk 'GETTEXT PARAGRAPH', RESULT == 'Second paragraph here.'
'GETTEXT ALL STEM t.';                    CALL chk 'GETTEXT STEM', rc = 0 & t.COUNT = 3 & t.3 == 'third one'
'GETTEXT ALL VAR v';                      CALL chk 'GETTEXT VAR', rc = 0 & v == t.1 || nl || t.2 || nl || t.3
'MODIFIED';                               CALL chk 'MODIFIED after typing', RESULT = 1
'GETSELECTION STEM s.';                   CALL chk 'GETSELECTION', rc = 0 & s.PARAGRAPH = 3 & s.CHAR = 9 & s.SELECTED = 0 & s.PARAGRAPHS = 3
'GETCURSOR';                              CALL chk 'GETCURSOR as a record', POS('PARAGRAPH=3', RESULT) > 0
'GOTOTOP';                                CALL chk 'GOTOTOP', rc = 0 & pos() == '1 0'
'GOTOEND';                                CALL chk 'GOTOEND', rc = 0 & pos() == '3 9'
'GOTO PARAGRAPH 2 CHAR 7';                CALL chk 'GOTO PARAGRAPH CHAR', rc = 0 & pos() == '2 7'
'GOTO PARAGRAPH 99';                      CALL chk 'GOTO a paragraph that isn''t there: RC 5', rc = 5
'GOTO TOP';                               CALL chk 'GOTO TOP', pos() == '1 0'
'MOVE BY 6';                              CALL chk 'MOVE', rc = 0 & pos() == '1 6'
'MOVE BY 1 WORDS';                        CALL chk 'MOVE WORDS', rc = 0 & pos() == '1 11'
'MOVE BY 1 PARAGRAPHS';                   CALL chk 'MOVE PARAGRAPHS', pos() == '2 0'
'SELECT WORD';                            'GETTEXT'
                                          CALL chk 'SELECT WORD', RESULT == 'Second'
'SELECT WHOLEPARAGRAPH';                  'GETTEXT'
                                          CALL chk 'SELECT WHOLEPARAGRAPH', RESULT == 'Second paragraph here.'
'SELECT PARAGRAPH 1 CHAR 6 COUNT 4';      'GETTEXT'
                                          CALL chk 'SELECT PARAGRAPH CHAR COUNT', RESULT == 'beta'
'SELECT PARAGRAPH 1 CHAR 6 TOPARAGRAPH 2 TOCHAR 6'; 'GETTEXT'
                                          CALL chk 'SELECT ... TOPARAGRAPH TOCHAR', RESULT == 'beta gamma.' || nl || 'Second'
'SELECT NONE';                            'GETSELECTION STEM s.'
                                          CALL chk 'SELECT NONE', s.SELECTED = 0
'GOTO PARAGRAPH 1 CHAR 2'; 'SELECT SENTENCE'; 'GETTEXT'
                                          CALL chk 'SELECT SENTENCE', LEFT(RESULT, 10) == 'Alpha beta'
'SELECTALL';                              'GETSELECTION STEM s.'
                                          CALL chk 'SELECTALL', s.SELECTED = 1 & s.ANCHORPARAGRAPH = 1 & s.PARAGRAPH = 3
'SELECT ALL';                             CALL chk 'SELECT ALL', rc = 0
'GOTOTOP'
'FIND beta';                              CALL chk 'FIND', rc = 0 & RESULT = 1
'GETTEXT';                                CALL chk 'FIND selects it', RESULT == 'beta'
'FIND nowhere-at-all';                    CALL chk 'FIND not found: RC 5', rc = 5
'LASTERROR';                              CALL chk 'LASTERROR after RC 5', RESULT ~== ''
'GOTOEND'; 'FIND alpha BACKWARDS';        CALL chk 'FIND BACKWARDS', rc = 0 & pos() == '1 5'
'GOTOTOP'; 'FIND Alpha CASE';             CALL chk 'FIND CASE', rc = 0
'GOTOTOP'; 'FIND alpha CASE';             CALL chk 'FIND CASE not matching: RC 5', rc = 5
'GOTOTOP'; 'FIND par WORDS';              CALL chk 'FIND WORDS', rc = 5
'GOTOTOP'
'REPLACE beta BETA';                      CALL chk 'REPLACE', rc = 0 & RESULT = 1
'GETTEXT PARAGRAPH 1';                    CALL chk 'REPLACE did', RESULT == 'Alpha BETA gamma.'
'REPLACE e E ALL';                        CALL chk 'REPLACE ALL', rc = 0 & RESULT = 5
'UNDO';                                   'GETTEXT PARAGRAPH 2'
                                          CALL chk 'UNDO', rc = 0 & RESULT == 'Second paragraph here.'
'REDO';                                   'GETTEXT PARAGRAPH 2'
                                          CALL chk 'REDO', rc = 0 & RESULT == 'SEcond paragraph hErE.'
'UNDO'
'REPLACE zzz yyy ALL';                    CALL chk 'REPLACE nothing: RC 5', rc = 5
'GOTO PARAGRAPH 3 CHAR 0'
'DELETE COUNT 5';                         'GETTEXT PARAGRAPH 3'
                                          CALL chk 'DELETE COUNT', rc = 0 & RESULT == ' one'
'BACKSPACE';                              'GETTEXT ALL STEM t.'
                                          CALL chk 'BACKSPACE joins paragraphs', rc = 0 & t.COUNT = 2 & t.2 == 'Second paragraph here. one'
'TAB';                                    CALL chk 'TAB', rc = 0
'LINEBREAK';                              CALL chk 'LINEBREAK', rc = 0
'GOTOEND'; 'DELETE';                      CALL chk 'DELETE at the end: RC 5', rc = 5
'SELECTALL'; 'DELETE';                    'GETTEXT ALL'
                                          CALL chk 'DELETE the selection', rc = 0 & RESULT == ''

/* ---- the clipboard */
'TEXT copy me'
'SELECTALL'; 'COPY';                      CALL chk 'COPY', rc = 0
'GOTOEND'; 'TEXT " "'; 'PASTE';             CALL chk 'PASTE', rc = 0
'GETTEXT ALL';                            CALL chk 'PASTE gave the text', RESULT == 'copy me copy me'
'SELECT PARAGRAPH 1 CHAR 0 COUNT 5'; 'CUT'; CALL chk 'CUT', rc = 0
'GETTEXT ALL';                            CALL chk 'CUT took it', RESULT == 'me copy me'

/* ---- formatting */
'SELECTALL'; 'DELETE'
'TEXT Plain words here'
'SELECT PARAGRAPH 1 CHAR 6 COUNT 5'
'BOLD ON';                                'GETFORMAT STEM f.'
                                          CALL chk 'BOLD ON', rc = 0 & f.BOLD = 1
'BOLD OFF';                               'GETFORMAT STEM f.'
                                          CALL chk 'BOLD OFF', f.BOLD = 0
'BOLD';                                   'GETFORMAT STEM f.'
                                          CALL chk 'BOLD turned over', f.BOLD = 1
'ITALIC ON'; 'UNDERLINE ON'; 'STRIKE ON'; 'CAPS ON'
'GETFORMAT STEM f.';                      CALL chk 'ITALIC UNDERLINE STRIKE CAPS', f.ITALIC = 1 & f.UNDERLINE = 1 & f.STRIKE = 1 & f.CAPS = 1
'SUPERSCRIPT ON'; 'GETFORMAT STEM f.';    CALL chk 'SUPERSCRIPT', f.SUPERSCRIPT = 1 & f.SUBSCRIPT = 0
'SUBSCRIPT ON';   'GETFORMAT STEM f.';    CALL chk 'SUBSCRIPT turns SUPERSCRIPT off', f.SUBSCRIPT = 1 & f.SUPERSCRIPT = 0
'SUBSCRIPT OFF'; 'STRIKE OFF'; 'CAPS OFF'; 'UNDERLINE OFF'; 'ITALIC OFF'
'FONT Courier New';                       'GETFORMAT STEM f.'
                                          CALL chk 'FONT', rc = 0 & f.FONT == 'Courier New'
'SIZE 14';                                'GETFORMAT STEM f.'
                                          CALL chk 'SIZE', rc = 0 & f.SIZE = 14
'SIZE 10.5';                              'GETFORMAT STEM f.'
                                          CALL chk 'SIZE 10.5', f.SIZE = 10.5
'SIZE 5000';                              CALL chk 'SIZE too big: RC 10', rc = 10
'COLOR FF0000';                           'GETFORMAT STEM f.'
                                          CALL chk 'COLOR', rc = 0 & f.COLOR == 'FF0000'
'COLOUR AUTO';                            'GETFORMAT STEM f.'
                                          CALL chk 'COLOUR AUTO', f.COLOR == 'AUTO'
'COLOR purple';                           CALL chk 'COLOR not a colour: RC 10', rc = 10
'HIGHLIGHT FFFF00';                       'GETFORMAT STEM f.'
                                          CALL chk 'HIGHLIGHT', rc = 0 & f.HIGHLIGHT == 'FFFF00'
'HIGHLIGHT NONE';                         'GETFORMAT'
                                          CALL chk 'GETFORMAT as a record', POS('HIGHLIGHT=NONE', RESULT) > 0
'SETFORMAT FONT=Arial SIZE=12 BOLD=0 ITALIC=1 SMALLCAPS=1 COLOR=0000FF'; 'GETFORMAT STEM f.'
                                          CALL chk 'SETFORMAT', rc = 0 & f.FONT == 'Arial' & f.SIZE = 12 & f.BOLD = 0 & f.ITALIC = 1 & f.SMALLCAPS = 1 & f.COLOR == '0000FF'
'SETFORMAT';                              CALL chk 'SETFORMAT nothing: RC 10', rc = 10
'CLEARFORMAT';                            'GETFORMAT STEM f.'
                                          CALL chk 'CLEARFORMAT', rc = 0 & f.ITALIC = 0 & f.COLOR == 'AUTO'
'ALIGN CENTER';                           'GETFORMAT STEM f.'
                                          CALL chk 'ALIGN', rc = 0 & f.ALIGN == 'CENTER'
'ALIGN SIDEWAYS';                         CALL chk 'ALIGN bad: RC 10', rc = 10
'SETPARAGRAPH ALIGN=JUSTIFY LEFT=1cm FIRST=-0.5cm BEFORE=6 AFTER=12pt LINESPACING=1.5 KEEPNEXT=1'
'GETFORMAT STEM f.';                      CALL chk 'SETPARAGRAPH', rc = 0 & f.ALIGN == 'JUSTIFY' & ABS(f.LEFT - 28.35) < 0.1 & f.BEFORE = 6 & f.AFTER = 12 & f.LINESPACING = 1.5 & f.KEEPNEXT = 1
'SETPARAGRAPH LINESPACING==14pt';         'GETFORMAT STEM f.'
                                          CALL chk 'SETPARAGRAPH exact line spacing', f.LINERULE == 'EXACT' & f.LINESPACING = 14
'SETPARAGRAPH TABS="R16cm/DOT,C8cm,L2in"'; 'GETFORMAT STEM f.'
                                          CALL chk 'SETPARAGRAPH TABS', rc = 0 & f.TABS == 'L2880,C4536,R9072/DOT'
'SETPARAGRAPH TABS=R9026';                'GETFORMAT STEM f.'
                                          CALL chk 'SETPARAGRAPH TABS in twips', f.TABS == 'R9026'
'SETPARAGRAPH TABS=B5cm';                 CALL chk 'SETPARAGRAPH bar tab: RC 10', rc = 10
'SETPARAGRAPH TABS=NONE';                 'GETFORMAT STEM f.'
                                          CALL chk 'SETPARAGRAPH TABS=NONE', f.TABS == ''
'SETPARAGRAPH ALIGN=LEFT LEFT=0 FIRST=0 KEEPNEXT=0 LINESPACING=1 OUTLINELEVEL=0'
'BULLETS';                                'GETFORMAT STEM f.'
                                          CALL chk 'BULLETS', rc = 0 & f.LIST > 0
'INDENT';                                 'GETFORMAT STEM f.'
                                          CALL chk 'INDENT', rc = 0 & f.LEVEL = 2
'OUTDENT';                                'GETFORMAT STEM f.'
                                          CALL chk 'OUTDENT', rc = 0 & f.LEVEL = 1
'BULLETS';                                'GETFORMAT STEM f.'
                                          CALL chk 'BULLETS off', f.LIST = 0
'NUMBERING';                              'GETFORMAT STEM f.'
                                          CALL chk 'NUMBERING', rc = 0 & f.LIST > 0
'NUMBERING'

/* ---- styles */
'STYLE Heading 1';                        'GETSTYLE'
                                          CALL chk 'STYLE and GETSTYLE', rc = 0 & RESULT == 'Heading 1'
'STYLE Nonesuch';                         CALL chk 'STYLE that isn''t there: RC 10', rc = 10
'STYLES PARAGRAPH STEM st.';              CALL chk 'STYLES PARAGRAPH', rc = 0 & st.COUNT > 3 & inlist('st.', 'Normal') & inlist('st.', 'Heading 1')
'NEWSTYLE "My Style" BASEDON Normal';     CALL chk 'NEWSTYLE', rc = 0
'NEWSTYLE "My Style"';                    CALL chk 'NEWSTYLE again: RC 10', rc = 10
'STYLE My Style';                         'GETSTYLE'
                                          CALL chk 'the new style applied', RESULT == 'My Style'
'NEWSTYLE Loud CHARACTER';                CALL chk 'NEWSTYLE CHARACTER', rc = 0
'STYLES CHARACTER STEM st.';              CALL chk 'STYLES CHARACTER', inlist('st.', 'Loud')
'STYLE Normal'
'DELETESTYLE My Style';                   CALL chk 'DELETESTYLE', rc = 0
'STYLE My Style';                         CALL chk 'a deleted style is gone', rc = 10
'STYLEPAGEBREAK "Heading 1" ON';          CALL chk 'STYLEPAGEBREAK ON', rc = 0
'STYLE Heading 1'; 'GETFORMAT STEM f.';   CALL chk 'STYLEPAGEBREAK reaches the paragraph', f.PAGEBREAK = 1
'STYLEPAGEBREAK "Heading 1" OFF';         'GETFORMAT STEM f.'
                                          CALL chk 'STYLEPAGEBREAK OFF', rc = 0 & f.PAGEBREAK = 0
'STYLE Normal'
'STYLESET Modern';                        CALL chk 'STYLESET', rc = 0
'STYLESET 99';                            CALL chk 'STYLESET bad: RC 10', rc = 10
'THEMEFONTS Calibri / Cambria';           CALL chk 'THEMEFONTS', rc = 0
'COLORSET Blue';                          CALL chk 'COLORSET', rc = 0
'COLOURSET 1';                            CALL chk 'COLOURSET', rc = 0
'STYLESET Quill'; 'THEMEFONTS 1'

/* ---- properties */
'PROPERTIES TITLE="A Test" AUTHOR="The Tester" SUBJECT=ARexx'; CALL chk 'PROPERTIES', rc = 0
'SETPROPERTY KEYWORDS="one two" COMPANY=Example'; CALL chk 'SETPROPERTY', rc = 0
'DOCINFO STEM di.';                       CALL chk 'DOCINFO', rc = 0 & di.TITLE == 'A Test' & di.AUTHOR == 'The Tester' & di.SUBJECT == 'ARexx' & di.KEYWORDS == 'one two' & di.COMPANY == 'Example' & di.MODIFIED = 1
'SETPROPERTY';                            CALL chk 'SETPROPERTY nothing: RC 10', rc = 10

/* ---- a book: contents, headers, footers */
'SELECTALL'; 'DELETE'; 'STYLE Normal'
'TEXT Book'; 'NEWPARAGRAPH'
'STYLE Heading 1'; 'TEXT Chapter one'; 'NEWPARAGRAPH'
'STYLE Normal'; 'TEXT Some text.'; 'NEWPARAGRAPH'
'STYLE Heading 1'; 'TEXT Chapter two'; 'NEWPARAGRAPH'
'STYLE Normal'; 'TEXT More text.'
'GOTO PARAGRAPH 2'
'TOC';                                    CALL chk 'TOC', rc = 0
'GETTEXT ALL';                            CALL chk 'TOC lists the headings', POS('Contents', RESULT) > 0 & POS('Chapter two', RESULT) < LASTPOS('Chapter two', RESULT)
'TOC UPDATE';                             CALL chk 'TOC UPDATE', rc = 0
'HEADER A Test Book';                     CALL chk 'HEADER', rc = 0
'FOOTER Page %p of %n FIRSTPAGE';         CALL chk 'FOOTER with page fields', rc = 0
'FOOTER ALIGN=MIDDLE x';                  CALL chk 'FOOTER bad ALIGN: RC 10', rc = 10
'HEADER ALIGN=LEFT A Test Book'||'09'x||'09'x||'%p'; CALL chk 'HEADER title, tab, tab, page', rc = 0
'HEADER TABS="C8cm,R16cm" A Test Book'||'09'x||'09'x||'%p'; CALL chk 'HEADER TABS', rc = 0
'FOOTER TABS=Q1 x';                       CALL chk 'FOOTER bad TABS: RC 10', rc = 10
'PAGEBREAK';                              CALL chk 'PAGEBREAK', rc = 0
'GETPAGES';                               CALL chk 'GETPAGES after a page break', rc = 0 & RESULT >= 2
'WORDCOUNT STEM wc.';                     CALL chk 'WORDCOUNT', rc = 0 & wc.WORDS > 5 & wc.PAGES >= 2 & wc.CHARACTERS >= wc.CHARACTERSNOSPACES
'GETWORDS';                               CALL chk 'GETWORDS', rc = 0 & RESULT = wc.WORDS

/* ---- tables */
'SELECTALL'; 'DELETE'; 'STYLE Normal'
'TEXT Before the table'; 'NEWPARAGRAPH'
'INSERTTABLE ROWS 3 COLUMNS 2';           CALL chk 'INSERTTABLE', rc = 0
'TABLEINFO STEM ti.';                     CALL chk 'TABLEINFO', rc = 0 & ti.TABLES = 1 & ti.INTABLE = 1 & ti.ROWS = 3 & ti.COLUMNS = 2 & ti.ROW = 1 & ti.COLUMN = 1
'SETCELL 1 1 Name';                       CALL chk 'SETCELL', rc = 0
'SETCELL 1 2 Score'; 'SETCELL 2 1 Bob'; 'SETCELL 2 2 7'; 'SETCELL 3 1 Ann'; 'SETCELL 3 2 12'
'GETCELL 2 1';                            CALL chk 'GETCELL', rc = 0 & RESULT == 'Bob'
'GETCELL 9 9';                            CALL chk 'GETCELL outside: RC 10', rc = 10
'GOTOCELL 1 1';                           CALL chk 'GOTOCELL', rc = 0
'TABLESORT COLUMN 2 DESCENDING NUMERIC HEADER'; 'GETCELL 2 1'
                                          CALL chk 'TABLESORT', rc = 0 & RESULT == 'Ann'
'GOTOCELL 3 1'; 'TABLEROW BELOW';         'TABLEINFO STEM ti.'
                                          CALL chk 'TABLEROW BELOW', rc = 0 & ti.ROWS = 4
'TABLEROW DELETE';                        'TABLEINFO STEM ti.'
                                          CALL chk 'TABLEROW DELETE', ti.ROWS = 3
'TABLECOLUMN RIGHT';                      'TABLEINFO STEM ti.'
                                          CALL chk 'TABLECOLUMN RIGHT', rc = 0 & ti.COLUMNS = 3
'TABLECOLUMN DELETE';                     'TABLEINFO STEM ti.'
                                          CALL chk 'TABLECOLUMN DELETE', ti.COLUMNS = 2
'GOTOCELL 1 1'; 'SPLITCELL COLUMNS 2';    'TABLEINFO STEM ti.'
                                          CALL chk 'SPLITCELL', rc = 0 & ti.COLUMNS = 3
'UNDO'
'SELECT PARAGRAPH 3 CHAR 0 TOPARAGRAPH 4'
'MERGECELLS';                             CALL chk 'MERGECELLS', rc = 0
'UNDO'
'GOTOCELL 1 1'; 'TABLESTYLE Table Grid';  CALL chk 'TABLESTYLE', rc = 0
'TABLESTYLE Nonesuch';                    CALL chk 'TABLESTYLE that isn''t there: RC 10', rc = 10
'TABLETOTEXT';                            'TABLEINFO STEM ti.'
                                          CALL chk 'TABLETOTEXT', rc = 0 & ti.TABLES = 0
'GETTEXT ALL STEM t.';                    CALL chk 'TABLETOTEXT with tabs', t.2 == 'Name' || '09'x || 'Score'
'SELECT PARAGRAPH 2 CHAR 0 TOPARAGRAPH 4'
'TEXTTOTABLE';                            'TABLEINFO STEM ti.'
                                          CALL chk 'TEXTTOTABLE', rc = 0 & ti.TABLES = 1 & ti.COLUMNS = 2
'GOTOCELL 1 1'; 'DELETETABLE';            'TABLEINFO STEM ti.'
                                          CALL chk 'DELETETABLE', rc = 0 & ti.TABLES = 0
'DELETETABLE';                            CALL chk 'DELETETABLE outside a table: RC 10', rc = 10

/* ---- fields, bookmarks, links, comments, tracked changes */
'SELECTALL'; 'DELETE'
'TEXT Page '; 'INSERTFIELD PAGE';         CALL chk 'INSERTFIELD', rc = 0
'TEXT " of "'; 'INSERTFIELD NUMPAGES'
'FIELDS STEM fl.';                        CALL chk 'FIELDS', rc = 0 & fl.COUNT = 2 & STRIP(fl.1) == 'PAGE'
'UPDATEFIELDS ALL';                       CALL chk 'UPDATEFIELDS', rc = 0 & RESULT >= 0
'FIELDCODES ON';                          CALL chk 'FIELDCODES ON', rc = 0
'FIELDCODES OFF';                         CALL chk 'FIELDCODES OFF', rc = 0
'NEWPARAGRAPH'; 'TEXT Marked words'
'SELECT WHOLEPARAGRAPH'
'BOOKMARK Here';                          CALL chk 'BOOKMARK', rc = 0
'BOOKMARKS STEM bm.';                     CALL chk 'BOOKMARKS', rc = 0 & bm.COUNT = 1 & bm.1 == 'Here'
'GOTOTOP'; 'GOTO BOOKMARK Here';          'GETTEXT'
                                          CALL chk 'GOTO BOOKMARK', rc = 0 & RESULT == 'Marked words'
'GOTO BOOKMARK Nowhere';                  CALL chk 'GOTO a bookmark that isn''t there: RC 5', rc = 5
'GOTOEND'; 'NEWPARAGRAPH'
'LINK https://example.com TEXT An example'; CALL chk 'LINK', rc = 0
'GETTEXT';                                CALL chk 'LINK typed its text', RESULT == 'An example'
'SELECT WHOLEPARAGRAPH'
'COMMENT AUTHOR=Reviewer Check this';     CALL chk 'COMMENT', rc = 0
'COMMENTS STEM cm.';                      CALL chk 'COMMENTS', rc = 0 & cm.COUNT = 1 & cm.1 == 'Reviewer: Check this'
'TRACKCHANGES ON';                        'DOCINFO STEM di.'
                                          CALL chk 'TRACKCHANGES ON', rc = 0 & di.TRACKING = 1
'GOTOEND'; 'TEXT " kept"'
'NEXTCHANGE';                             CALL chk 'NEXTCHANGE', rc = 0 | rc = 5
'ACCEPTALL';                              CALL chk 'ACCEPTALL', rc = 0
'GETTEXT';                                CALL chk 'ACCEPTALL kept the text', RIGHT(RESULT, 5) == ' kept'
'TEXT " gone"';                            'REJECTALL'
                                          CALL chk 'REJECTALL', rc = 0
'GETTEXT';                                CALL chk 'REJECTALL took the text out', RIGHT(RESULT, 5) == ' kept'
'TRACKCHANGES OFF';                       'DOCINFO STEM di.'
                                          CALL chk 'TRACKCHANGES OFF', rc = 0 & di.TRACKING = 0

/* ---- mail merge */
CALL OPEN('csv', 'RAM:QuillRexxPeople.csv', 'W')
CALL WRITELN('csv', 'Name,Town'); CALL WRITELN('csv', 'Ann,Leeds'); CALL WRITELN('csv', 'Bob,York'); CALL WRITELN('csv', 'Cy,Ely')
CALL CLOSE('csv')
'SELECTALL'; 'DELETE'
'MERGEDATA RAM:QuillRexxPeople.csv';      CALL chk 'MERGEDATA', rc = 0 & RESULT = 3
'MERGEINFO STEM mi.';                     CALL chk 'MERGEINFO', rc = 0 & mi.RECORDS = 3 & mi.COLUMNS = 2 & mi.NAMES == 'Name,Town'
'TEXT Dear '; 'MERGEFIELD Name';          CALL chk 'MERGEFIELD', rc = 0
'TEXT " of "'; 'MERGEFIELD Town'
'MAILMERGE RAM:QuillRexxMerged.docx';     CALL chk 'MAILMERGE to a document', rc = 0 & RESULT = 3
'MAILMERGE RAM:QuillRexxMerged.pdf FROM 2 TO 3'; CALL chk 'MAILMERGE to a PDF', rc = 0 & RESULT = 2 & EXISTS('RAM:QuillRexxMerged.pdf')
'MAILMERGE RAM:x.docx FROM 5';            CALL chk 'MAILMERGE no such records: RC 10', rc = 10
'MERGEDATA RAM:Nonesuch.csv';             CALL chk 'MERGEDATA no file: RC 10', rc = 10

/* ---- files */
'SELECTALL'; 'DELETE'
'TEXT A document for the file commands.'
'SAVE';                                   CALL chk 'SAVE without a file: RC 10', rc = 10
'SAVEAS RAM:QuillRexxA.docx';             CALL chk 'SAVEAS', rc = 0 & EXISTS('RAM:QuillRexxA.docx')
'GETFILENAME';                            CALL chk 'SAVEAS names the document', RESULT == 'RAM:QuillRexxA.docx'
'MODIFIED';                               CALL chk 'SAVEAS leaves it unchanged', RESULT = 0
'TEXT " More."'; 'SAVE';                    CALL chk 'SAVE', rc = 0
'SAVEAS RAM:QuillRexxB FORMAT odt';       CALL chk 'SAVEAS FORMAT', rc = 0 & EXISTS('RAM:QuillRexxB.odt')
fmts = 'rtf html md txt'
DO i = 1 TO WORDS(fmts)
  f = WORD(fmts, i)
  'EXPORT RAM:QuillRexxC FORMAT' f;       CALL chk 'EXPORT FORMAT' f, rc = 0 & EXISTS('RAM:QuillRexxC.'f)
END
'GETFILENAME';                            CALL chk 'EXPORT keeps the name', RESULT == 'RAM:QuillRexxB.odt'
'EXPORT RAM:QuillRexxC FORMAT wpd';       CALL chk 'EXPORT a format Quill doesn''t write: RC 10', rc = 10
'EXPORTPDF RAM:QuillRexxD.pdf';           CALL chk 'EXPORTPDF', rc = 0 & EXISTS('RAM:QuillRexxD.pdf')
'EXPORT RAM:QuillRexxE.pdf FROM 1 TO 1';  CALL chk 'EXPORT a PDF with pages', rc = 0 & EXISTS('RAM:QuillRexxE.pdf')
'OPEN RAM:QuillRexxA.docx';               CALL chk 'OPEN', rc = 0
'GETTEXT ALL';                            CALL chk 'OPEN read it', RESULT == 'A document for the file commands. More.'
'OPEN RAM:Nonesuch.docx';                 CALL chk 'OPEN no file: RC 10', rc = 10
'LASTERROR';                              CALL chk 'LASTERROR says why', RESULT ~== ''
'WINDOWS STEM w.'
'WINDOW' w.COUNT;                         CALL chk 'WINDOW', rc = 0
'WINDOW 99';                              CALL chk 'WINDOW that isn''t there: RC 10', rc = 10
'ACTIVATE';                               CALL chk 'ACTIVATE', rc = 0

/* ---- spelling, the program, menu commands */
'CHECKWORD house';                        CALL chk 'CHECKWORD known', rc = 0 & RESULT = 1
'CHECKWORD hosue STEM sg.';               CALL chk 'CHECKWORD unknown, with suggestions', rc = 0 & sg.COUNT >= 1 & inlist('sg.', 'house')
'COMMANDS STEM c.';                       CALL chk 'COMMANDS', rc = 0 & c.COUNT > 900 & inlist('c.', 'GETTEXT') & inlist('c.', 'ZOOM100')
'COMMANDS MENUS STEM c.';                 CALL chk 'COMMANDS MENUS', rc = 0 & c.COUNT > 800 & ~inlist('c.', 'GETTEXT')
'QUILLHELP FIND';                         CALL chk 'QUILLHELP', rc = 0 & LEFT(RESULT, 6) == 'TEXT/A'
'QUILLHELP ZOOM100';                      CALL chk 'QUILLHELP for a menu command', rc = 0 & LEFT(RESULT, 7) == 'ENTRY/K'
'QUILLHELP NONESUCH';                     CALL chk 'QUILLHELP unknown: RC 10', rc = 10
'ZOOM100';                                CALL chk 'a menu command by name', rc = 0
'CMD ZOOM100';                            CALL chk 'CMD by name', rc = 0
'CMD NONESUCH';                           CALL chk 'CMD unknown: RC 10', rc = 10
'NOSUCHCOMMAND';                          CALL chk 'an unknown command: RC 20 or 10', rc = 20 | rc = 10
'REQUESTERS ON';                          CALL chk 'REQUESTERS ON', rc = 0
'REQUESTERS OFF'
'MODIFIED VAR m';                         CALL chk 'VAR', rc = 0 & (m = 0 | m = 1)
'CLOSE FORCE';                            CALL chk 'CLOSE FORCE', rc = 0 | rc = 5
'LASTERROR';                              CALL chk 'LASTERROR', rc = 0

/* the files it made */
ADDRESS COMMAND 'Delete >NIL: RAM:QuillRexx(A|B|C|D|E|Merged|People)#? QUIET'   /* (not the log, still open) */
CALL note 'TestAll:' pass + fails 'checks,' fails 'failed'
CALL CLOSE('log')
SAY 'TestAll:' pass + fails 'checks,' fails 'failed (RAM:QuillRexxTest.log)'
EXIT (fails > 0) * 5

/* a check: its name, whether it held */
chk: PROCEDURE EXPOSE pass fails
  PARSE ARG what, ok
  IF ok = 1 THEN DO; pass = pass + 1; CALL WRITELN('log', 'ok   ' what); END
  ELSE DO; fails = fails + 1; CALL WRITELN('log', 'FAIL ' what); SAY 'FAIL' what; END
  RETURN
note: PROCEDURE
  PARSE ARG t
  CALL WRITELN('log', t)
  RETURN
/* the caret as "paragraph char" */
pos: PROCEDURE
  OPTIONS RESULTS
  'GETSELECTION STEM ps.'
  RETURN ps.PARAGRAPH ps.CHAR
/* whether a stem's list holds a value */
inlist: PROCEDURE EXPOSE st. c. sg.
  PARSE ARG stem, v
  n = VALUE(stem'COUNT')
  DO i = 1 TO n
    IF VALUE(stem || i) == v THEN RETURN 1
  END
  RETURN 0
