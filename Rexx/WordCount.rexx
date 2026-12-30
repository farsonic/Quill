/* WordCount.rexx - the document's counts and properties */
OPTIONS RESULTS
IF ~SHOW('P', 'QUILL.1') THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS 'QUILL.1'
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
