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
	.globl ps1aot_rt_fim
ps1aot_rt_fim:

/* ---- laco de espera: o jogo esta parado lendo a memoria ate um aviso mudar alguma coisa. Guarda todos os registradores e chama ps1aot_gira.
 * O $ra do jogo chega em ps1aot_giro_ra, porque a chamada em si gasta o $ra. */
	.section .bss.ps1aot_giro_ra
	.align 2
	.globl ps1aot_giro_ra
ps1aot_giro_ra: .space 4
	.section .text.ps1aot_giro,"ax",@progbits
	.align 2
	.globl ps1aot_giro
ps1aot_giro:
	lui   $1, %hi(ps1aot_host_sp)
	lw    $1, %lo(ps1aot_host_sp)($1)
	addiu $1, $1, -160
	sw    $29, 24($1)
	or    $29, $1, $0
	sw    $31, 28($29)
	lui   $1, %hi(ps1aot_giro_ra)
	lw    $1, %lo(ps1aot_giro_ra)($1)
	sw    $1, 32($29)
	sw    $2, 40($29)
	sw    $3, 44($29)
	sw    $4, 48($29)
	sw    $5, 52($29)
	sw    $6, 56($29)
	sw    $7, 60($29)
	sw    $8, 64($29)
	sw    $9, 68($29)
	sw    $10, 72($29)
	sw    $11, 76($29)
	sw    $12, 80($29)
	sw    $13, 84($29)
	sw    $14, 88($29)
	sw    $15, 92($29)
	sw    $24, 96($29)
	sw    $25, 100($29)
	mflo  $2
	mfhi  $3
	sw    $2, 104($29)
	sw    $3, 108($29)
	lui   $4, %hi(ps1aot_cpu)
	addiu $4, $4, %lo(ps1aot_cpu)
	lw    $5, 24($29)
	jal   ps1aot_gira
	sw    $5, GPR(29)($4)
	lw    $2, 104($29)
	lw    $3, 108($29)
	mtlo  $2
	mthi  $3
	lw    $1, 32($29)
	lui   $2, %hi(ps1aot_giro_ra)
	sw    $1, %lo(ps1aot_giro_ra)($2)
	lw    $2, 40($29)
	lw    $3, 44($29)
	lw    $4, 48($29)
	lw    $5, 52($29)
	lw    $6, 56($29)
	lw    $7, 60($29)
	lw    $8, 64($29)
	lw    $9, 68($29)
	lw    $10, 72($29)
	lw    $11, 76($29)
	lw    $12, 80($29)
	lw    $13, 84($29)
	lw    $14, 88($29)
	lw    $15, 92($29)
	lw    $24, 96($29)
	lw    $25, 100($29)
	lw    $31, 28($29)
	jr    $31
	lw    $29, 24($29)
	.globl ps1aot_giro_fim
ps1aot_giro_fim:

/* ---- setjmp e longjmp da BIOS, chamados direto pelo codigo do jogo: ra, sp, fp, s0-s7, gp */
	.section .text.ps1aot_a_setjmp,"ax",@progbits
	.globl ps1aot_a_setjmp
ps1aot_a_setjmp:
	sw    $31, 0($4)
	sw    $29, 4($4)
	sw    $30, 8($4)
	sw    $16, 12($4)
	sw    $17, 16($4)
	sw    $18, 20($4)
	sw    $19, 24($4)
	sw    $20, 28($4)
	sw    $21, 32($4)
	sw    $22, 36($4)
	sw    $23, 40($4)
	jr    $31
	or    $2, $0, $0
	.globl ps1aot_a_longjmp
ps1aot_a_longjmp:
	lw    $31, 0($4)
	lw    $29, 4($4)
	lw    $30, 8($4)
	lw    $16, 12($4)
	lw    $17, 16($4)
	lw    $18, 20($4)
	lw    $19, 24($4)
	lw    $20, 28($4)
	lw    $21, 32($4)
	lw    $22, 36($4)
	lw    $23, 40($4)
	jr    $31
	or    $2, $5, $0

/* ---- interrupcoes com pilha propria. A do SDK guarda perto de 600 bytes na pilha em uso, e a do jogo pode ser de poucos bytes ou estar no
 * scratchpad. Se a interrupcao pegou o jogo ($sp abaixo do programa do N64), ela roda em ps1aot_pilha_int e volta por ps1aot_int_volta, que
 * devolve o $sp. Se outra interrupcao cair dentro da volta, a volta recomeca. */
	.section .bss.ps1aot_pilha_int
	.align 4
ps1aot_pilha_int: .space 16384
ps1aot_pilha_int_fim: .space 64
	.globl ps1aot_int_g
ps1aot_int_g: .space 8
	.globl ps1aot_tarde
ps1aot_tarde: .space 4
	.section .text.ps1aot_int,"ax",@progbits
	.align 5
	.globl ps1aot_int
ps1aot_int:
	.set noreorder
	mfc0  $26, $13                 /* Cause: interrupcao, ou acesso a um registrador do PS1 (pagina 1F801000, que nao existe no TLB) */
	andi  $26, $26, 0x7C
	addiu $27, $26, -8
	sltiu $27, $27, 8
	bnez  $27, 3f
	nop
	bnez  $26, 1f
	mfc0  $26, $14                 /* EPC */
	lui   $27, %hi(ps1aot_int_volta)
	addiu $27, $27, %lo(ps1aot_int_volta)
	subu  $27, $26, $27
	sltiu $27, $27, ps1aot_int_volta_fim - ps1aot_int_volta
	bnez  $27, 2f
	lui   $27, 0x8020
	sltu  $27, $29, $27
	beqz  $27, 1f
	lui   $27, %hi(ps1aot_int_g)
	sw    $29, %lo(ps1aot_int_g)($27)
	sw    $26, %lo(ps1aot_int_g+4)($27)
2:	lui   $26, %hi(ps1aot_int_volta)
	addiu $26, $26, %lo(ps1aot_int_volta)
	mtc0  $26, $14
	lui   $29, %hi(ps1aot_pilha_int_fim)
	j     inthandler
	addiu $29, $29, %lo(ps1aot_pilha_int_fim)
1:	j     inthandler
	nop
3:	mfc0  $26, $8                  /* BadVAddr */
	srl   $27, $26, 21             /* RAM do jogo com erro de endereco: base abaixo de 80000000 mais o deslocamento passou dela. No PS1 a conta e de 32 bits; o N64 faz em 64 */
	xori  $27, $27, 0x400
	beqz  $27, 4f
	lui   $27, %hi(ps1aot_io_g)
	srl   $26, $26, 12
	lui   $27, 0x0001
	ori   $27, $27, 0xF801
	bne   $26, $27, 1b
	lui   $27, %hi(ps1aot_io_g)
4:	mfc0  $26, $14
	sw    $26, %lo(ps1aot_io_g)($27)
	mfc0  $26, $13
	sw    $26, %lo(ps1aot_io_g+4)($27)
	sw    $1, %lo(ps1aot_io_g+8)($27)
	lui   $26, %hi(ps1aot_io)
	addiu $26, $26, %lo(ps1aot_io)
	mtc0  $26, $14
	nop
	nop
	eret
	.align 5
	.globl ps1aot_int_volta
ps1aot_int_volta:
	lui   $26, %hi(ps1aot_tarde)
	lw    $26, %lo(ps1aot_tarde)($26)
	bnez  $26, 5f
	lui   $26, %hi(ps1aot_int_g)
	lw    $29, %lo(ps1aot_int_g)($26)
	lw    $26, %lo(ps1aot_int_g+4)($26)
	jr    $26
	nop
/* A tela virou enquanto o jogo fazia a conta dele, e ps1aot_tarde pede os avisos agora, como a interrupcao do PS1. Ate ps1aot_int_volta_fim so $k0 e $sp mudam:
 * outra interrupcao aqui recomeca do alto, com tudo o que e do jogo ainda no lugar. Depois a pilha ja e a do N64, e a interrupcao e comum. */
5:	lui   $26, %hi(ps1aot_host_sp)
	lw    $29, %lo(ps1aot_host_sp)($26)
	addiu $29, $29, -352
	sw    $1, 36($29)
	sw    $2, 40($29)
	sw    $3, 44($29)
	sw    $4, 48($29)
	sw    $5, 52($29)
	sw    $6, 56($29)
	sw    $7, 60($29)
	sw    $8, 64($29)
	sw    $9, 68($29)
	sw    $10, 72($29)
	sw    $11, 76($29)
	sw    $12, 80($29)
	sw    $13, 84($29)
	sw    $14, 88($29)
	sw    $15, 92($29)
	sw    $16, 96($29)
	sw    $17, 100($29)
	sw    $18, 104($29)
	sw    $19, 108($29)
	sw    $20, 112($29)
	sw    $21, 116($29)
	sw    $22, 120($29)
	sw    $23, 124($29)
	sw    $24, 128($29)
	sw    $25, 132($29)
	sw    $30, 152($29)
	sw    $31, 156($29)
	lui   $26, %hi(ps1aot_int_g)
	lw    $26, %lo(ps1aot_int_g)($26)
	sw    $26, 24($29)
	lui   $26, %hi(ps1aot_int_g)
	lw    $26, %lo(ps1aot_int_g+4)($26)
	sw    $26, 28($29)
	lui   $26, %hi(ps1aot_tarde)
	sw    $0, %lo(ps1aot_tarde)($26)
	.globl ps1aot_int_volta_fim
ps1aot_int_volta_fim:
	mflo  $2
	mfhi  $3
	sw    $2, 164($29)
	sw    $3, 168($29)
	swc1  $f0, 172($29)
	swc1  $f1, 176($29)
	swc1  $f2, 180($29)
	lui   $4, %hi(ps1aot_cpu)
	addiu $4, $4, %lo(ps1aot_cpu)
	lw    $5, 24($29)
	sw    $5, GPR(29)($4)
	jal   ps1aot_aviso
	addiu $4, $29, 192             /* 160 bytes de rascunho */
	lwc1  $f0, 172($29)
	lwc1  $f1, 176($29)
	lwc1  $f2, 180($29)
	lw    $2, 164($29)
	lw    $3, 168($29)
	mtlo  $2
	mthi  $3
	lui   $4, %hi(ps1aot_int_g)    /* $sp e lugar do jogo voltam para onde a saida comum os procura */
	lw    $2, 24($29)
	lw    $3, 28($29)
	sw    $2, %lo(ps1aot_int_g)($4)
	sw    $3, %lo(ps1aot_int_g+4)($4)
	lw    $1, 36($29)
	lw    $2, 40($29)
	lw    $3, 44($29)
	lw    $4, 48($29)
	lw    $5, 52($29)
	lw    $6, 56($29)
	lw    $7, 60($29)
	lw    $8, 64($29)
	lw    $9, 68($29)
	lw    $10, 72($29)
	lw    $11, 76($29)
	lw    $12, 80($29)
	lw    $13, 84($29)
	lw    $14, 88($29)
	lw    $15, 92($29)
	lw    $16, 96($29)
	lw    $17, 100($29)
	lw    $18, 104($29)
	lw    $19, 108($29)
	lw    $20, 112($29)
	lw    $21, 116($29)
	lw    $22, 120($29)
	lw    $23, 124($29)
	lw    $24, 128($29)
	lw    $25, 132($29)
	lw    $30, 152($29)
	lw    $31, 156($29)
	j     ps1aot_int_volta
	nop

/* ---- acesso direto a um registrador do PS1: a excecao so anota onde foi e volta para ca, ja fora dela, com todos os registradores do jogo.
 * ps1aot_aparelho faz a leitura ou a escrita e diz onde o jogo continua. $at esta livre depois de um acesso a memoria. */
	.section .bss.ps1aot_io_g
	.align 3
ps1aot_io_g: .space 16
	.section .text.ps1aot_io,"ax",@progbits
	.align 2
	.globl ps1aot_io
ps1aot_io:
	lui   $1, %hi(ps1aot_host_sp)
	lw    $1, %lo(ps1aot_host_sp)($1)
	addiu $1, $1, -192
	sw    $0, 32($1)
	sw    $0, 36($1)
	sw    $2, 40($1)
	sw    $3, 44($1)
	sw    $4, 48($1)
	sw    $5, 52($1)
	sw    $6, 56($1)
	sw    $7, 60($1)
	sw    $8, 64($1)
	sw    $9, 68($1)
	sw    $10, 72($1)
	sw    $11, 76($1)
	sw    $12, 80($1)
	sw    $13, 84($1)
	sw    $14, 88($1)
	sw    $15, 92($1)
	sw    $16, 96($1)
	sw    $17, 100($1)
	sw    $18, 104($1)
	sw    $19, 108($1)
	sw    $20, 112($1)
	sw    $21, 116($1)
	sw    $22, 120($1)
	sw    $23, 124($1)
	sw    $24, 128($1)
	sw    $25, 132($1)
	sw    $26, 136($1)
	sw    $27, 140($1)
	sw    $30, 152($1)
	sw    $31, 156($1)
	sw    $29, 148($1)
	or    $29, $1, $0
	mflo  $8
	mfhi  $9
	sw    $8, 160($29)
	sw    $9, 164($29)
	lui   $6, %hi(ps1aot_io_g)
	lw    $5, %lo(ps1aot_io_g)($6)
	lw    $7, %lo(ps1aot_io_g+8)($6)
	sw    $7, 36($29)
	lw    $6, %lo(ps1aot_io_g+4)($6)
	jal   ps1aot_aparelho
	addiu $4, $29, 32
	sw    $2, 28($29)
	lw    $8, 160($29)
	lw    $9, 164($29)
	mtlo  $8
	mthi  $9
	lw    $2, 40($29)
	lw    $3, 44($29)
	lw    $4, 48($29)
	lw    $5, 52($29)
	lw    $6, 56($29)
	lw    $7, 60($29)
	lw    $8, 64($29)
	lw    $9, 68($29)
	lw    $10, 72($29)
	lw    $11, 76($29)
	lw    $12, 80($29)
	lw    $13, 84($29)
	lw    $14, 88($29)
	lw    $15, 92($29)
	lw    $16, 96($29)
	lw    $17, 100($29)
	lw    $18, 104($29)
	lw    $19, 108($29)
	lw    $20, 112($29)
	lw    $21, 116($29)
	lw    $22, 120($29)
	lw    $23, 124($29)
	lw    $24, 128($29)
	lw    $25, 132($29)
	lw    $26, 136($29)
	lw    $27, 140($29)
	lw    $30, 152($29)
	lw    $31, 156($29)
	lw    $1, 28($29)
	jr    $1
	lw    $29, 148($29)
	.globl ps1aot_io_fim
ps1aot_io_fim:
