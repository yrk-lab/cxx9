/*
 * 9legacy's _main calls main itself; this one, linked before libc's,
 * calls _callmain (callmain.c) as 9front's does.  amd64.  The frame
 * puts argc, which the kernel left on the stack, where _callmain
 * has its second argument.
 */
TEXT	_main(SB), 1, $8
	MOVQ	AX, _tos(SB)
	MOVQ	$main(SB), RARG
	CALL	_callmain(SB)
