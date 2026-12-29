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
	lui $t0,%hi(bytes)		# palavra desalinhada: 4 bytes de bytes+1 para solta+3, e de volta
	addiu $t0,$t0,%lo(bytes)
	lui $t1,%hi(solta)
	addiu $t1,$t1,%lo(solta)
	addu $t2,$zero,$zero
	lwl $t2,4($t0)
	lwr $t2,1($t0)
	swl $t2,6($t1)
	swr $t2,3($t1)
	lbu $t3,3($t1)
	lbu $t4,1($t0)
	lbu $t5,6($t1)
	lbu $t6,4($t0)
	bne $t3,$t4,1f
	lbu $t3,2($t1)			# os vizinhos nao mudam
	bne $t5,$t6,1f
	lbu $t4,7($t1)
	nop
	addu $t3,$t3,$t4
	addiu $t4,$zero,0x99		# 0x55 + 0x44
	bne $t3,$t4,1f
	nop
	addiu $s0,$s0,1			# -> 1
1:	lui $a0,%hi(bytes)		# laco que comeca dentro de um delay slot, com ponteiro que desalinha: "-1ADD" -> 295
	jal somab
	addiu $a0,$a0,%lo(bytes)
	addu $s0,$s0,$v0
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

somab:	lw $t7,0($a0)
	addiu $a1,$zero,5
	addu $v0,$zero,$zero
	beqz $t7,2f
1:	lbu $t3,0($a0)
	addiu $a1,$a1,-1
	addu $v0,$v0,$t3
	bnez $a1,1b
	addiu $a0,$a0,1
2:	jr $ra
	nop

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

# int teste_gte(void): gira e projeta tres pontos, com luz e area, e junta tudo num numero. As operacoes do GTE vao em .word, como o compilador do PS1 as grava.
	.globl teste_gte
teste_gte: lui $t0,%hi(cena)
	addiu $t0,$t0,%lo(cena)
	addiu $t1,$zero,8		# matriz e posicao: cop2 controle 0-7
	lw $t2,0($t0)
	lw $t3,4($t0)
	ctc2 $t2,$0
	ctc2 $t3,$1
	lw $t2,8($t0)
	lw $t3,12($t0)
	ctc2 $t2,$2
	ctc2 $t3,$3
	lw $t2,16($t0)
	addiu $t3,$zero,320
	ctc2 $t2,$4
	ctc2 $t3,$26			# distancia da tela
	ctc2 $zero,$5
	ctc2 $zero,$6
	addiu $t2,$zero,900
	ctc2 $t2,$7
	lui $t2,160
	ctc2 $t2,$24
	lui $t2,120
	ctc2 $t2,$25
	lwc2 $0,20($t0)
	lwc2 $1,24($t0)
	lwc2 $2,28($t0)
	lwc2 $3,32($t0)
	lwc2 $4,36($t0)
	lwc2 $5,40($t0)
	mult $t1,$t1			# HI/LO atravessam a operacao
	.word 0x4A280030		# RTPT
	cfc2 $v0,$31			# aviso de estouro
	mflo $t2
	addu $v0,$v0,$t2
	mfc2 $t2,$12
	mfc2 $t3,$13
	xor $v0,$v0,$t2
	sll $t3,$t3,1
	xor $v0,$v0,$t3
	swc2 $14,44($t0)
	swc2 $11,48($t0)
	.word 0x4B400006		# NCLIP
	bltz $v0,1f
	mfc2 $t2,$24
	addiu $v0,$v0,1
1:	addu $v0,$v0,$t2
	lw $t2,44($t0)
	lw $t3,48($t0)
	xor $v0,$v0,$t2
	addu $v0,$v0,$t3
	mtc2 $v0,$30			# zeros a esquerda
	nop
	nop
	mfc2 $t2,$31
	mfc2 $t3,$29			# cor de 15 bits
	sll $t2,$t2,20
	addu $v0,$v0,$t2
	jr $ra
	xor $v0,$v0,$t3

	.data
	.align 2
pfn:	.word square
cases:	.word c0,c1,c2
halves:	.half 1000,-2000,3000,-4000,5000
	.align 2
	.globl bytes
bytes:	.asciiz "TRADUZIDO-PS1"
	.align 2
solta:	.word 0x00550000,0x44000000	# solta+2 = 0x55 e solta+7 = 0x44
	.word 0
text:	.asciiz "resultado"
	.align 2
	.align 2
cena:	.half 3547,0,-2048, 0,4096,0, 2048,0,3547, 0		# 30 graus em torno de Y
	.half 100,50,-30,0, -80,60,10,0, 20,-90,40,0
	.space 8
