; tells the NASM assembler to generate code designed to run on 64-bit processors
bits 64
; tell NASM to compile our program with rip-relative addressing
default rel

; constants
MODE_NUMERIC		equ 0
MODE_ALPHANUMERIC	equ 1
MODE_BYTES			equ 2

segment .data

segment .bss

segment .text
global upper
global determineMode
global writeModeIndicator
global alphanumericValue
global getChar

extern p00, p10, p01, p11
extern inverted

upper:	
	xor		r9, r9 ;i
	
.for_loop:
	cmp		r9, rcx 
	jae		.for_end ;i < len
	
	mov		al, [rdx + r9] ;c
	cmp		al, 'a'
	jb		.not_lower
	cmp		al, 'z'
	ja		.not_lower
	sub		al, ('a' - 'A')
.not_lower:
	mov		[r8 + r9], al ; copy[i] = c
	inc		r9 ; i++
	jmp		.for_loop

.for_end:
	ret

determineMode:
	xor		r8, r8 ; onlyNums = MODE_NUMERIC
	xor		r9 , r9 ; i = 0

.for_loop:
	cmp		r9 , rcx
	jae		.for_end
	
	mov		al , [rdx + r9] ; char text[i]
	
	cmp		r8 , MODE_NUMERIC
	jne		.for_middle
	cmp		al , '0'
	jb		.first_false
	cmp		al , '9'
	jbe		.for_middle

.first_false:
	mov		r8 , MODE_ALPHANUMERIC ; onlyNums = false

.for_middle:
	cmp		r8 , MODE_ALPHANUMERIC ; !onlyNums
	jne		.for_finish
	
	; big_first
	cmp		al , '0'
	jae		.big_second
	cmp		al , ' '
	je		.big_second
	cmp		al , '$'
	je		.big_second
	cmp		al , '%'
	je		.big_second
	cmp		al , '*'
	je		.big_second
	cmp		al , '+'
	je		.big_second
	cmp		al , '-'
	je		.big_second
	cmp		al , '.'
	je		.big_second
	cmp		al , '/'
	je		.big_second
	mov		rax , 2 ; return MODE_BYTES
	ret

.big_second:
	cmp		al , '9'
	jbe		.big_third
	cmp		al , 'A'
	jae		.big_third
	cmp		al , ':'
	je		.big_third
	mov		rax , 2 ; return MODE_BYTES
	ret

.big_third:
	cmp		al , 'Z'
	jbe		.for_finish
	mov		rax , 2 ; return MODE_BYTES
	ret

.for_finish:
	inc		r9 ; i++
	jmp		.for_loop

.for_end:
	mov		rax , r8
	ret

writeModeIndicator:
	mov		r8b , 0b00010000
	shl		r8b , cl
	mov		[rdx] , r8b
	ret

alphanumericValue:
	cmp		cl , ' '
	jne		.dol
	mov		al , 36
	ret
.dol:
	cmp		cl , '$'
	jne		.per
	mov		al , 37
	ret
.per:
	cmp		cl , '%'
	jne		.sta
	mov		al , 38
	ret
.sta:
	cmp		cl , '*'
	jne		.add
	mov		al , 39
	ret
.add:
	cmp		cl , '+'
	jne		.min
	mov		al , 40
	ret
.min:
	cmp		cl , '-'
	jne		.dot
	mov		al , 41
	ret
.dot:
	cmp		cl , '.'
	jne		.sla
	mov		al , 42
	ret
.sla:
	cmp		cl , '/'
	jne		.col
	mov		al , 43
	ret
.col:
	cmp		cl , ':'
	jne		.end
	mov		al , 44
	ret
.end:
	cmp		cl , 'A'
	jae		.upper
	lea		eax , [ecx - '0']
	ret
.upper:
	lea		eax , [ecx - 'A' + 10]
	ret

getChar:	; white = 1; black = 2. but we substract and put up higher so. 00 is white white. 10 is black white
	sub		ecx , 1
	shl		ecx , 1		;up<<
	sub		edx , 1
	add		ecx , edx
	mov		al , [inverted]
	cmp		al , 0
	je		.notinv
	xor		ecx , 0b11	; flip lower 2 bits (the ones we are using)
	
.notinv:
	lea		rax , [.jumpTable]
	movsxd	rcx, dword [rax + rcx*4]	; load offset from table
	add		rax , rcx
	jmp		rax
	
.jumpTable:		;holds 4 B signed offsets
	dd .ww - .jumpTable
	dd .wb - .jumpTable
	dd .bw - .jumpTable
	dd .bb - .jumpTable
	
.ww:
	lea		rax , [p00]
	ret
.wb:
	lea		rax , [p01]
	ret
.bw:
	lea		rax , [p10]
	ret
.bb:
	lea		rax , [p11]
	ret
