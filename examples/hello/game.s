# Um "jogo" de PS1 minusculo, escrito para este exemplo: usa so o que o tradutor promete cobrir.
	.set noreorder
	.set noat
	.text
	.globl start
# int start(void): ordena bytes, soma meias-palavras, recursao, ponteiro de funcao, tabela de saltos, scratchpad e C nativo
start:	addiu $sp,$sp,-32
	sw $ra,28($sp)
	sw $s0,24($sp)
	sw $s1,20($sp)
	lui $a0,%hi(bytes)
	addiu $a0,$a0,%lo(bytes)
	jal sort
	addiu $a1,$zero,13
	lui $a0,%hi(halves)
	addiu $a0,$a0,%lo(halves)
	jal sum16
	addiu $a1,$zero,5
	addu $s0,$v0,$zero		# -> 1000-2000+3000-4000+5000 = 3000
	jal fib
	addiu $a0,$zero,15		# -> 610
	addu $s0,$s0,$v0
	lui $t0,%hi(pfn)		# chamada por ponteiro
	lw $t0,%lo(pfn)($t0)
	nop
	jalr $t0
	addiu $a0,$zero,7		# -> 49
	addu $s0,$s0,$v0
	addu $s1,$zero,$zero
1:	jal pick			# tabela de saltos: 5 + 50 + 500
	addu $a0,$s1,$zero
	addu $s0,$s0,$v0
	addiu $s1,$s1,1
	slti $t0,$s1,3
	bnez $t0,1b
	nop
	lui $t0,0x1F80			# scratchpad
	sw $s0,0x100($t0)
	lui $a0,%hi(text)
	addiu $a0,$a0,%lo(text)
	jal print			# funcao nativa em C
	lw $a1,0x100($t0)
	addu $v0,$s0,$zero
	lw $ra,28($sp)
	lw $s0,24($sp)
	lw $s1,20($sp)
	jr $ra
	addiu $sp,$sp,32

sort:	addiu $a1,$a1,-1		# ordenacao por bolha de bytes
	blez $a1,3f
	addu $t0,$zero,$zero
1:	addu $t1,$a0,$t0
	lbu $t2,0($t1)
	lbu $t3,1($t1)
	addiu $t0,$t0,1
	sltu $t4,$t3,$t2
	beqz $t4,2f
	slt $t5,$t0,$a1
	sb $t3,0($t1)
	sb $t2,1($t1)
2:	bnez $t5,1b
	nop
	b sort
	nop
3:	jr $ra
	nop

sum16:	addu $v0,$zero,$zero
1:	lh $t0,0($a0)
	addiu $a1,$a1,-1
	addu $v0,$v0,$t0
	bgtz $a1,1b
	addiu $a0,$a0,2
	jr $ra
	nop

fib:	slti $t0,$a0,2
	beqz $t0,1f
	addiu $sp,$sp,-24
	addiu $sp,$sp,24
	jr $ra
	addu $v0,$a0,$zero
1:	sw $ra,20($sp)
	sw $s0,16($sp)
	sw $a0,24($sp)
	jal fib
	addiu $a0,$a0,-1
	addu $s0,$v0,$zero
	lw $a0,24($sp)
	jal fib
	addiu $a0,$a0,-2
	addu $v0,$v0,$s0
	lw $ra,20($sp)
	lw $s0,16($sp)
	jr $ra
	addiu $sp,$sp,24

square:	mult $a0,$a0
	mflo $v0
	jr $ra
	nop

pick:	sll $t0,$a0,2
	lui $at,%hi(cases)
	addu $at,$at,$t0
	lw $t1,%lo(cases)($at)
	nop
	jr $t1
	nop
c0:	jr $ra
	addiu $v0,$zero,5
c1:	jr $ra
	addiu $v0,$zero,50
c2:	jr $ra
	addiu $v0,$zero,500

	.globl print
print:	jr $ra				# trocada pela versao em C (hello.json)
	nop

	.data
	.align 2
pfn:	.word square
cases:	.word c0,c1,c2
halves:	.half 1000,-2000,3000,-4000,5000
	.align 2
	.globl bytes
bytes:	.asciiz "TRADUZIDO-PS1"
	.align 2
text:	.asciiz "resultado"
	.align 2
