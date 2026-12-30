/* FindReplace.rexx OLD NEW - every OLD replaced by NEW in the document (one undo step).
   Words with spaces in "double quotes": rx FindReplace.rexx "old words" "new words" */
OPTIONS RESULTS
PARSE ARG args
IF LEFT(STRIP(args), 1) = '"' THEN PARSE VAR args '"' old '"' . '"' new '"'
ELSE PARSE VAR args old new .
IF old = '' THEN DO; SAY 'Usage: rx FindReplace.rexx OLD NEW'; EXIT 10; END
IF ~SHOW('P', 'QUILL.1') THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS 'QUILL.1'
'REPLACE "'old'" "'new'" ALL'
IF rc = 0 THEN SAY RESULT 'replaced.'
ELSE IF rc = 5 THEN SAY '"'old'" isn''t in the document.'
ELSE DO; 'LASTERROR'; SAY RESULT; END
