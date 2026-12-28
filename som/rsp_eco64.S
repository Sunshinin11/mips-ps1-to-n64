	# rsp_eco64: eco no RSP, por cima do mixer do SDK.
	#
	# Roda no meio de uma rodada do mixer, depois dos canais que levam eco e antes dos outros: o acumulador dele (ACCUM) tem so as vozes com eco.
	# Este microcodigo le o acumulador, soma o eco nele e devolve a vez. Funciona porque ACCUM fica no .bss do mixer, e a troca de microcodigo so
	# recarrega .text e .data: nada aqui pode ocupar os enderecos entre ACCUM_PRE e ACCUM_PAD. O eco corre na metade da taxa de saida.
#include <rsp_queue.inc>
	.set noreorder
	.set at

#define ACCUM        0x450			/* de rsp_mixer.S; aplica.sh confere */
#define P            0xC90			/* EcoPlano: daqui em diante e rascunho do mixer entre um canal e outro */
#define P_MEM        (P + 0x60)
#define P_V          (P + 0x70)
#define P_VOL        (P + 0x80)
#define P_ANT        (P + 0x90)
#define P_CUR        (P + 0x9C)
#define P_IIR        (P + 0xA0)
#define P_BYTES      0x130
#define ENT          0xDC0			/* entrada, esquerda e direita (depois, o eco pronto): 64 bytes cada */
#define TAP          0xE40
#define SAI          0xE80
#define ESC          0xEC0

	.data
	RSPQ_BeginOverlayHeader
		RSPQ_DefineCommand ECO, 8
	RSPQ_EndOverlayHeader
	RSPQ_EmptySavedState

	.text

	#define n      s8		/* amostras que faltam (na metade da taxa) */
	#define n1     s7		/* neste bloco */
	#define acc    s6
	#define lado   s5		/* 0 ou 1 */
	#define cur    s3
	#define pos    s2		/* tabela de posicoes deste lado */
	#define ent    s1
	#define volta  k0
	#define volta2 k1
	#define plano  a1

	# a0: amostras de saida desta rodada (multiplo de 8); a1: EcoPlano
	.func ECO
ECO:
	andi n, a0, 0xFFFF
	srl n, 1
	move s0, plano
	li s4, P
	jal DMAIn
	li t0, DMA_SIZE(P_BYTES, 1)
	li acc, ACCUM
	lw cur, P_CUR

ECO_Bloco:
	blez n, ECO_Fim
	li n1, 32
	bge n, n1, 1f
	nop
	move n1, n
1:
	# entrada: media de duas amostras de saida, separando os lados
	li t0, ENT
	move t1, acc
	move t2, n1
2:	lh t3, 0(t1)
	lh t4, 2(t1)
	lh t5, 4(t1)
	lh t6, 6(t1)
	add t3, t5
	add t4, t6
	sra t3, 1
	sra t4, 1
	sh t3, 0(t0)
	sh t4, 64(t0)
	addi t0, 2
	addi t2, -1
	bnez t2, 2b
	addi t1, 8

	li lado, 0
ECO_Lado:
	sll t0, lado, 4
	sll t1, lado, 5
	add t0, t1
	addi pos, t0, P
	sll t1, lado, 6
	addi ent, t1, ENT

	li a2, 0
	jal ECO_Filtro			# reflexao para o mesmo lado
	nop
	li a2, 1
	jal ECO_Filtro			# reflexao cruzada
	nop

	# quatro repeticoes somadas (pela metade, para nao estourar)
	li t0, SAI
	vxor $v00, $v00, $v00
	sqv $v00, 0x00,t0
	sqv $v00, 0x10,t0
	sqv $v00, 0x20,t0
	sqv $v00, 0x30,t0
	li a2, 2
ECO_Rep:
	sll t0, a2, 2
	add t0, pos
	jal ECO_Le
	lw t8, 0(t0)
	li t0, P_V
	add t1, a2, a2
	add t0, t1
	lsv $v01.e0, 0,t0
	li t0, TAP
	li t1, SAI
	li t2, 4
3:	lqv $v02, 0,t0
	lqv $v03, 0,t1
	vaddc $v04, $v00, $v00		# zera o vai-um
	vmulf $v02, $v02, $v01.e0
	vadd $v03, $v03, $v02
	sqv $v03, 0,t1
	addi t0, 16
	addi t2, -1
	bnez t2, 3b
	addi t1, 16
	addi a2, 1
	li t0, 6
	bne a2, t0, ECO_Rep
	nop

	# dois difusores. O primeiro recebe a soma pela metade e a dobra
	li a2, 6
ECO_Difusor:
	sll t0, a2, 2
	add t0, pos
	jal ECO_Le
	lw t8, 0(t0)
	li t0, P_V
	add t1, a2, a2
	add t0, t1
	lsv $v01.e0, 0,t0
	vxor $v00, $v00, $v00
	vsub $v01, $v00, $v01.e0	# lane 0: -a (nas outras tambem)
	lsv $v04.e0, 0,t0		# a
	li t3, 1
	li t0, 6
	bne a2, t0, 4f
	mtc2 t3, $v05.e0
	li t3, 2
	mtc2 t3, $v05.e0
4:	li t0, TAP
	li t1, SAI
	li t4, ESC
	li t2, 4
5:	lqv $v02, 0,t0			# d: saida da linha
	lqv $v03, 0,t1
	vmudh $v06, $v03, $v05.e0	# entrada (x2 no primeiro)
	vmacf $v06, $v02, $v01.e0	# - a*d
	vmudh $v07, $v02, $v08.e0	# d
	vmacf $v07, $v06, $v04.e0	# + a*w
	sqv $v06, 0,t4
	sqv $v07, 0,t1
	addi t0, 16
	addi t1, 16
	addi t2, -1
	bnez t2, 5b
	addi t4, 16
	addi t0, a2, 4
	sll t0, 2
	add t0, pos
	jal ECO_Grava
	lw t8, 0(t0)
	addi a2, 1
	li t0, 8
	bne a2, t0, ECO_Difusor
	nop

	# volume do eco; o resultado toma o lugar da entrada
	li t0, P_VOL
	add t0, lado
	add t0, lado
	lsv $v01.e0, 0,t0
	li t0, SAI
	li t2, 4
6:	lqv $v02, 0,t0
	vmulf $v02, $v02, $v01.e0
	addi t0, 16
	addi t2, -1
	sqv $v02, 0,ent
	bnez t2, 6b
	addi ent, 16

	addi lado, 1
	li t0, 2
	bne lado, t0, ECO_Lado
	nop

	# volta para a taxa de saida (ponto do meio entre duas amostras) e soma no acumulador, com limite
	li t0, ENT
	lh t3, P_ANT + 8
	lh t4, P_ANT + 10
	move t2, n1
7:	li t1, ESC			# quatro amostras do eco viram oito de saida: dois vetores
	li t9, 4
8:	lh t5, 0(t0)
	lh t6, 64(t0)
	add t3, t5
	add t4, t6
	sra t3, 1
	sra t4, 1
	sh t3, 0(t1)
	sh t4, 2(t1)
	sh t5, 4(t1)
	sh t6, 6(t1)
	move t3, t5
	move t4, t6
	addi t0, 2
	addi t9, -1
	bnez t9, 8b
	addi t1, 8
	li t1, ESC
	lqv $v01, 0x00,t1
	lqv $v02, 0x10,t1
	lqv $v03, 0x00,acc
	lqv $v04, 0x10,acc
	vaddc $v05, $v00, $v00		# zera o vai-um
	vadd $v03, $v03, $v01
	vadd $v04, $v04, $v02
	addi t2, -4
	sqv $v03, 0x00,acc
	sqv $v04, 0x10,acc
	bgtz t2, 7b
	addi acc, 32
	sh t3, P_ANT + 8
	sh t4, P_ANT + 10

	add t0, n1, n1
	add cur, t0
	lw t1, P_MEM + 4
	blt cur, t1, 9f
	nop
	sub cur, t1
9:	j ECO_Bloco
	sub n, n1

ECO_Fim:
	sw cur, P_CUR
	addi s0, plano, 0x90
	li s4, P_ANT
	jal DMAOut
	li t0, DMA_SIZE(16, 1)
	j RSPQ_Loop
	nop
	.endfunc

	# a2 = 0 ou 1: le a linha, soma a entrada, passa pelo filtro y = b*y1 + a*x e grava
	.func ECO_Filtro
ECO_Filtro:
	move volta2, ra
	sll t0, a2, 2
	add t0, pos
	jal ECO_Le
	lw t8, 0(t0)
	li t0, P_V
	lqv $v01, 0,t0			# e0 entrada, e1 parede
	li t0, P_IIR
	lqv $v20, 0x00,t0
	lqv $v21, 0x10,t0
	lqv $v22, 0x20,t0
	lqv $v23, 0x30,t0
	lqv $v24, 0x40,t0
	lqv $v25, 0x50,t0
	lqv $v26, 0x60,t0
	lqv $v27, 0x70,t0
	lqv $v28, 0x80,t0
	li t3, 1
	mtc2 t3, $v08.e0
	sll t4, lado, 2
	add t4, a2
	add t4, a2			# deslocamento de ant[lado*2 + a2]
	lh t5, P_ANT(t4)
	mtc2 t5, $v03.e7
	li t0, TAP
	move t1, ent
	li t2, ESC
	move t6, n1
1:	lqv $v04, 0,t1
	lqv $v05, 0,t0
	vmulf $v04, $v04, $v01.e0
	vmacf $v04, $v05, $v01.e1
	addi t0, 16
	addi t1, 16
	vmulf $v06, $v28, $v03.e7
	vmacf $v06, $v20, $v04.e0
	vmacf $v06, $v21, $v04.e1
	vmacf $v06, $v22, $v04.e2
	vmacf $v06, $v23, $v04.e3
	vmacf $v06, $v24, $v04.e4
	vmacf $v06, $v25, $v04.e5
	vmacf $v06, $v26, $v04.e6
	vmacf $v03, $v27, $v04.e7
	addi t6, -8
	sqv $v03, 0,t2
	bgtz t6, 1b
	addi t2, 16
	add t0, n1, n1			# a ultima saida valida alimenta o bloco seguinte
	lh t5, ESC - 2(t0)
	sh t5, P_ANT(t4)
	addi t0, a2, 8
	sll t0, 2
	add t0, pos
	jal ECO_Grava
	lw t8, 0(t0)
	jr volta2
	nop
	.endfunc

	# t8: posicao em bytes. Le n1 amostras para TAP, ou grava as de ESC; se passar do fim da memoria, em dois pedacos
	.func ECO_Le
ECO_Le:
	li s4, TAP
	b ECO_Dma
	li a3, DMA_IN
ECO_Grava:
	li s4, ESC
	li a3, DMA_OUT
ECO_Dma:
	move volta, ra
	lw t9, P_MEM + 4
	add t8, cur
	blt t8, t9, 1f
	nop
	sub t8, t9
1:	lw s0, P_MEM
	add t4, n1, n1			# bytes
	sub t5, t9, t8			# ate o fim
	add s0, t8
	bge t5, t4, 2f
	move t6, t4
	move t6, t5
2:	addi t0, t6, -1
	jal DMAExec
	move t2, a3
	sub t4, t6
	blez t4, 3f
	add s4, t6
	lw s0, P_MEM
	addi t0, t4, -1
	jal DMAExec
	move t2, a3
3:	jr volta
	nop
	.endfunc

