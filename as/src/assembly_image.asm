; tells the NASM assembler to generate code designed to run on 64-bit processors
bits 64
; tell NASM to compile our program with rip-relative addressing
default rel

segment .data

segment .bss

segment .text
global getPixelSize
global isMaskApplicable

getPixelSize:
	lea		eax , [ecx * 4]
	add		eax , 21
	ret

isMaskApplicable:
	movsx	ecx, cx  ; signed row
	movsx	edx, dx  ; signed column
	movzx	r8d, r8b ; unsigned maskNumber
	
	cmp		r8d , 0
	jne		.V1
	add		ecx , edx
	xor		ecx , 0x01
	and		ecx , 0x01
	mov		eax, ecx
	ret
	
.V1:
	cmp		r8d , 1
	jne		.V2
	xor		ecx , 0x01
	and		ecx , 0x01
	mov		eax, ecx
	ret

.V2:
	cmp		r8d , 2
	jne		.V3
	mov		eax , edx  ; div expects first operand here
	cdq				; not sure what this does, prepare division or sum
	mov		r9d, 3  ; second operand needs to be in register
	idiv	r9d
	cmp		edx , 0
	sete	al  ; a = 1 if equal
	movzx	eax , al  ; 0 extend rax
	ret
	
.V3:
	cmp		r8d , 3
	jne		.V4
	lea		eax , [ecx + edx]; div expects first operand here
	cdq				; not sure what this does, prepare division or sum
	mov		r9d, 3  ; second operand needs to be in register
	idiv	r9d
	cmp		edx , 0
	sete	al  ; a = 1 if equal
	movzx eax, al
	ret

.V4:
	cmp		r8d , 4
	jne		.V5
	shr		ecx , 1  ; row / 2
	mov		eax , edx  ; div expects first operand here
	cdq				; not sure what this does, prepare division or sum
	mov		r9d, 3  ; second operand needs to be in register
	idiv	r9d  ; result in eax
	add		eax , ecx
	xor		eax , 0x01
	and		eax , 0x01
	ret

.V5:
	cmp		r8d , 5
	jne		.V6
	mov		eax , ecx
	imul	eax , edx  ; row * col
	mov		r8d , eax
	and		r8d , 0x01 ; (row * col) % 2
	
	cdq				; not sure what this does, prepare division or sum
	mov		r9d, 3  ; second operand needs to be in register
	idiv	r9d
	add		r8d , edx
	cmp		r8d , 0
	sete	al
	movzx	eax , al  ; 0 extend rax
	ret

.V6:
	cmp		r8d , 6
	jne		.V7
	mov		eax , ecx
	imul	eax , edx  ; row * col
	mov		r8d , eax
	and		r8d , 0x01 ; (row * col) % 2
	
	cdq				; not sure what this does, prepare division or sum
	mov		r9d , 3  ; second operand needs to be in register
	idiv	r9d
	add		r8d , edx
	xor		r8d , 0x01
	and		r8d , 0x01
	mov		eax , r8d
	ret

.V7:
	cmp		r8d , 7
	jne		.end
	mov		eax , ecx
	imul	eax , edx  ; row * col
	lea		r8d , [ecx + edx] ; row + col
	and		r8d , 0x01 ; (row + col) % 2
	
	cdq				; not sure what this does, prepare division or sum
	mov		r9d , 3  ; second operand needs to be in register
	idiv	r9d
	add		r8d , edx
	xor		r8d , 0x01
	and		r8d , 0x01
	mov		eax, r8d
	ret

.end:
	mov		eax, 0 ; return false
	ret