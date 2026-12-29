	# rsp_viva64: abre as amostras do PS1 (ADPCM do SPU) no RSP, com as mesmas contas do som64.c, bit a bit. Nada e comprimido de novo.
	# Entrega 28 amostras de 16 bits por bloco direto na fila do canal; quem mistura continua sendo o mixer do SDK.
#include <rsp_queue.inc>
	.set noreorder
	.set at

	.data
	RSPQ_BeginOverlayHeader
		RSPQ_DefineCommand VIVA_Abre, 16
	RSPQ_EndOverlayHeader
	RSPQ_EmptySavedState
	.align 2
VIVA_FILTROS:	.long VIVA_F0, VIVA_F1, VIVA_F2, VIVA_F3, VIVA_F4, VIVA_F4, VIVA_F4, VIVA_F4
	.long VIVA_F4, VIVA_F4, VIVA_F4, VIVA_F4, VIVA_F4, VIVA_F4, VIVA_F4, VIVA_F4

	.bss
	.align 3
VIVA_ENT:	.ds.b 64			/* ate 4 blocos de 16 bytes */
VIVA_EST:	.ds.b 8				/* as duas ultimas amostras */
VIVA_SAI:	.ds.b 224

	.text
	#define h1     s1
	#define h2     s2
	#define ent    s3
	#define sai    s5
	#define blocos s6
	#define desl   s7
	#define cont   s8
	#define k8000  k0
	#define alto   k1
	#define byte   t6

	/* uma amostra: t3 = o que veio, t4 = a previsao vezes 64 */
	.macro FECHA pos
	addi t4, 32
	sra t4, 6
	add t3, t4
	add t5, t3, k8000
	srl t5, 16
	beqz t5, 1f
	move h2, h1
	sra t5, t3, 31			/* passou de 16 bits: para no limite */
	xori t3, t5, 0x7FFF
1:	move h1, t3
	sh t3, \pos(sai)
	.endm
	.macro PREV f
	.if \f == 0
	li t4, 0
	.elseif \f == 1			/* 60 h1 */
	sll t4, h1, 6
	sll t5, h1, 2
	sub t4, t5
	.elseif \f == 2			/* 115 h1 - 52 h2 */
	sll t4, h1, 7
	sll t5, h1, 3
	sub t4, t5
	sll t5, h1, 2
	sub t4, t5
	sub t4, h1
	sll t5, h2, 5
	sub t4, t5
	sll t5, h2, 4
	sub t4, t5
	sll t5, h2, 2
	sub t4, t5
	.elseif \f == 3			/* 98 h1 - 55 h2 */
	sll t4, h1, 6
	sll t5, h1, 5
	add t4, t5
	sll t5, h1, 1
	add t4, t5
	sll t5, h2, 6
	sub t4, t5
	sll t5, h2, 3
	add t4, t5
	add t4, h2
	.else				/* 122 h1 - 60 h2 */
	sll t4, h1, 7
	sll t5, h1, 2
	sub t4, t5
	sll t5, h1, 1
	sub t4, t5
	sll t5, h2, 6
	sub t4, t5
	sll t5, h2, 2
	add t4, t5
	.endif
	.endm
	.macro LACO f
VIVA_F\f:
	lbu byte, 0(ent)
	addi ent, 1
	sll t3, byte, 28
	srav t3, t3, desl
	PREV \f
	FECHA 0
	sll t3, byte, 24
	and t3, alto
	srav t3, t3, desl
	PREV \f
	FECHA 2
	addi cont, -1
	bgtz cont, VIVA_F\f
	addi sai, 4
	j VIVA_Proximo
	nop
	.endm

	# a0: blocos (1 a 4), bit 8 = voz nova; a1: blocos do PS1; a2: para onde; a3: estado da voz (8 bytes)
	.func VIVA_Abre
VIVA_Abre:
	andi blocos, a0, 7
	andi t3, a0, 0x100
	li h1, 0
	bnez t3, 2f
	li h2, 0
	move s0, a3
	li s4, %lo(VIVA_EST)
	jal DMAIn
	li t0, DMA_SIZE(8, 1)
	lh h1, %lo(VIVA_EST) + 0
	lh h2, %lo(VIVA_EST) + 2
2:	move s0, a1
	li s4, %lo(VIVA_ENT)
	sll t0, blocos, 4
	jal DMAIn
	addi t0, -1
	li k8000, 0x8000
	lui alto, 0xF000
	li ent, %lo(VIVA_ENT)
	li sai, %lo(VIVA_SAI)
VIVA_Bloco:
	lbu t0, 0(ent)
	andi desl, t0, 15
	li t1, 12
	ble desl, t1, 3f
	srl t0, 4
	li desl, 9
3:	addi desl, 16
	sll t0, 2
	lw t0, %lo(VIVA_FILTROS)(t0)
	addi ent, 2
	jr t0
	li cont, 14
	LACO 0
	LACO 1
	LACO 2
	LACO 3
	LACO 4
VIVA_Proximo:
	addi blocos, -1
	bgtz blocos, VIVA_Bloco
	nop
	sh h1, %lo(VIVA_EST) + 0
	sh h2, %lo(VIVA_EST) + 2
	move s0, a2
	li s4, %lo(VIVA_SAI)
	li t0, %lo(VIVA_SAI) + 1
	jal DMAOutAsync
	sub t0, sai, t0
	move s0, a3
	li s4, %lo(VIVA_EST)
	jal DMAOut
	li t0, DMA_SIZE(8, 1)
	jal DMAWaitIdle
	nop
	j RSPQ_Loop
	nop
	.endfunc
