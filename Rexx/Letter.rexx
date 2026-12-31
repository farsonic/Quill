/* Letter.rexx - a letter made by ARexx and exported as a PDF.
   rx Letter.rexx [PDF]   (RAM:Letter.pdf by default) */
OPTIONS RESULTS
PARSE ARG pdf
IF pdf = '' THEN pdf = 'RAM:Letter.pdf'
port = 'QUILL.1'; IF ~SHOW('P', port) THEN port = 'QUILL'      /* (MUI numbers the port; Zune doesn't) */
IF ~SHOW('P', port) THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS VALUE port
'NEW'
'ALIGN RIGHT'
'TEXT 1 High Street'; 'NEWPARAGRAPH'
'TEXT Anytown'; 'NEWPARAGRAPH'
'TEXT' DATE('N'); 'NEWPARAGRAPH'
'ALIGN LEFT'
'NEWPARAGRAPH'
'TEXT Dear Reader,'; 'NEWPARAGRAPH'
'TEXT Thank you for trying Quill''s ARexx port. This letter was typed by a script.'; 'NEWPARAGRAPH'
'TEXT Yours sincerely,'; 'NEWPARAGRAPH'; 'NEWPARAGRAPH'
'BOLD ON'; 'TEXT A. Writer'; 'BOLD OFF'
'PROPERTIES TITLE="A letter" AUTHOR="A. Writer"'
'EXPORTPDF' '"'pdf'"'
IF rc = 0 THEN SAY 'Written to' pdf
ELSE DO; 'LASTERROR'; SAY 'Not written:' RESULT; END
