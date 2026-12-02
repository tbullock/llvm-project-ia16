	/* Freestanding 80286 protected-mode entry for the IA-16 acceptance runtime. */
	.section .startup,"ax",@progbits
	.code16
	.globl _start
	.type _start,@function
_start:
	cli
	cld
	movw %cs, %ax
	movw %ax, %ds
	movw %ax, %es

	/* Convert the DOS load segment to a 20-bit physical address. */
	movw %ax, %bx
	shlw $4, %ax
	shrw $12, %bx

	.macro IA16_SET_BASE descriptor, lma
	pushw %ax
	pushw %bx
	addw $\lma, %ax
	adcw $0, %bx
	movw %ax, \descriptor + 2
	movb %bl, \descriptor + 4
	popw %bx
	popw %ax
	.endm

	IA16_SET_BASE ia16_gdt_code, __ia16_pmtext_lma
	IA16_SET_BASE ia16_gdt_data, __ia16_pmdata_descriptor_lma
	IA16_SET_BASE ia16_gdt_far_code, __ia16_pmfartext_lma
	IA16_SET_BASE ia16_gdt_far_data, __ia16_pmfardata_lma
	IA16_SET_BASE ia16_gdtr, ia16_gdt

	lgdtw ia16_gdtr
	movw $1, %ax
	lmsww %ax

	/* The custom relocations construct offset 0 and selector 0x08. */
	.byte 0xea
	.short 0
	.reloc .-2, R_386_OFF16, ia16_pm_entry
	.short 0
	.reloc .-2, R_386_SEL16, ia16_pm_entry
	.size _start, .-_start

	.section .startup.data,"aw",@progbits
	.p2align 3
ia16_gdt:
	.quad 0
ia16_gdt_code:
	.short 0xffff, 0
	.byte 0, 0x9a, 0, 0
ia16_gdt_data:
	.short 0xffff, 0
	.byte 0, 0x92, 0, 0
ia16_gdt_far_code:
	.short 0xffff, 0
	.byte 0, 0x9a, 0, 0
ia16_gdt_far_data:
	.short 0xffff, 0
	.byte 0, 0x92, 0, 0
ia16_gdt_end:
ia16_gdtr:
	.short ia16_gdt_end - ia16_gdt - 1
	.long 0

	.section .text.ia16.pm.entry,"ax",@progbits
	.globl ia16_pm_entry
	.type ia16_pm_entry,@function
ia16_pm_entry:
	movw $0x10, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	movw $__ia16_pm_stack_top_offset, %sp
	xorw %ax, %ax
	movw $__ia16_bss_start_offset, %di
	movw $__ia16_bss_size, %cx
	rep stosb
	callw ia16_pm_main
	testw %ax, %ax
	jne .Lfailure
	.byte 0xbe
	.short 0
	.reloc .-2, R_386_OFF16, ia16_pm_success_signature
	jmp .Lemit
.Lfailure:
	.byte 0xbe
	.short 0
	.reloc .-2, R_386_OFF16, ia16_pm_failure_signature
.Lemit:
	lodsb
	testb %al, %al
	je ia16_pm_halt
	outb %al, $0xe9
	jmp .Lemit

	.globl ia16_pm_halt
ia16_pm_halt:
	cli
	hlt
	jmp ia16_pm_halt
	.size ia16_pm_entry, .-ia16_pm_entry

	.section .note.ia16.mode,"",@note
	.p2align 2
	.long 5
	.long 20
	.long 2
	.asciz "IA16"
	.p2align 2
	.asciz "IA16-MODE:protected"
	.p2align 2

	.section .note.GNU-stack,"",@progbits
