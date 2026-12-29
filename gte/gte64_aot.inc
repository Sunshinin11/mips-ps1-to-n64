/* PONTE n: gte64_p_n, chamada pelo codigo do jogo com "or $1,$31,$0; jal gte64_p_n; nop". Nenhum registrador muda, nem $ra (por isso ele vem em $at).
 * A conta usa uma pilha propria: a do jogo pode estar no scratchpad, sem espaco sobrando. */
	.set noreorder
	.set noat
	.set nomacro
.macro PONTE n
	.section .text.gte64_p_\n,"ax",@progbits
	.align 2
	.globl gte64_p_\n
gte64_p_\n:
	sw    $29, %gp_rel(gte64_salva)($28)
	sw    $31, %gp_rel(gte64_salva+4)($28)
	sw    $1, %gp_rel(gte64_salva+8)($28)
	lw    $1, %gp_rel(gte64_salva+28)($28)        /* o $sp muda de uma vez: uma interrupcao entre as duas metades gravaria num endereco qualquer */
	jal   gte64_f_\n
	or    $29, $1, $0
	lw    $1, %gp_rel(gte64_salva+4)($28)
	lw    $31, %gp_rel(gte64_salva+8)($28)
	jr    $1
	lw    $29, %gp_rel(gte64_salva)($28)
.endm
	PONTE mtc28
	PONTE mfc28
	PONTE mtc30
	PONTE ctc31
