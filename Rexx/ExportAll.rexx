/* ExportAll.rexx - the document in every format Quill writes, in RAM: (or the drawer given) */
OPTIONS RESULTS
PARSE ARG dir
IF dir = '' THEN dir = 'RAM:'
IF RIGHT(dir, 1) ~= ':' & RIGHT(dir, 1) ~= '/' THEN dir = dir'/'
port = 'QUILL.1'; IF ~SHOW('P', port) THEN port = 'QUILL'      /* (MUI numbers the port; Zune doesn't) */
IF ~SHOW('P', port) THEN DO; SAY 'Start Quill first.'; EXIT 10; END
ADDRESS VALUE port
formats = 'docx odt rtf html md txt pdf'
DO i = 1 TO WORDS(formats)
  f = WORD(formats, i)
  'EXPORT "'dir'Export" FORMAT' f
  IF rc = 0 THEN SAY dir'Export.'f
  ELSE DO; 'LASTERROR'; SAY f':' RESULT; END
END
