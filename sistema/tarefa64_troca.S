/* tarefa64_troca(void **guarda, void *vai): guarda o que o C espera encontrar igual na volta (s0-s7, fp, ra, f20-f31), e troca de pilha.
 * Serve para a ABI da libdragon (o64, registradores de 64 bits) e para o MIPS de 32 bits comum, onde os testes rodam. $gp nao muda. */
	.set noreorder
	.set noat
	.text
#if defined(N64) || defined(__mips64)
#define G sd
#define P ld
	.set mips3
	.set hardfloat
#define TAM 192
#else
#define G sw
#define P lw
#define TAM 192
#endif
#define TODOS(op) op $16,16($29); op $17,24($29); op $18,32($29); op $19,40($29); op $20,48($29); op $21,56($29); op $22,64($29); op $23,72($29); op $30,80($29); op $31,88($29)
#if defined(N64) || defined(__mips64)
#define FLOATS(op) op $f20,96($29); op $f21,104($29); op $f22,112($29); op $f23,120($29); op $f24,128($29); op $f25,136($29); op $f26,144($29); op $f27,152($29); op $f28,160($29); op $f29,168($29); op $f30,176($29); op $f31,184($29)
#define GUARDA_F FLOATS(sdc1)
#define PEGA_F FLOATS(ldc1)
#else
#define FLOATS(op) op $f20,96($29); op $f22,104($29); op $f24,112($29); op $f26,120($29); op $f28,128($29); op $f30,136($29)
#define GUARDA_F FLOATS(sdc1)
#define PEGA_F FLOATS(ldc1)
#endif
	.globl tarefa64_troca
	.type tarefa64_troca, @function
	.ent tarefa64_troca
tarefa64_troca:
	addiu $29, $29, -TAM
	TODOS(G)
	GUARDA_F
	sw    $29, 0($4)
	or    $29, $5, $0
	TODOS(P)
	PEGA_F
	jr    $31
	addiu $29, $29, TAM
	.end tarefa64_troca

/* void *tarefa64_prepara(void *topo): pilha nova que, na primeira troca, comeca em tarefa64_entra */
	.globl tarefa64_prepara
	.type tarefa64_prepara, @function
	.ent tarefa64_prepara
tarefa64_prepara:
	addiu $2, $4, -(TAM + 32)
	or    $3, $2, $0
	addiu $5, $2, TAM
1:	sw    $0, 0($3)
	addiu $3, $3, 4
	bne   $3, $5, 1b
	nop
	lui   $6, %hi(tarefa64_entra)
	addiu $6, $6, %lo(tarefa64_entra)
	jr    $31
	G     $6, 88($2)
	.end tarefa64_prepara
