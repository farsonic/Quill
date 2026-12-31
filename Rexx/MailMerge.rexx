/* MailMerge.rexx DATA [OUTPUT] - a letter for each row of DATA (a CSV file whose first row names
   the columns; it needs a Name column), merged into OUTPUT (RAM:Letters.pdf by default) */
OPTIONS RESULTS
PARSE ARG data out .
IF data = '' THEN DO; SAY 'Usage: rx MailMerge.rexx DATA.csv [OUTPUT.pdf]'; EXIT 10; END
IF out = '' THEN out = 'RAM:Letters.pdf'
port = 'QUILL.1'; IF ~SHOW('P', port) THEN port = 'QUILL'      /* (MUI numbers the port; Zune doesn't) */
IF ~SHOW('P', port) THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS VALUE port
'NEW'
'MERGEDATA' '"'data'"'
IF rc ~= 0 THEN DO; 'LASTERROR'; SAY RESULT; EXIT 10; END
SAY RESULT 'records'
'TEXT Dear '; 'MERGEFIELD Name'; 'TEXT ,'; 'NEWPARAGRAPH'
'TEXT This letter was merged by ARexx.'
'MAILMERGE' '"'out'"'
IF rc = 0 THEN SAY RESULT 'letters in' out
ELSE DO; 'LASTERROR'; SAY RESULT; END
