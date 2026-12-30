# Quill's menu and ribbon commands by ARexx name

Made by `tools/mkrexx.py` from the interface's tables; see `docs/arexx.md`. Each name works as a command of
its own (`'ZOOM100'`) or through `CMD` (`'CMD ZOOM100'`, `'CMD 39'`). A ribbon list takes the entry to choose
as `ENTRY=n` (from 0, in the order the list shows them); without it the list's button does what a click does.
Commands that open a window open it and return at once; the window is then the user's.

| ARexx name | Id | Menu or ribbon label |
|---|---|---|
| `NEW` | 1 | New |
| `OPEN` | 2 | Open... |
| `SAVE` | 3 | Save |
| `SAVEAS` | 4 | Save As... |
| `SAVETXT` | 5 | Save As Text... |
| `ABOUT` | 6 | About... |
| `QUIT` | 7 | Quit |
| `UNDO` | 8 | Undo |
| `REDO` | 9 | Redo |
| `CUT` | 10 | Cut |
| `COPY` | 11 | Copy |
| `PASTE` | 12 | Paste |
| `SELALL` | 13 | Select All |
| `FIND` | 14 | Find and Replace... |
| `FINDNEXT` | 15 | Find Next |
| `BOLD` | 16 | Bold |
| `ITALIC` | 17 | Italic |
| `UNDERLINE` | 18 | Underline |
| `STRIKE` | 19 | Strikethrough |
| `SUPER` | 20 | Superscript |
| `SUB` | 21 | Subscript |
| `CAPS` | 22 | All Caps |
| `LEFT` | 23 | Align Left |
| `CENTER` | 24 | Centre |
| `RIGHT` | 25 | Align Right |
| `JUSTIFY` | 26 | Justify |
| `SINGLE` | 27 | Single |
| `ONEHALF` | 28 | 1.5 Lines |
| `DOUBLE` | 29 | Double |
| `BULLETS` | 30 | Bullets |
| `NUMBERS` | 31 | Numbering |
| `INDENT` | 32 | Increase Indent |
| `OUTDENT` | 33 | Decrease Indent |
| `PAGEBREAK` | 34 | Page Break |
| `ZOOMFIT` | 35 | Fit Page Width |
| `ZOOM75` | 36 | 75% |
| `ZOOM100` | 37 | 100% |
| `ZOOM125` | 38 | 125% |
| `ZOOM150` | 39 | 150% |
| `ZOOM200` | 40 | 200% |
| `PAPER0` | 41 | A4 |
| `PAPER1` | 42 | US Letter |
| `PAPER2` | 43 | A5 |
| `PAPER3` | 44 | US Legal |
| `PORTRAIT` | 45 | Portrait |
| `LANDSCAPE` | 46 | Landscape |
| `MARGIN0` | 47 | Normal (2.54 cm) |
| `MARGIN1` | 48 | Narrow (1.27 cm) |
| `MARGIN2` | 49 | Moderate (1.91 cm sides) |
| `MARGIN3` | 50 | Wide (5.08 cm sides) |
| `PDF` | 55 | Export PDF... |
| `PRINT` | 56 | Print... |
| `TABLE` | 57 | Table... |
| `LINEBREAK` | 59 | Line Break |
| `DATE` | 60 | Date |
| `ROW_ABOVE` | 61 | Insert Row Above |
| `ROW_BELOW` | 62 | Insert Row Below |
| `COL_LEFT` | 63 | Insert Column Left |
| `COL_RIGHT` | 64 | Insert Column Right |
| `DEL_ROW` | 65 | Delete Row |
| `DEL_COL` | 66 | Delete Column |
| `DEL_TABLE` | 67 | Delete Table |
| `HEADERROW` | 68 | Heading Row |
| `HEADFOOT` | 69 | Edit Header |
| `PICTURE` | 71 | Picture... |
| `PICSIZE` | 72 | Picture Size... |
| `NOTE` | 74 | Footnote |
| `OUTLINE` | 76 | Headings |
| `RULER` | 77 | Ruler |
| `GROW` | 79 | Grow Font |
| `SHRINK` | 80 | Shrink Font |
| `CASE` | 81 | Change case |
| `CLEARFMT` | 82 | Clear Formatting |
| `HIGHLIGHT` | 83 | Text highlight colour |
| `FONTCOLOR` | 84 | Font colour |
| `MARKS` | 85 | Formatting Marks |
| `SPACINGDD` | 86 | Line spacing |
| `STYLEPICK` | 87 | Styles |
| `FONTDD` | 88 | Font |
| `SIZEDD` | 89 | Font size |
| `SELECTDD` | 90 | Select |
| `REPLACE` | 91 | Replace |
| `MARGINSDD` | 92 | Margins |
| `ORIENTDD` | 93 | Orientation |
| `PAPERDD` | 94 | Size |
| `BREAKSDD` | 95 | Breaks |
| `INDENTL` | 96 | Left: |
| `INDENTR` | 97 | Right: |
| `SPACEB` | 98 | Before: |
| `SPACEA` | 99 | After: |
| `TOC` | 100 | Table of Contents |
| `TOCUPDATE` | 101 | Update Table |
| `ENDNOTE` | 102 | Endnote |
| `NEXTNOTE` | 103 | Next Footnote |
| `SPELL` | 104 | Spelling & Grammar... |
| `WORDCOUNT` | 105 | Word Count... |
| `COMMENT` | 106 | New Comment... |
| `DELCOMMENT` | 107 | Delete Comment |
| `PREVCOMMENT` | 108 | Previous |
| `NEXTCOMMENT` | 109 | Next |
| `SHOWCOMMENTS` | 110 | Show Comments |
| `TRACK` | 111 | Track Changes |
| `ACCEPTDD` | 112 | Accept |
| `REJECTDD` | 113 | Reject |
| `PREVCHANGE` | 114 | The previous change |
| `NEXTCHANGE` | 115 | Next Change |
| `ZOOMDD` | 116 | Zoom |
| `ONEPAGE` | 117 | One Page |
| `MERGE` | 118 | Merge Cells |
| `SPLIT` | 119 | Split Cells... |
| `VALIGN0` | 120 | Top |
| `VALIGN1` | 121 | Centre |
| `VALIGN2` | 122 | Bottom |
| `SYMBOLDD` | 124 | Symbol |
| `DELTABLEDD` | 130 | Delete |
| `SHADINGDD` | 131 | Shading |
| `SORT` | 138 | Sort |
| `BRUSH` | 139 | Format Painter |
| `PAGEWIDTH` | 140 | Page Width |
| `TABS` | 142 | Tabs |
| `VREAD` | 153 | Read Mode |
| `VPRINT` | 154 | Print Layout |
| `VWEB` | 155 | Web Layout |
| `VDRAFT` | 156 | Draft |
| `GRID` | 157 | Gridlines |
| `DARKPAGE` | 158 | Dark Mode |
| `MULTIPAGE` | 159 | Multiple Pages |
| `COLUMNSDD` | 162 | Columns |
| `LINENUMDD` | 163 | Line Numbers |
| `HYPHENDD` | 164 | Hyphenation |
| `PAGEALIGNDD` | 165 | Vertical Align |
| `DROPCAPDD` | 166 | Drop Cap |
| `WATERMARKDD` | 167 | Watermark |
| `BORDERDD` | 168 | Page Borders |
| `TSTYLEDD` | 172 | Table Styles |
| `LK_FIRSTROW` | 173 | Header Row |
| `LK_LASTROW` | 174 | Total Row |
| `LK_BANDROWS` | 175 | Banded Rows |
| `LK_FIRSTCOL` | 176 | First Column |
| `LK_LASTCOL` | 177 | Last Column |
| `LK_BANDCOLS` | 178 | Banded Columns |
| `PENSTYLE` | 179 | The kind of line borders get |
| `PENWIDTH` | 180 | How thick borders are |
| `PENCOLOR` | 181 | Pen Colour |
| `TBORDERSDD` | 182 | Borders |
| `TSELECTDD` | 183 | Select |
| `TGRID` | 184 | View Gridlines |
| `TPROPS` | 185 | Table Properties... |
| `SPLITTABLE` | 187 | Split Table |
| `AUTOFITDD` | 189 | AutoFit |
| `ROWH` | 190 | Height: |
| `COLW` | 191 | Width: |
| `DISTROWS` | 192 | Distribute Rows |
| `DISTCOLS` | 193 | Distribute Columns |
| `TSORT` | 194 | Sort... |
| `TOTEXT` | 196 | Convert Table to Text... |
| `FORMULA` | 198 | Formula... |
| `TOTABLE` | 200 | Convert Text to Table... |
| `SHAPESDD` | 202 | Shapes |
| `TEXTBOX` | 203 | Text Box |
| `OBJFILLDD` | 204 | Shape Fill |
| `OBJLINEDD` | 205 | Border |
| `OBJWEIGHTDD` | 206 | Weight |
| `OBJDASHDD` | 207 | Dashes |
| `OBJPOSDD` | 208 | Position |
| `OBJWRAPDD` | 209 | Wrap Text |
| `OBJROTDD` | 210 | Rotate |
| `OBJLAYOUT` | 211 | Picture or Shape... |
| `OBJCROP` | 212 | Crop |
| `OBJSIZE` | 213 | Size |
| `ALTTEXT` | 214 | Alt Text |
| `EDITTEXT` | 215 | Edit Text |
| `MSHAPE` | 218 | Rectangle |
| `ROUNDED_RECTANGLE` | 219 | Rounded Rectangle |
| `OVAL` | 220 | Oval |
| `LINE` | 221 | Line |
| `ARROW` | 222 | Arrow |
| `TRIANGLE` | 223 | Triangle |
| `DIAMOND` | 224 | Diamond |
| `RIGHT_ARROW` | 225 | Right Arrow |
| `MSHAPE_END` | 226 | Star |
| `MULTILISTDD` | 228 | Multilevel lists, heading numbering, restarting the numbering |
| `PBORDERDD` | 229 | Borders round the paragraph |
| `PSHADEDD` | 230 | Shading behind the paragraph |
| `STYLESETDD` | 231 | Style Set |
| `THEMEFONTDD` | 232 | Fonts |
| `PSPACINGDD` | 233 | Paragraph Spacing |
| `FONTDLG` | 234 | Font... |
| `PARADLG` | 235 | Paragraph... |
| `STYLESPANE` | 236 | Styles... |
| `NEWSTYLE` | 237 | New Style... |
| `MODSTYLE` | 238 | Modify |
| `PASTEKEEP` | 250 | Keep Source Formatting |
| `PASTEMERGE` | 251 | Merge Formatting |
| `PASTETEXT` | 252 | Keep Text Only |
| `BORDERSDLG` | 253 | Borders and Shading... |
| `LISTDEF` | 254 | Define New List... |
| `NUMVAL` | 255 | Set Numbering Value... |
| `HFHEADER` | 261 | Header |
| `HFFOOTER` | 262 | Edit Footer |
| `HFPAGE` | 263 | Page Number |
| `HFPAGES` | 264 | Number of Pages |
| `HFPREV` | 265 | Previous |
| `HFNEXT` | 266 | Next |
| `HFFIRST` | 267 | Different First Page |
| `HFEVEN` | 268 | Different Odd & Even Pages |
| `HFOWN` | 269 | This Section's Own |
| `STORYCLOSE` | 270 | Close |
| `STORYDISCARD` | 271 | Discard Changes |
| `PAGESETUPDLG` | 273 | Page Setup... |
| `GROUP` | 277 | Group |
| `UNGROUP` | 278 | Ungroup |
| `CLOSE` | 279 | Close |
| `NEXTWIN` | 280 | Next Window |
| `LINK` | 283 | Link... |
| `PASTEDD` | 288 | Paste |
| `HEADERDD` | 289 | Header |
| `FOOTERDD` | 290 | Footer |
| `TOCDD` | 291 | Table of Contents |
| `ADDTEXTDD` | 292 | Add Text |
| `FINDDD` | 293 | Find |
| `FORWARDDD` | 294 | Bring Forward |
| `BACKWARDDD` | 295 | Send Backward |
| `ALIGNOBJDD` | 296 | Align |
| `GROUPDD` | 297 | Group |
| `PAGENUMDD` | 298 | Page Number |
| `COVERDD` | 299 | Cover Page |
| `THEMEDD` | 301 | Themes |
| `COLORSETDD` | 302 | Colors |
| `PAGECOLORDD` | 303 | Page Color |
| `SETDEFAULT` | 304 | Set as Default |
| `UNDERLINEDD` | 305 | Underline (Amiga-U) |
| `CBORDER` | 306 | Character Border |
| `SELPANE` | 309 | Selection Pane |
| `BOOKMARK` | 312 | Bookmark... |
| `XREF` | 317 | Cross-reference... |
| `BLANKPAGE` | 320 | Blank Page |
| `GOTO` | 321 | Go To... |
| `REMOVETOC` | 328 | Remove Table of Contents |
| `RESETDEFAULT` | 331 | Reset Default Formatting... |
| `PASTENEST` | 332 | Paste as Nested Table |
| `DELCOMMENTDD` | 333 | Delete |
| `SAVEEMBED` | 334 | Save Embedded File As... |
| `FLD_INSERT` | 4000 | Field |
| `FLD_DOCPROP` | 4004 | Document Property |
| `FLD_PROPWIN` | 4005 | Document Property... |
| `FLD_DATETIME` | 4007 | Date & Time |
| `FLD_UPDATE` | 4009 | Update Fields |
| `FLD_TOGGLE` | 4010 | Toggle Codes |
| `FLD_SHOWCODES` | 4011 | Show Codes |
| `FLD_EDIT` | 4012 | Edit Field |
| `FLD_UNLINK` | 4013 | Unlink |
| `FLD_LOCK` | 4014 | Lock |
| `FLD_UNLOCK` | 4015 | Unlock |
| `FLD_NEXT` | 4016 | Next Field |
| `FLD_PREV` | 4017 | Previous Field |
| `FLD_SHADE` | 4018 | Shading |
| `FLD_SHADE0` | 4019 | Never |
| `FLD_SHADE1` | 4020 | Always |
| `FLD_SHADE2` | 4021 | When selected |
| `RF_XREF` | 4064 | Cross-reference |
| `RF_CUSTOMTOC` | 4065 | Custom Table of Contents... |
| `RF_CAPTION` | 4066 | Insert Caption |
| `RF_AUTOCAP` | 4073 | AutoCaption... |
| `RF_TOF` | 4076 | Table of Figures |
| `RF_TOF_UPDATE` | 4078 | Update Table of Figures |
| `RF_MARK` | 4082 | Mark Entry |
| `RF_INDEX` | 4085 | Insert Index |
| `RF_INDEX_UPDATE` | 4087 | Update Index |
| `RF_AUTOMARK` | 4088 | AutoMark |
| `RF_CITE` | 4089 | Mark Citation |
| `RF_TOA` | 4095 | Insert Table of Authorities |
| `RF_TOA_UPDATE` | 4097 | Update Table |
| `RF_GENLISTS` | 4099 | Update Generated Lists |
| `CITE_INSERT` | 4128 | Insert Citation |
| `CITE_INSERTWIN` | 4129 | Insert Citation... |
| `CITE_NEWSRC` | 4131 | Add New Source... |
| `CITE_PLACEHOLDER` | 4132 | Add New Placeholder... |
| `CITE_MANAGE` | 4134 | Manage Sources |
| `CITE_EDIT` | 4158 | Edit Citation... |
| `CITE_EDITSRC` | 4160 | Edit Source... |
| `CITE_STYLE` | 4161 | Style: |
| `CITE_BIB` | 4162 | Bibliography |
| `CITE_BIB0` | 4163 | Bibliography |
| `CITE_BIB1` | 4164 | References |
| `CITE_BIB2` | 4165 | Works Cited |
| `CITE_BIB3` | 4166 | Insert Bibliography |
| `CITE_UPDATE` | 4167 | Update Citations and Bibliography |
| `CITE_STATIC` | 4168 | Convert to Static Text |
| `CITE_STYLE0` | 4169 | APA Sixth Edition |
| `APA_SEVENTH_EDITION` | 4170 | APA Seventh Edition |
| `CHICAGO_SIXTEENTH_EDITION` | 4171 | Chicago Sixteenth Edition |
| `CHICAGO_SEVENTEENTH_EDITION` | 4172 | Chicago Seventeenth Edition |
| `GB7714_2005` | 4173 | GB7714 2005 |
| `GOST_NAME_SORT` | 4174 | GOST - Name Sort |
| `GOST_TITLE_SORT` | 4175 | GOST - Title Sort |
| `HARVARD_ANGLIA_2008` | 4176 | Harvard - Anglia 2008 |
| `IEEE_2006` | 4177 | IEEE 2006 |
| `ISO_690_FIRST_ELEMENT_AND_DATE` | 4178 | ISO 690 - First Element and Date |
| `ISO_690_NUMERICAL_REFERENCE` | 4179 | ISO 690 - Numerical Reference |
| `MLA_SEVENTH_EDITION` | 4180 | MLA Seventh Edition |
| `MLA_EIGHTH_EDITION` | 4181 | MLA Eighth Edition |
| `MLA_NINTH_EDITION` | 4182 | MLA Ninth Edition |
| `SIST02` | 4183 | SIST02 |
| `TURABIAN_SIXTH_EDITION` | 4184 | Turabian Sixth Edition |
| `ML_ENVELOPES` | 4192 | Envelopes |
| `ML_LABELS` | 4193 | Labels |
| `ML_START` | 4194 | Start Mail Merge |
| `ML_ST_LETTERS` | 4195 | Mail Merge: Letters |
| `ML_ST_ENV` | 4196 | Mail Merge: Envelopes... |
| `ML_ST_LAB` | 4197 | Mail Merge: Labels... |
| `ML_ST_DIR` | 4198 | Mail Merge: Directory |
| `ML_ST_NORMAL` | 4199 | Normal Word Document |
| `ML_WIZARD` | 4200 | Step-by-Step Mail Merge Wizard... |
| `ML_RECIP` | 4201 | Select Recipients |
| `ML_NEWLIST` | 4202 | Type a New List... |
| `ML_EXISTING` | 4203 | Use an Existing List... |
| `ML_EDITLIST` | 4204 | Edit Recipient List |
| `ML_FILTER` | 4205 | Filter and Sort... |
| `ML_HIGHLIGHT` | 4206 | Highlight Merge Fields |
| `ML_ADDRESS` | 4207 | Address Block |
| `ML_GREETING` | 4208 | Greeting Line |
| `ML_INSFIELD` | 4209 | Insert Merge Field |
| `ML_INSFIELDWIN` | 4210 | Insert Merge Field... |
| `ML_RULES` | 4211 | Rules |
| `ML_RULESWIN` | 4212 | Rules... |
| `ML_MATCH` | 4213 | Match Fields |
| `ML_UPDLABELS` | 4214 | Update Labels |
| `ML_PREVIEW` | 4215 | Preview Results |
| `FIRST_RECORD` | 4216 | First Record |
| `ML_PREV` | 4217 | Previous Record |
| `ML_NEXT` | 4218 | Next Record |
| `LAST_RECORD` | 4219 | Last Record |
| `ML_GOTO` | 4220 | Go to Record |
| `ML_FIND` | 4221 | Find Recipient |
| `ML_CHECK` | 4222 | Check for Errors |
| `ML_FINISH` | 4223 | Finish & Merge |
| `ML_FIN_DOC` | 4224 | Edit Individual Documents... |
| `ML_FIN_PDF` | 4225 | Merge to PDF... |
| `RV_REPLY` | 4256 | Reply |
| `RV_RESOLVE` | 4258 | Resolve |
| `RV_CPANE` | 4259 | Comments Pane |
| `RV_DELALL` | 4265 | Delete All Comments |
| `RV_MARKUP` | 4266 | Display for Review: how changes and comments are shown |
| `RV_MSIMPLE` | 4267 | Simple Markup |
| `RV_MALL` | 4268 | All Markup |
| `RV_MNONE` | 4269 | No Markup |
| `RV_MORIG` | 4270 | Original |
| `RV_SHOWMARKUP` | 4271 | Show Markup |
| `RV_SHCOMMENTS` | 4272 | Comments |
| `RV_SHINSDEL` | 4273 | Insertions and Deletions |
| `RV_SHFORMAT` | 4274 | Formatting |
| `RV_BLALL` | 4275 | Show Revisions in Balloons |
| `RV_BLFORMAT` | 4276 | Show Only Comments and Formatting in Balloons |
| `RV_BLINLINE` | 4277 | Show All Revisions Inline |
| `RV_PEOPLE` | 4278 | Specific People... |
| `RV_RPANE` | 4280 | Reviewing Pane |
| `RV_OPTIONS` | 4285 | Options |
| `RV_ACCEPTSHOWN` | 4287 | Accept All Changes Shown |
| `RV_REJECTSHOWN` | 4288 | Reject All Changes Shown |
| `RV_DELRESOLVED` | 4291 | Delete All Resolved Comments |
| `CMP_MENU` | 4320 | Compare |
| `CMP_COMPARE` | 4321 | Compare... |
| `CMP_COMBINE` | 4322 | Combine... |
| `PROT_PANE` | 4384 | Restrict Editing |
| `PROT_ENCRYPT` | 4386 | Encrypt with Password... |
| `PROT_SHOWPANE` | 4403 | Restrict Editing... |
| `PR_THES` | 4449 | Thesaurus |
| `PR_READ` | 4450 | Read Aloud |
| `PR_ACOPTS` | 4451 | AutoCorrect Options... |
| `PR_AFNOW` | 4452 | AutoFormat Now |
| `PR_LIVESPELL` | 4453 | Check Spelling as You Type |
| `PR_LIVEGRAM` | 4454 | Mark Grammar Errors as You Type |
| `PR_DICT` | 4481 | Custom Dictionary... |
| `C_HIDDEN` | 4512 | Hidden |
| `C_OUTLINE` | 4513 | Outline |
| `C_SHADOW` | 4514 | Shadow |
| `C_EMBOSS` | 4515 | Emboss |
| `C_ENGRAVE` | 4516 | Engrave |
| `C_EFFECTS` | 4517 | Text effects and typography |
| `C_SHADETOGGLE` | 4520 | Character Shading |
| `C_ENCLOSE` | 4521 | Enclose Characters... |
| `C_FONTWIN` | 4523 | Underline Colour... |
| `P_DISTRIBUTE` | 4576 | Distributed |
| `P_SPACEBEFORE` | 4577 | Add or Remove Space Before |
| `P_SPACEAFTER` | 4578 | Remove or Add Space After |
| `P_HLINE` | 4579 | Horizontal Line |
| `P_HANG` | 4580 | Hanging Indent |
| `P_UNHANG` | 4581 | Remove Hanging Indent |
| `P_BULLETLIB` | 4582 | Bullets |
| `P_NUMLIB` | 4583 | Numbering |
| `P_BULLETDEF` | 4584 | Define New Bullet... |
| `P_NUMDEF` | 4587 | Define New Number Format... |
| `P_SORT` | 4589 | Sort Text... |
| `P_NBSP` | 4591 | Nonbreaking Space |
| `P_NBHYPHEN` | 4592 | Nonbreaking Hyphen |
| `P_SOFTHYPHEN` | 4593 | Optional Hyphen |
| `P_SYMBOL` | 4594 | Symbol... |
| `P_PASTESPECIAL` | 4600 | Paste Special... |
| `P_COPYFMT` | 4602 | Copy Formatting |
| `P_PASTEFMT` | 4603 | Paste Formatting |
| `P_CLIPPANE` | 4604 | Clipboard Pane |
| `P_PTOOLS` | 4609 | Paragraph Tools: split, join and clean up paragraphs |
| `P_PT0` | 4610 | Split Lines into Paragraphs |
| `ADD_BLANK_PARAGRAPHS_BETWEEN` | 4611 | Add Blank Paragraphs Between |
| `SEPARATE_PARAGRAPHS` | 4612 | Separate Paragraphs |
| `DELETE_BLANK_PARAGRAPHS` | 4613 | Delete Blank Paragraphs |
| `REMOVE_LEADING_SPACES` | 4614 | Remove Leading Spaces |
| `REMOVE_EXTRA_SPACES` | 4615 | Remove Extra Spaces |
| `INDENT_LEADING_SPACES` | 4616 | Indent Leading Spaces |
| `INDENTS_TO_LEADING_SPACES` | 4617 | Indents to Leading Spaces |
| `JOIN_LINES` | 4618 | Join Lines |
| `DELETE_BLANK_PARAGRAPHS_IN_THE_WHOLE_DOCUMENT` | 4619 | Delete Blank Paragraphs in the Whole Document |
| `REMOVE_LEADING_SPACES_IN_THE_WHOLE_DOCUMENT` | 4620 | Remove Leading Spaces in the Whole Document |
| `REMOVE_EXTRA_SPACES_IN_THE_WHOLE_DOCUMENT` | 4621 | Remove Extra Spaces in the Whole Document |
| `OL_VIEW` | 4640 | Outline |
| `OL_TOH1` | 4641 | Promote to Heading 1 |
| `OL_PROMOTE` | 4642 | Promote |
| `OL_LEVEL` | 4643 | Outline Level |
| `OL_DEMOTE` | 4644 | Demote |
| `OL_TOBODY` | 4645 | Demote to Body Text |
| `OL_UP` | 4646 | Move Up |
| `OL_DOWN` | 4647 | Move Down |
| `OL_EXPAND` | 4648 | Expand |
| `OL_COLLAPSE` | 4649 | Collapse |
| `OL_SHOWLEVEL` | 4650 | Show Level |
| `OL_FORMAT` | 4651 | Show Text Formatting |
| `OL_FIRSTLINE` | 4652 | Show First Line Only |
| `OL_CLOSE` | 4653 | Close Outline View |
| `OL_SHOW1` | 4654 | Show Level 1 |
| `OL_SHOW2` | 4655 | Show Level 2 |
| `OL_SHOW3` | 4656 | Show Level 3 |
| `OL_SHOW4` | 4657 | Show Level 4 |
| `OL_SHOW5` | 4658 | Show Level 5 |
| `OL_SHOW6` | 4659 | Show Level 6 |
| `OL_SHOW7` | 4660 | Show Level 7 |
| `OL_SHOW8` | 4661 | Show Level 8 |
| `OL_SHOW9` | 4662 | Show Level 9 |
| `OL_SHOWALL` | 4663 | Show All Levels |
| `FX_ADVFIND` | 4704 | Advanced Find... |
| `FX_REPLACE` | 4705 | Replace... |
| `FX_GOTO` | 4706 | Go To... (F5) |
| `FX_GOBACK` | 4707 | Go Back (Shift-F5) |
| `FX_REPEAT` | 4708 | Repeat (F4) |
| `FX_SELOBJ` | 4709 | Select Objects |
| `FX_SIMILAR` | 4710 | Select Similar Formatting |
| `FX_EXTEND` | 4711 | Extend Selection (F8) |
| `FX_COLUMN` | 4713 | Column Selection (Ctrl-Shift-F8) |
| `FX_SPIKE` | 4714 | Spike (Ctrl-F3) |
| `FX_INSSPIKE` | 4715 | Insert Spike (Ctrl-Shift-F3) |
| `FX_UNICODE` | 4716 | Toggle Unicode Character (Ctrl-X) |
| `FX_UNDOLIST` | 4717 | Undo List... |
| `FX_REDOLIST` | 4718 | Redo List... |
| `FX_HILITE` | 4719 | Highlight All |
| `FX_UNHILITE` | 4720 | Clear Highlighting |
| `FX_DELSENT` | 4737 | Delete Previous Sentence (Ctrl-Shift-Backspace) |
| `SP_PANE` | 4768 | Styles Pane |
| `SP_INSPECT` | 4769 | Style Inspector |
| `SP_REVEAL` | 4770 | Reveal Formatting |
| `SP_MANAGE` | 4771 | Manage Styles |
| `SP_OPTIONS` | 4772 | Style Pane Options... |
| `TH_THEMES` | 4808 | Office Themes |
| `TH_COLORS` | 4809 | Theme Colors |
| `TH_FONTS` | 4810 | Theme Fonts |
| `TH_EFFECTS` | 4811 | Effects |
| `TH_WINDOW` | 4812 | Office Theme... |
| `TH_BROWSE` | 4814 | Browse for Themes... |
| `TH_SAVE` | 4815 | Save Current Theme... |
| `TC_OPEN` | 4817 | Customize Colors... |
| `TF_OPEN` | 4820 | Customize Fonts... |
| `EQ_INSERT` | 4832 | Equation... |
| `EQ_NEW` | 4896 | Insert a new equation (Alt+=); with text selected, the text made an equation |
| `EQ_UNICODE` | 4897 | Unicode |
| `EQ_LATEX` | 4898 | LaTeX |
| `EQ_CONVERTDD` | 4899 | Convert |
| `EQ_PROF` | 4900 | Current - Professional |
| `EQ_LIN` | 4901 | Current - Linear |
| `EQ_ALLPROF` | 4902 | All - Professional |
| `EQ_ALLLIN` | 4903 | All - Linear |
| `EQ_NORMAL` | 4904 | Normal Text |
| `EQ_SYMBOLS` | 4905 | Symbols |
| `EQ_GAL` | 4906 | Fraction |
| `SCRIPT` | 4907 | Script |
| `RADICAL` | 4908 | Radical |
| `INTEGRAL` | 4909 | Integral |
| `LARGE_OPERATOR` | 4910 | Large Operator |
| `BRACKET` | 4911 | Bracket |
| `FUNCTION` | 4912 | Function |
| `ACCENT` | 4913 | Accent |
| `LIMIT_AND_LOG` | 4914 | Limit and Log |
| `OPERATOR` | 4915 | Operator |
| `MATRIX` | 4916 | Matrix |
| `EQ_DISPLAY` | 4917 | Display |
| `EQ_INLINE` | 4918 | Inline |
| `EQ_NUMBER` | 4919 | Equation Number |
| `EQ_JUSTDD` | 4920 | Justification |
| `EQ_JLEFT` | 4921 | Left |
| `EQ_JRIGHT` | 4922 | Right |
| `EQ_JCENTER` | 4923 | Centered |
| `EQ_JGROUP` | 4924 | Centered as Group |
| `EQ_STRUCT` | 4925 | Structure Commands |
| `EQ_CLOSE` | 4928 | Close Equation |
| `CH_INSERT` | 5024 | Chart |
| `CH_TYPE` | 5027 | Change Chart Type |
| `CH_EDITDATA` | 5028 | Edit Data |
| `CH_SWITCH` | 5035 | Switch Row/Column |
| `CH_SELECT` | 5036 | Select Data |
| `CH_ELEMENT` | 5044 | Add Chart Element |
| `CH_QUICK` | 5045 | Quick Layout |
| `CH_COLORS` | 5046 | Change Colors |
| `CH_STYLE` | 5047 | Chart Styles |
| `CH_FORMAT` | 5048 | Format |
| `SA_INSERT` | 5088 | SmartArt |
| `SA_LAYOUTDLG` | 5092 | Change Layout... |
| `SA_LAYOUT` | 5093 | Layouts |
| `SA_PANE` | 5094 | Text Pane |
| `SA_ADD` | 5098 | Add Shape |
| `SA_ADDAFTER` | 5099 | Add Shape After |
| `SA_ADDBEFORE` | 5100 | Add Shape Before |
| `SA_ADDABOVE` | 5101 | Add Shape Above |
| `SA_ADDBELOW` | 5102 | Add Shape Below |
| `SA_PROMOTE` | 5104 | Promote |
| `SA_DEMOTE` | 5105 | Demote |
| `SA_UP` | 5106 | Move Up |
| `SA_DOWN` | 5107 | Move Down |
| `SA_RTL` | 5108 | Right to Left |
| `SA_COLORS` | 5109 | Change Colors |
| `SA_STYLE` | 5110 | SmartArt Styles |
| `SA_RESET` | 5111 | Reset Graphic |
| `SA_COL0` | 5112 | Accent 1 |
| `ACCENT_2` | 5113 | Accent 2 |
| `ACCENT_3` | 5114 | Accent 3 |
| `ACCENT_4` | 5115 | Accent 4 |
| `ACCENT_5` | 5116 | Accent 5 |
| `ACCENT_6` | 5117 | Accent 6 |
| `SA_COL6` | 5118 | Colorful |
| `SA_STY0` | 5119 | Simple Fill |
| `WHITE_OUTLINE` | 5120 | White Outline |
| `SUBTLE_EFFECT` | 5121 | Subtle Effect |
| `MODERATE_EFFECT` | 5122 | Moderate Effect |
| `SA_STY4` | 5123 | Intense Effect |
| `CC_RICH` | 5152 | Rich Text Content Control |
| `CC_PLAIN` | 5153 | Plain Text Content Control |
| `CC_PICTURE` | 5154 | Picture Content Control |
| `CC_GALLERY` | 5155 | Building Block Gallery Content Control |
| `CC_CHECK` | 5156 | Check Box Content Control |
| `CC_COMBO` | 5157 | Combo Box Content Control |
| `CC_DROP` | 5158 | Drop-Down List Content Control |
| `CC_DATE` | 5159 | Date Picker Content Control |
| `CC_REPEAT` | 5160 | Repeating Section Content Control |
| `CC_LEGACY` | 5161 | Legacy Tools: form fields |
| `CC_FF_TEXT` | 5162 | Text Form Field |
| `CC_FF_CHECK` | 5163 | Check Box Form Field |
| `CC_FF_DROP` | 5164 | Drop-Down Form Field |
| `CC_FF_OPTIONS` | 5165 | Form Field Options... |
| `CC_DESIGN` | 5166 | Design Mode |
| `CC_PROPS` | 5167 | Properties |
| `CC_GROUPS` | 5168 | Group |
| `CC_GROUP` | 5169 | Group |
| `CC_UNGROUP` | 5170 | Ungroup |
| `CC_XML` | 5171 | XML Mapping Pane |
| `CC_REMOVE` | 5172 | Remove Content Control |
| `CC_ITEM_AFTER` | 5186 | Insert Item After |
| `CC_ITEM_DEL` | 5188 | Delete Item |
| `CC_DEVTAB` | 5198 | Developer Tab |
| `PIC_REMOVEBG` | 5216 | Remove Background |
| `PIC_CORRDD` | 5217 | Corrections |
| `PIC_COLORDD` | 5218 | Color |
| `PIC_ARTDD` | 5219 | Artistic Effects |
| `PIC_ALPHADD` | 5220 | Transparency |
| `PIC_COMPRESS` | 5221 | Compress Pictures |
| `PIC_CHANGE` | 5222 | Change Picture |
| `PIC_RESETDD` | 5223 | Reset Picture |
| `PIC_STYLEDD` | 5224 | Picture Styles |
| `PIC_EFFECTSDD` | 5225 | Picture Effects |
| `PIC_CROP` | 5226 | Crop by Dragging |
| `PIC_CROPSHAPEDD` | 5227 | Crop to Shape |
| `PIC_ASPECTDD` | 5228 | Aspect Ratio |
| `PIC_FORMAT` | 5229 | Format Picture |
| `PIC_RESET` | 5231 | Reset Picture |
| `PIC_RESETSIZE` | 5232 | Reset Picture & Size |
| `PIC_STYLE0` | 5233 | Simple Frame, White |
| `SIMPLE_FRAME_BLACK` | 5234 | Simple Frame, Black |
| `THICK_MATTE_BLACK` | 5235 | Thick Matte, Black |
| `DROP_SHADOW_RECTANGLE` | 5236 | Drop Shadow Rectangle |
| `CENTER_SHADOW_RECTANGLE` | 5237 | Center Shadow Rectangle |
| `ROUNDED_RECTANGLE_5238` | 5238 | Rounded Rectangle |
| `ROUNDED_DIAGONAL_CORNER_WHITE` | 5239 | Rounded Diagonal Corner, White |
| `SNIP_DIAGONAL_CORNER_WHITE` | 5240 | Snip Diagonal Corner, White |
| `OVAL_BLACK` | 5241 | Oval, Black |
| `SOFT_EDGE_RECTANGLE` | 5242 | Soft Edge Rectangle |
| `SOFT_EDGE_OVAL` | 5243 | Soft Edge Oval |
| `METAL_FRAME` | 5244 | Metal Frame |
| `ROTATED_WHITE` | 5245 | Rotated, White |
| `NO_STYLE` | 5246 | No Style |
| `SH_GRADDD` | 5280 | Gradient |
| `SH_PICFILL` | 5281 | Picture Fill |
| `SH_EFFECTSDD` | 5282 | Shape Effects |
| `SH_PANE` | 5283 | Format Pane |
| `SH_TEXTDIRDD` | 5284 | Text Direction |
| `SH_ALIGNDD` | 5285 | Align Text |
| `SH_LINK` | 5286 | Create Link |
| `SH_UNLINK` | 5287 | Break Link |
| `SH_ICONS` | 5288 | Icons |
| `SH_MORE` | 5289 | More Shapes |
| `SH_DIR0` | 5295 | Text Across |
| `SH_DIR1` | 5296 | Text Turned 90° |
| `SH_DIR2` | 5297 | Text Turned 270° |
| `SH_AL0` | 5298 | Text at the Top |
| `SH_AL1` | 5299 | Text in the Middle |
| `SH_AL2` | 5300 | Text at the Bottom |
| `SH_EFFECTS` | 5301 | Shape Effects... |
| `SH_GRADIENT` | 5302 | Gradient... |
| `WA_INSERT` | 5344 | WordArt |
| `WA_STYLEDD` | 5345 | Quick Styles |
| `WA_FILLDD` | 5346 | Text Fill |
| `WA_LINEDD` | 5347 | Text Outline |
| `WA_EFFECTSDD` | 5348 | Text Effects |
| `WA_WARPDD` | 5349 | Transform |
| `WA_SIG` | 5350 | Signature Line |
| `WA_DIALOG` | 5353 | WordArt Styles... |
| `DR_SELECT` | 5408 | Select |
| `DR_LASSO` | 5409 | Lasso Select |
| `DR_ERASERLIST` | 5411 | Eraser |
| `DR_ERASESTROKE` | 5412 | Stroke Eraser |
| `DR_ERASEPOINT` | 5413 | Point Eraser |
| `DR_PEN0` | 5414 | Pen |
| `DR_PEN1` | 5415 | Red Pen |
| `DR_PEN2` | 5416 | Blue Pen |
| `DR_PEN3` | 5417 | Pencil |
| `DR_PEN4` | 5418 | Highlighter |
| `DR_ADDPEN` | 5419 | Add Pen |
| `DR_THICKLIST` | 5420 | Thickness |
| `DR_COLORLIST` | 5421 | Color |
| `DR_MYPENS` | 5422 | My Pens |
| `DR_NEXTPEN` | 5423 | Next Added Pen |
| `DR_INKSHAPE` | 5424 | Ink to Shape |
| `DR_CONVERT` | 5425 | Convert |
| `DR_CANVAS` | 5426 | Drawing Canvas |
| `DR_REPLAY` | 5427 | Ink Replay |
| `DR_HIDE` | 5428 | Hide Ink |
| `DR_DELALL` | 5429 | Delete All Ink |
| `DR_THICK0` | 5431 | 0.25 mm |
| `DR_THICK1` | 5432 | 0.5 mm |
| `DR_THICK2` | 5433 | 1 mm |
| `DR_THICK3` | 5434 | 2 mm |
| `DR_THICK4` | 5435 | 4 mm |
| `DR_THICK5` | 5436 | 6 mm |
| `DR_COL0` | 5437 | Black |
| `DR_COL1` | 5438 | Red |
| `DR_COL2` | 5439 | Blue |
| `DR_COL3` | 5440 | Green |
| `DR_COL4` | 5441 | Yellow |
| `DR_COL5` | 5442 | Orange |
| `DR_COL6` | 5443 | Purple |
| `DR_COL7` | 5444 | Grey |
| `TA_TS_NEW` | 5472 | New Style |
| `TA_TS_MODIFY` | 5473 | Modify Style |
| `TA_TS_DELETE` | 5474 | Delete Style |
| `TA_PAINTER` | 5486 | Border Painter |
| `CALENDAR_1` | 5487 | Calendar 1 |
| `CALENDAR_2` | 5488 | Calendar 2 |
| `CALENDAR_3` | 5489 | Calendar 3 |
| `DOUBLE_TABLE` | 5490 | Double Table |
| `MATRIX_5491` | 5491 | Matrix |
| `TABULAR_LIST` | 5492 | Tabular List |
| `WITH_SUBHEADS_1` | 5493 | With Subheads 1 |
| `WITH_SUBHEADS_2` | 5494 | With Subheads 2 |
| `QUICK_TABLES` | 5532 | Quick Tables |
| `SPREADSHEET` | 5533 | Spreadsheet |
| `TB_DRAWTABLE` | 5536 | Draw Table |
| `TB_ERASER` | 5537 | Eraser |
| `TB_DELCELLS` | 5539 | Delete Cells |
| `TB_CELLALIGN` | 5541 | Align |
| `ALIGN_TOP_LEFT` | 5542 | Align Top Left |
| `ALIGN_TOP_CENTRE` | 5543 | Align Top Centre |
| `ALIGN_TOP_RIGHT` | 5544 | Align Top Right |
| `ALIGN_CENTRE_LEFT` | 5545 | Align Centre Left |
| `ALIGN_CENTRE` | 5546 | Align Centre |
| `ALIGN_CENTRE_RIGHT` | 5547 | Align Centre Right |
| `ALIGN_BOTTOM_LEFT` | 5548 | Align Bottom Left |
| `ALIGN_BOTTOM_CENTRE` | 5549 | Align Bottom Centre |
| `ALIGN_BOTTOM_RIGHT` | 5550 | Align Bottom Right |
| `TB_TEXTDIR` | 5551 | Text Direction |
| `HORIZONTAL` | 5552 | Horizontal |
| `ROTATE_ALL_TEXT_90` | 5553 | Rotate all text 90° |
| `ROTATE_ALL_TEXT_270` | 5554 | Rotate all text 270° |
| `TB_CELLMAR` | 5555 | Cell Options |
| `TB_ALTTEXT` | 5557 | Alt Text |
| `TB_TPOS` | 5559 | Positioning |
| `PG_COLUMNS` | 5600 | Columns... |
| `PG_BORDERS` | 5608 | Page Borders... |
| `PG_WATERMARK` | 5610 | Printed Watermark... |
| `PG_HYPHOPTS` | 5614 | Hyphenation Options... |
| `PG_MANUAL` | 5616 | Manual... |
| `PG_LINENUM` | 5620 | Line Numbering Options... |
| `PG_FITPAGE` | 5624 | Fit One Page |
| `NOTES_OPTIONS` | 5664 | Footnote Options |
| `NOTES_SHOW` | 5665 | Show Notes |
| `TP_FIRSTOTHER` | 5741 | Quick Parts |
| `TP_AUTOTEXT` | 5742 | AutoText |
| `TP_OBJECT` | 5743 | Object |
| `TP_TEXTFILE` | 5744 | Text from File... |
| `TP_ORGANIZER` | 5745 | Building Blocks Organizer... |
| `TP_SAVEQP` | 5746 | Save Selection to Quick Part Gallery... |
| `TP_SAVEAT` | 5747 | Save Selection to AutoText Gallery... |
| `TP_DOCPROP` | 5748 | Document Property... |
| `TP_TEMPLATES` | 5749 | Document Template |
| `TP_F3` | 5763 | AutoText (F3) |
| `TP_SAVETPL` | 5764 | Save as Template... |
| `INFO_AUTOSAVE` | 5793 | AutoSave |
| `INFO_PROPS` | 5794 | Properties... |
| `INFO_INSPECT` | 5799 | Inspect Document... |
| `INFO_ACC` | 5802 | Check Accessibility |
| `INFO_COMPAT` | 5808 | Check Compatibility... |
| `INFO_VERSIONS` | 5809 | Version History... |
| `INFO_RECOVER` | 5813 | Recover Unsaved Documents... |
| `INFO_ALTPANE` | 5816 | Alt Text |
| `WW_NEWWIN` | 5856 | New Window |
| `WW_ARRANGE` | 5857 | Arrange All |
| `WW_SPLIT` | 5858 | Split |
| `WW_SWITCH` | 5859 | Switch Windows |
| `WW_VERTICAL` | 5860 | Vertical |
| `WW_SIDE` | 5861 | Side to Side |
| `WW_MANY` | 5862 | Many Pages |
| `WW_ZOOMDLG` | 5863 | Zoom... |
| `WW_RCOL` | 5865 | Column Width |
| `WW_RCOLOR` | 5866 | Page Color |
| `WW_RSIZE` | 5867 | Text Size |
| `WW_RSPACE` | 5868 | Line Spacing |
| `WW_WIN0` | 5870 | 1 |
| `C_2` | 5871 | 2 |
| `C_3` | 5872 | 3 |
| `C_4` | 5873 | 4 |
| `C_5` | 5874 | 5 |
| `C_6` | 5875 | 6 |
| `C_7` | 5876 | 7 |
| `C_8` | 5877 | 8 |
| `WW_MANY0` | 5878 | 2 Pages |
| `C_3_PAGES` | 5879 | 3 Pages |
| `C_4_PAGES` | 5880 | 4 Pages |
| `C_2_X_2_PAGES` | 5881 | 2 x 2 Pages |
| `C_2_X_3_PAGES` | 5882 | 2 x 3 Pages |
| `C_2_X_4_PAGES` | 5883 | 2 x 4 Pages |
| `WW_RCOL0` | 5884 | Column Width: Narrow |
| `COLUMN_WIDTH_DEFAULT` | 5885 | Column Width: Default |
| `COLUMN_WIDTH_WIDE` | 5886 | Column Width: Wide |
| `WW_RCOLOR0` | 5887 | Page Color: None |
| `PAGE_COLOR_SEPIA` | 5888 | Page Color: Sepia |
| `PAGE_COLOR_INVERSE` | 5889 | Page Color: Inverse |
| `WW_RSIZE0` | 5890 | Text Size: Smaller |
| `TEXT_SIZE_DEFAULT` | 5891 | Text Size: Default |
| `TEXT_SIZE_LARGER` | 5892 | Text Size: Larger |
| `TEXT_SIZE_LARGEST` | 5893 | Text Size: Largest |
| `WW_RSPACE0` | 5894 | Line Spacing: Default |
| `LINE_SPACING_WIDER` | 5895 | Line Spacing: Wider |
| `WW_PAPER` | 5896 | Screen Paper |
| `WW_PAPER0` | 5897 | Document (White) |
| `SOFT_GREEN` | 5898 | Soft Green |
| `WARM_CREAM` | 5899 | Warm Cream |
| `SOFT_GRAY` | 5900 | Soft Gray |
| `WW_SBS` | 5901 | Side by Side |
| `WW_SYNC` | 5902 | Sync Scrolling |
| `CU_OPTIONS` | 5923 | Options... |
| `CU_RIBBON` | 5924 | Customize Ribbon... |
| `CU_QAT` | 5925 | Customize Quick Access Toolbar... |
| `CU_KEYS` | 5926 | Customize Keyboard... |
| `CU_TELLME` | 5927 | Tell Me... (Help) |
| `CU_KEYTIPS` | 5930 | KeyTips (F10) |
| `CU_H1` | 5931 | Heading 1 (Ctrl-Alt-1) |
| `CU_H2` | 5932 | Heading 2 (Ctrl-Alt-2) |
| `CU_H3` | 5933 | Heading 3 (Ctrl-Alt-3) |
| `CU_NORMAL` | 5934 | Normal (Ctrl-Shift-N) |
| `CU_CASE` | 5935 | Change Case (Shift-F3) |
| `CU_GROW1` | 5936 | Grow Font 1 pt (Ctrl-]) |
| `CU_SHRINK1` | 5937 | Shrink Font 1 pt (Ctrl-[) |
| `CU_DBLUL` | 5938 | Double Underline (Ctrl-Shift-D) |
| `CU_WORDUL` | 5939 | Word Underline (Ctrl-Shift-W) |
| `CU_FONTBOX` | 5940 | Font Box (Ctrl-Shift-F) |
| `CU_SIZEBOX` | 5941 | Size Box (Ctrl-Shift-P) |
| `CU_STYLEBOX` | 5942 | Apply Styles (Ctrl-Shift-S) |
| `CU_COPYR` | 5943 | Copyright (Ctrl-Alt-C) |
| `CU_REGD` | 5944 | Registered (Ctrl-Alt-R) |
| `CU_TRADE` | 5945 | Trade Mark (Ctrl-Alt-T) |
| `CU_ELLIPSIS` | 5946 | Ellipsis (Ctrl-Alt-.) |
| `CU_EMDASH` | 5947 | Em Dash (Ctrl-Alt-minus) |
| `CU_ENDASH` | 5948 | En Dash (Ctrl-keypad minus) |
| `CU_COLLAPSE` | 5950 | Collapse the Ribbon (Ctrl-F1) |
| `I_LTR` | 5984 | Left-to-Right |
| `I_RTL` | 5985 | Right-to-Left |
| `I_PHONETIC` | 5986 | Phonetic Guide... |
| `I_ASIAN` | 5989 | Asian Layout |
| `I_COMBINE` | 5990 | Combine Characters |
| `I_TWOLINES` | 5991 | Two Lines in One... |
| `I_HVERT` | 5993 | Horizontal in Vertical |
| `I_EALCLEAR` | 5994 | Remove Asian Layout |
| `I_EM1` | 5996 | Emphasis Mark: Dot |
| `I_EM2` | 5997 | Emphasis Mark: Comma |
| `I_EM3` | 5998 | Emphasis Mark: Circle |
| `I_EM4` | 5999 | Emphasis Mark: Under Dot |
| `I_TYPO` | 6000 | Asian Typography... |
| `I_GRID` | 6002 | Document Grid... |
| `I_SECTRTL` | 6004 | Section Direction |
| `I_TEXTDIR` | 6005 | Text Direction |
| `I_TD0` | 6006 | Horizontal |
| `I_TD1` | 6007 | Vertical |
| `I_TD2` | 6008 | Rotate All Text 270° |
| `I_TABLERTL` | 6009 | Table Direction |
| `I_OPTIONS` | 6010 | Right-to-Left and Asian Options... |
| `I_FONTS` | 6012 | Asian and Complex Script Fonts... |
| `I_RUNRTL` | 6014 | Right-to-Left Text (Run) |
| `RTF_SAVE` | 6048 | Save As Rich Text... |
| `ODT_SAVE` | 6112 | Save As OpenDocument Text... |
| `HTML_SAVE` | 6176 | Save As Web Page... |
| `MD_SAVE` | 6177 | Save As Markdown... |
| `MD_SOURCE` | 6178 | Markdown Source |
| `TEX_SAVE` | 6179 | Save As LaTeX... |
| `PDFX_IMAGE` | 6304 | Export Image... |
| `PDFX_OPTIONS` | 6305 | Export Options... |
| `PL_LANGWIN` | 6432 | Set Proofing Language... |
| `PL_LANGDD` | 6433 | Language |
| `PL_NOCHECK` | 6435 | Do Not Check Spelling or Grammar |
