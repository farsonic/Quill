/* Table.rexx - a table of the squares of 1 to 8, filled cell by cell, sorted largest first */
OPTIONS RESULTS
port = 'QUILL.1'; IF ~SHOW('P', port) THEN port = 'QUILL'      /* (MUI numbers the port; Zune doesn't) */
IF ~SHOW('P', port) THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS VALUE port
'GOTOEND'; 'NEWPARAGRAPH'
'INSERTTABLE ROWS 9 COLUMNS 2'
'SETCELL 1 1 Number'; 'SETCELL 1 2 Square'
DO n = 1 TO 8
  'SETCELL' n + 1 '1' n
  'SETCELL' n + 1 '2' n * n
END
'GOTOCELL 1 1'
'TABLESORT COLUMN 2 DESCENDING NUMERIC HEADER'
'TABLESTYLE Grid Table 4 - Accent 1'
'GETCELL 2 2'
SAY 'The largest square is' RESULT
