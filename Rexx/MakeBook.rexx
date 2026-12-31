/* MakeBook.rexx - a short book: a title page, a table of contents, chapters starting on new
   pages, page numbers in the footer, the Modern style set. rx MakeBook.rexx [FILE] */
OPTIONS RESULTS
PARSE ARG out
IF out = '' THEN out = 'RAM:Book.docx'
port = 'QUILL.1'; IF ~SHOW('P', port) THEN port = 'QUILL'      /* (MUI numbers the port; Zune doesn't) */
IF ~SHOW('P', port) THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS VALUE port
'NEW'
'STYLE Title'; 'TEXT A Short Book'; 'NEWPARAGRAPH'
'STYLE Subtitle'; 'TEXT Made by an ARexx script'; 'NEWPARAGRAPH'
'STYLE Normal'
'TOC'
DO c = 1 TO 3
  'STYLE Heading 1'; 'TEXT Chapter' c; 'NEWPARAGRAPH'
  'STYLE Normal'
  DO p = 1 TO 3
    'TEXT This is paragraph' p 'of chapter' c'. It is here to fill the page a little.'
    'NEWPARAGRAPH'
  END
END
'STYLEPAGEBREAK "Heading 1" ON'
'STYLESET Modern'
'FOOTER Page %p of %n FIRSTPAGE'
'TOC UPDATE'
'PROPERTIES TITLE="A Short Book" AUTHOR="ARexx"'
'SAVEAS' '"'out'"'
IF rc = 0 THEN DO; 'GETPAGES'; SAY 'Saved' out '('RESULT 'pages)'; END
ELSE DO; 'LASTERROR'; SAY RESULT; END
