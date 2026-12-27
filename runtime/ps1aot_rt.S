/* Passagem entre o codigo do jogo em assembly (ps1aot.py) e o C nativo.
 *
 * O assembly usa os registradores e a pilha do jogo; o C usa a pilha do N64 (ps1aot_host_sp guarda o topo livre dela
 * enquanto o assembly roda). $gp nunca muda: as interrupcoes da libdragon dependem dele. $t8/$t9 estao mortos nas
 * chamadas (convencao do compilador do PS1) e servem de rascunho. */
#define GPR(n) (4*(n))
#define CPU_PC 128

	.set noreorder
	.set noat
	.set nomacro
	.section .bss.ps1aot_host_sp
	.align 2
	.globl ps1aot_host_sp
ps1aot_host_sp: .space 4

	.section .text.ps1aot_rt,"ax",@progbits
	.align 5

/* Funcao nativa em C: $at = void f(Ps1Cpu *cpu). Argumentos em a0-a3 e na pilha do jogo; retorno em v0/v1. */
	.globl ps1aot_thunk_native
ps1aot_thunk_native:
	lui   $25, %hi(ps1aot_cpu)
	addiu $25, $25, %lo(ps1aot_cpu)
	sw    $2, GPR(2)($25)          /* quem nao devolve nada deixa v0/v1 como estavam */
	sw    $3, GPR(3)($25)
	sw    $4, GPR(4)($25)
	sw    $5, GPR(5)($25)
	sw    $6, GPR(6)($25)
	sw    $7, GPR(7)($25)
	sw    $29, GPR(29)($25)
	lui   $24, %hi(ps1aot_host_sp)
	lw    $24, %lo(ps1aot_host_sp)($24)
	addiu $24, $24, -64
	sw    $31, 44($24)
	sw    $29, 40($24)
	or    $29, $24, $0
	jalr  $31, $1
	or    $4, $25, $0
	lui   $25, %hi(ps1aot_cpu)
	addiu $25, $25, %lo(ps1aot_cpu)
	lw    $2, GPR(2)($25)
	lw    $3, GPR(3)($25)
	lw    $31, 44($29)
	jr    $31
	lw    $29, 40($29)

/* Funcao em C que precisa de todos os registradores do jogo ("full_state"): $at = void f(Ps1Cpu *cpu). */
	.globl ps1aot_thunk_c
ps1aot_thunk_c:
	lui   $25, %hi(ps1aot_cpu)
	addiu $25, $25, %lo(ps1aot_cpu)
	sw    $2, GPR(2)($25)
	sw    $3, GPR(3)($25)
	sw    $4, GPR(4)($25)
	sw    $5, GPR(5)($25)
	sw    $6, GPR(6)($25)
	sw    $7, GPR(7)($25)
	sw    $8, GPR(8)($25)
	sw    $9, GPR(9)($25)
	sw    $10, GPR(10)($25)
	sw    $11, GPR(11)($25)
	sw    $12, GPR(12)($25)
	sw    $13, GPR(13)($25)
	sw    $14, GPR(14)($25)
	sw    $15, GPR(15)($25)
	sw    $16, GPR(16)($25)
	sw    $17, GPR(17)($25)
	sw    $18, GPR(18)($25)
	sw    $19, GPR(19)($25)
	sw    $20, GPR(20)($25)
	sw    $21, GPR(21)($25)
	sw    $22, GPR(22)($25)
	sw    $23, GPR(23)($25)
	sw    $29, GPR(29)($25)
	sw    $30, GPR(30)($25)
	lui   $24, 0xDEAD
	ori   $24, $24, 0xBEEF
	sw    $24, GPR(31)($25)
	lui   $24, %hi(ps1aot_host_sp)
	lw    $24, %lo(ps1aot_host_sp)($24)
	addiu $24, $24, -64
	sw    $31, 44($24)
	sw    $29, 40($24)
	or    $29, $24, $0
	jalr  $31, $1
	or    $4, $25, $0
	lui   $25, %hi(ps1aot_cpu)
	addiu $25, $25, %lo(ps1aot_cpu)
	lw    $2, GPR(2)($25)
	lw    $3, GPR(3)($25)
	lw    $4, GPR(4)($25)
	lw    $5, GPR(5)($25)
	lw    $6, GPR(6)($25)
	lw    $7, GPR(7)($25)
	lw    $8, GPR(8)($25)
	lw    $9, GPR(9)($25)
	lw    $10, GPR(10)($25)
	lw    $11, GPR(11)($25)
	lw    $12, GPR(12)($25)
	lw    $13, GPR(13)($25)
	lw    $14, GPR(14)($25)
	lw    $15, GPR(15)($25)
	lw    $31, 44($29)
	jr    $31
	lw    $29, 40($29)

/* void ps1aot_asm_call(Ps1Cpu *cpu, const void *code): C -> assembly do jogo. Ao voltar, cpu->pc = cpu->gpr[31]. */
	.globl ps1aot_asm_call
ps1aot_asm_call:
	addiu $29, $29, -96
	sd    $16, 16($29)
	sd    $17, 24($29)
	sd    $18, 32($29)
	sd    $19, 40($29)
	sd    $20, 48($29)
	sd    $21, 56($29)
	sd    $22, 64($29)
	sd    $23, 72($29)
	sd    $30, 80($29)
	sw    $31, 88($29)
	lui   $24, %hi(ps1aot_host_sp)
	lw    $2, %lo(ps1aot_host_sp)($24)
	sw    $2, 92($29)
	sw    $29, %lo(ps1aot_host_sp)($24)
	or    $1, $5, $0
	or    $25, $4, $0
	lw    $2, GPR(2)($25)
	lw    $3, GPR(3)($25)
	lw    $4, GPR(4)($25)
	lw    $5, GPR(5)($25)
	lw    $6, GPR(6)($25)
	lw    $7, GPR(7)($25)
	lw    $8, GPR(8)($25)
	lw    $9, GPR(9)($25)
	lw    $10, GPR(10)($25)
	lw    $11, GPR(11)($25)
	lw    $12, GPR(12)($25)
	lw    $13, GPR(13)($25)
	lw    $14, GPR(14)($25)
	lw    $15, GPR(15)($25)
	lw    $16, GPR(16)($25)
	lw    $17, GPR(17)($25)
	lw    $18, GPR(18)($25)
	lw    $19, GPR(19)($25)
	lw    $20, GPR(20)($25)
	lw    $21, GPR(21)($25)
	lw    $22, GPR(22)($25)
	lw    $23, GPR(23)($25)
	lw    $30, GPR(30)($25)
	/* o $ra do C que chamou volta em cpu->pc; as chamadas aninhadas usam o mesmo Ps1Cpu */
	lw    $24, GPR(31)($25)
	sw    $24, 12($29)
	jalr  $31, $1
	lw    $29, GPR(29)($25)
	lui   $25, %hi(ps1aot_cpu)
	addiu $25, $25, %lo(ps1aot_cpu)
	sw    $2, GPR(2)($25)
	sw    $3, GPR(3)($25)
	sw    $4, GPR(4)($25)
	sw    $5, GPR(5)($25)
	sw    $6, GPR(6)($25)
	sw    $7, GPR(7)($25)
	sw    $8, GPR(8)($25)
	sw    $9, GPR(9)($25)
	sw    $10, GPR(10)($25)
	sw    $11, GPR(11)($25)
	sw    $12, GPR(12)($25)
	sw    $13, GPR(13)($25)
	sw    $14, GPR(14)($25)
	sw    $15, GPR(15)($25)
	sw    $16, GPR(16)($25)
	sw    $17, GPR(17)($25)
	sw    $18, GPR(18)($25)
	sw    $19, GPR(19)($25)
	sw    $20, GPR(20)($25)
	sw    $21, GPR(21)($25)
	sw    $22, GPR(22)($25)
	sw    $23, GPR(23)($25)
	sw    $29, GPR(29)($25)
	sw    $30, GPR(30)($25)
	lui   $24, %hi(ps1aot_host_sp)
	lw    $29, %lo(ps1aot_host_sp)($24)
	lw    $2, 92($29)
	sw    $2, %lo(ps1aot_host_sp)($24)
	lw    $2, 12($29)
	sw    $2, GPR(31)($25)
	sw    $2, CPU_PC($25)
	ld    $16, 16($29)
	ld    $17, 24($29)
	ld    $18, 32($29)
	ld    $19, 40($29)
	ld    $20, 48($29)
	ld    $21, 56($29)
	ld    $22, 64($29)
	ld    $23, 72($29)
	ld    $30, 80($29)
	lw    $31, 88($29)
	jr    $31
	addiu $29, $29, 96

/* SetSp do jogo: a pilha no scratchpad so existia porque ele era a memoria rapida do PS1; pedidos para la sao ignorados. */
	.globl ps1aot_setsp
ps1aot_setsp:
	or    $2, $29, $0
	bgez  $4, 1f
	nop
	or    $29, $4, $0
1:	jr    $31
	nop
