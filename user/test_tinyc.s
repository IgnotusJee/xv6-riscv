							# label add
	.text
	.align	2
	.globl	add
	.type	add,@function
add:
							# begin
	addi sp,sp,-48
	sd ra,40(sp)
	sd s0,32(sp)
	addi s0,sp,48
	sw a0, -36(s0)
	sw a1, -40(s0)
							# param int x
							# param int y
							# var int t1
							# t1 = x + y
	lw a5, -20(s0)
	lw a4, -36(s0)
	lw a3, -40(s0)
	add a5, a4, a3
	sw a5, -20(s0)
							# return t1
	mv a0,a5
							# end

	ld ra,40(sp)
	ld s0,32(sp)
	addi sp,sp,48
	jr ra
							# label main
	.text
	.align	2
	.globl	main
	.type	main,@function
main:
							# begin
	addi sp,sp,-32
	sd ra,24(sp)
	sd s0,16(sp)
	addi s0,sp,32
							# var int a
							# var int b
							# var int c
							# output "waiting for input\n"
	lla a5, .LC0
	lla a0, .LC0
	call printf@plt
							# input a
	addi a1, s0, -20
	lla a0, .LC3
	call scanf@plt
							# input b
	addi a1, s0, -24
	lla a0, .LC3
	call scanf@plt
							# var int t2
							# arg int b
							# arg int a
							# t2 = call add
	lw a1, -24(s0)
	lw a0, -20(s0)
	call add@plt
	sw a0, -32(s0)
							# c = t2
	sw a0, -28(s0)
							# output "going to output\n"
	lla a5, .LC1
	lla a0, .LC1
	call printf@plt
							# output c
	lw a5, -28(s0)
	lw a1, -28(s0)
	lla a0, .LC3
	call printf@plt
							# output "\n"
	lla a5, .LC2
	lla a0, .LC2
	call printf@plt
							# return 0
	mv a0,zero
							# end

	ld ra,24(sp)
	ld s0,16(sp)
	addi sp,sp,32
	jr ra
	.section	.rodata
	.align	2
.LC3:
	.string	"%d"
	.section	.rodata
	.align	2
.LC2:
	.string	"\n"
	.section	.rodata
	.align	2
.LC1:
	.string	"going to output\n"
	.section	.rodata
	.align	2
.LC0:
	.string	"waiting for input\n"

							# tail
	.ident "tiny-compiler"
