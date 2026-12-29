	# rsp_tela64: imagem do PS1 (15 bits) vira pontos da tela do N64, feita no RSP. O processador so da a ordem.
	# Cada linha sai em dois lugares: na tela em montagem, na cor do N64, e na memoria de video do kit, como o jogo a gravou.
#include <rsp_queue.inc>
	.set noreorder
	.set at

	.data
	RSPQ_BeginOverlayHeader
		RSPQ_DefineCommand TELA_Imagem, 20
	RSPQ_EndOverlayHeader
	RSPQ_EmptySavedState

	.align 4
TELA_K:	.half 0x001F, 0x03E0, 0x7C00, 0x0800, 0x0002, 0x0080, 0x0001, 0
TELA_PAR:	.half 0xFFFF, 0, 0xFFFF, 0, 0xFFFF, 0, 0xFFFF, 0
TELA_IMPAR:	.half 0, 0xFFFF, 0, 0xFFFF, 0, 0xFFFF, 0, 0xFFFF

	.bss
	.align 4
TELA_LE:	.ds.b 1040			/* a linha como veio (ate 512 pontos), mais a sobra do alinhamento */
TELA_VRAM:	.ds.b 1024

	.text
	#define fonte  s1
	#define tela   s2
	#define vram   s3
	#define linhas s5
	#define bytes  s6
	#define passo  s7		/* bytes de uma linha da tela para a outra */
	#define troca  s8

	# a0: de onde vem; a1: ponto na tela; a2: ponto na memoria de video (linhas de 2048 bytes)
	# a3: bit 31 = pontos trocados dentro da palavra | linhas << 16 | bytes por linha; quinta palavra: passo da tela
	.func TELA_Imagem
TELA_Imagem:
	lw passo, CMD_ADDR(0x10, 0x14)
	move fonte, a0
	move tela, a1
	move vram, a2
	andi bytes, a3, 0xFFFF
	srl linhas, a3, 16
	andi linhas, 0x7FFF
	srl troca, a3, 31
	li t0, %lo(TELA_K)
	lqv $v30, 0x00,t0
	lqv $v28, 0x10,t0
	lqv $v29, 0x20,t0
	vxor $v00, $v00, $v00
TELA_Linha:
	move s0, fonte
	li s4, %lo(TELA_LE)
	jal DMAIn
	addiu t0, bytes, 7			# 8 bytes a mais: a origem pode comecar no meio de um bloco de 8
	li t1, %lo(TELA_LE)			# a tela sai por cima da entrada (sempre atras da leitura)
	li t2, %lo(TELA_VRAM)
	add t3, t1, bytes
	lqv $v01, 0x00,s4
	lrv $v01, 0x10,s4
TELA_Oito:
	beqz troca, 1f
	addiu s4, 16
	vand $v02, $v28, $v01.q1
	vand $v03, $v29, $v01.q0
	vor $v01, $v02, $v03
1:	vand $v04, $v01, $v30.e2
	vand $v05, $v01, $v30.e0
	vand $v06, $v01, $v30.e1
	sqv $v01, 0x00,t2
	vmudl $v07, $v04, $v30.e5		# azul >> 9
	lqv $v01, 0x00,s4
	vmadn $v07, $v05, $v30.e3		# vermelho << 11
	lrv $v01, 0x10,s4
	vmadn $v07, $v06, $v30.e4		# verde << 1
	addiu t1, 16
	vor $v07, $v07, $v30.e6
	addiu t2, 16
	bne t1, t3, TELA_Oito
	sqv $v07, -0x10,t1

	move s0, tela
	li s4, %lo(TELA_LE)
	jal DMAOutAsync
	addiu t0, bytes, -1
	move s0, vram
	li s4, %lo(TELA_VRAM)
	jal DMAOutAsync
	addiu t0, bytes, -1
	add fonte, bytes
	add tela, passo
	addiu linhas, -1
	bnez linhas, TELA_Linha
	addiu vram, 2048
	jal DMAWaitIdle			# o som pode entrar agora e usar esta memoria
	nop
	j RSPQ_Loop
	nop
	.endfunc

