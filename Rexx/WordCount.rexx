/* WordCount.rexx - the document's counts and properties */
OPTIONS RESULTS
port = 'QUILL'; IF ~SHOW('P', port) THEN port = 'QUILL.1'      /* (a second copy's port is numbered) */
IF ~SHOW('P', port) THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS VALUE port
'WORDCOUNT STEM wc.'
'DOCINFO STEM di.'
IF di.FILENAME = '' THEN di.FILENAME = '(not saved yet)'
SAY 'File:      ' di.FILENAME
IF di.TITLE ~= '' THEN SAY 'Title:     ' di.TITLE
IF di.AUTHOR ~= '' THEN SAY 'Author:    ' di.AUTHOR
SAY 'Pages:     ' wc.PAGES
SAY 'Words:     ' wc.WORDS
SAY 'Characters:' wc.CHARACTERS '('wc.CHARACTERSNOSPACES 'without spaces)'
SAY 'Paragraphs:' wc.PARAGRAPHS
SAY 'Styles:    ' di.STYLES '  Tables:' di.TABLES '  Comments:' di.COMMENTCOUNT
