| mac/qm_print.S - Octavo on the classic Mac OS: the Printing Manager's calls. GPL-2.0-only, as Quill.
|
| The Printing Manager of System 7 is one trap, _PrGlue ($A8FD), with a long selector pushed after the
| arguments (Inside Macintosh: Imaging With QuickDraw, "Printing Manager Reference"; the selectors are
| Printing.h's: high byte the routine, then the bytes of arguments and result). Pascal calls: room for
| the result first, the arguments left to right, the selector, the trap; the trap pops what it was
| given. C calls these with its arguments on the stack (4(sp) the first); d2-d7/a2-a6 are kept.
	.text
	.even

| PRGLUE name, selector, args (longs), result (0 none, 1 a Boolean, 2 a word, 4 a long; a Boolean has a
| word's room, its value in the high byte)
.macro PRGLUE name, sel, nargs, res
	.globl	\name
\name:
	.if \res == 1
	.set RM, 2
	.else
	.set RM, \res
	.endif
	movem.l	%d2-%d7/%a2-%a6,-(%sp)		| 44 bytes: the first argument is at 48(sp)
	.if \res == 1
	subq.l	#2,%sp
	.endif
	.if \res >= 2
	subq.l	#\res,%sp
	.endif
	.if \nargs >= 1
	move.l	48+RM(%sp),-(%sp)
	.endif
	.if \nargs >= 2
	move.l	56+RM(%sp),-(%sp)
	.endif
	.if \nargs >= 3
	move.l	64+RM(%sp),-(%sp)
	.endif
	.if \nargs >= 4
	move.l	72+RM(%sp),-(%sp)
	.endif
	.if \nargs >= 5
	move.l	80+RM(%sp),-(%sp)
	.endif
	move.l	#\sel,-(%sp)
	.short	0xA8FD				| _PrGlue
	moveq	#0,%d0
	.if \res == 1
	tst.b	(%sp)+			| a byte off the stack pointer moves it by two: the word's room
	sne	%d0
	and.l	#1,%d0
	.endif
	.if \res == 2
	move.w	(%sp)+,%d0
	.endif
	.if \res == 4
	move.l	(%sp)+,%d0
	move.l	%d0,%a0				| a pointer result: the m68k ELF ABI's callers take it from a0
	.endif
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
.endm

| each argument above is fetched 8 bytes further than the one before because the previous push moved
| the stack pointer by 4: 48 + 4*k for argument k, plus 4*k for the k pushes made before it
	PRGLUE	qp_open,	0xC8000000, 0, 0	| PrOpen
	PRGLUE	qp_close,	0xD0000000, 0, 0	| PrClose
	PRGLUE	qp_error,	0xBA000000, 0, 2	| PrError: INTEGER
	PRGLUE	qp_default,	0x20040480, 1, 0	| PrintDefault(hPrint)
	PRGLUE	qp_validate,	0x52040498, 1, 1	| PrValidate(hPrint): BOOLEAN
	PRGLUE	qp_stldialog,	0x2A040484, 1, 1	| PrStlDialog(hPrint): BOOLEAN
	PRGLUE	qp_jobdialog,	0x32040488, 1, 1	| PrJobDialog(hPrint): BOOLEAN
	PRGLUE	qp_opendoc,	0x04000C00, 3, 4	| PrOpenDoc(hPrint, pPrPort, pIOBuf): TPPrPort
	PRGLUE	qp_closedoc,	0x08000484, 1, 0	| PrCloseDoc(pPrPort)
	PRGLUE	qp_openpage,	0x10000808, 2, 0	| PrOpenPage(pPrPort, pPageFrame)
	PRGLUE	qp_closepage,	0x1800040C, 1, 0	| PrClosePage(pPrPort)
	PRGLUE	qp_picfile,	0x60051480, 5, 0	| PrPicFile(hPrint, pPrPort, pIOBuf, pDevBuf, VAR prStatus)
