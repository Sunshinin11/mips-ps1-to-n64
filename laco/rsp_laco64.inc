# gerado por laco.py a partir de rsp_laco64.inc; contem codigo do jogo: nao publicar
#include <rsp_queue.inc>

    .set noreorder
    .set noat

    .data
    RSPQ_BeginOverlayHeader
@COMANDOS@
    RSPQ_EndOverlayHeader
    RSPQ_EmptySavedState

    .data
    .align 4
LC_K:     .half 1, 16, 0x4000, 0x1000, 4095, 8, 0, 0
LC_MASC:  .half 0xFFFF, 0, 0, 0, 0xFFFF, 0, 0, 0       # so a primeira de cada quatro
    .align 2
@FICHAS@

    .bss
    .align 4
LC_GTE:   .ds.b 256                 # a area gte64, igual a da CPU
LC_REG:   .ds.b 128                 # registradores: entram e saem por aqui
LC_ANOT:  .ds.b 192                 # encaixes na lista: endereco, valor gravado, onde guardar o que estava la
LC_RASC:  .ds.b 16
LC_FIM:   .ds.b 16                  # situacao (1 = feito, 2 = desistiu), bytes de anotacao
LC_ARG:   .ds.b 16
LC_D:     .ds.b 32                  # endereco do jogo menos endereco daqui, de cada janela e tabela
LC_LP:    .ds.b 4
LC_LA:    .ds.b 4
LC_VOLTA: .ds.b 4
LC_VOLT2: .ds.b 4
LC_PTR:   .ds.b 4
LC_FICHA: .ds.b 4
LC_LUZF:  .ds.b 4                   # houve conta de luz?
    .align 4
LC_MEM:   .ds.b @MEM@

#define vK    $v02
#define vMASC $v03
#define vLF1  $v04
#define vLF2  $v05
#define vLF3  $v06
#define vLI1  $v07
#define vLI2  $v08
#define vLI3  $v09
#define vCF1  $v10
#define vCF2  $v11
#define vCF3  $v12
#define vCI1  $v13
#define vCI2  $v14
#define vCI3  $v15
#define vBL   $v16
#define vBH   $v17
#define vRGB  $v18
#define vCD   $v19
#define vULT  $v20
#define vV    $v21
#define vI    $v22
#define vM    $v23
#define vC    $v24
#define vT    $v25

    .text
    # $26 = aqui, $27 = endereco do jogo, $30 = bytes - 1. Traz espera acabar; Leva so espera a vez
LC_Traz:
    sll $27, $27, 3
1:  mfc0 $1, COP0_DMA_BUSY
    bnez $1, 1b
    nop
    srl $27, $27, 3
    mtc0 $26, COP0_DMA_SPADDR
    mtc0 $27, COP0_DMA_RAMADDR
    mtc0 $30, COP0_DMA_READ
2:  mfc0 $1, COP0_DMA_BUSY
    bnez $1, 2b
    nop
    jr $31
    nop
LC_Leva:
    sll $27, $27, 3
1:  mfc0 $1, COP0_DMA_BUSY
    bnez $1, 1b
    nop
    srl $27, $27, 3
    mtc0 $26, COP0_DMA_SPADDR
    mtc0 $27, COP0_DMA_RAMADDR
    jr $31
    mtc0 $30, COP0_DMA_WRITE

    # $26 = ficha, $27 = ponteiro (daqui): traz a memoria em volta dele e devolve o ponteiro novo. Desliza guarda antes; Fecha so guarda
LC_Desliza:
    sw $31, %lo(LC_VOLTA)($0)
    sw $26, %lo(LC_FICHA)($0)
    jal LC_Fecha
    sw $27, %lo(LC_PTR)($0)
    lw $31, %lo(LC_VOLTA)($0)
    lw $26, %lo(LC_FICHA)($0)
    lw $27, %lo(LC_PTR)($0)
LC_Abre:
    sw $31, %lo(LC_VOLTA)($0)
    lhu $1, 6($26)
    lh $23, 10($26)
    lw $22, 0($1)
    lhu $30, 8($26)
    addu $22, $22, $27
    addu $27, $22, $23
    lhu $23, 2($26)
    li $26, -8
    and $27, $27, $26
    subu $26, $27, $23
    sw $26, 0($1)
    subu $22, $22, $26
    sw $22, %lo(LC_PTR)($0)
    jal LC_Traz
    move $26, $23
    lw $31, %lo(LC_VOLTA)($0)
    jr $31
    lw $27, %lo(LC_PTR)($0)
LC_Fecha:
    lhu $1, 6($26)
    lhu $23, 2($26)
    lhu $30, 8($26)
    lw $27, 0($1)
    addu $27, $27, $23
    j LC_Leva
    move $26, $23

    # a0 = comando | bytes da area gte64 que interessam, a1 = registradores, a2 = gte64, a3 = anotacoes
LC_Entra:
    sw $31, %lo(LC_VOLT2)($0)
    sw $5, %lo(LC_ARG)+0($0)
    sw $6, %lo(LC_ARG)+4($0)
    sw $7, %lo(LC_LA)($0)
    li $1, %lo(LC_ANOT)
    sw $1, %lo(LC_LP)($0)
    sw $7, %lo(LC_ARG)+8($0)
    sw $0, %lo(LC_LUZF)($0)
    move $27, $6
    li $26, %lo(LC_GTE)
    jal LC_Traz
    li $30, 255
    lw $27, %lo(LC_ARG)+0($0)
    li $26, %lo(LC_REG)
    jal LC_Traz
    li $30, 127
    vxor $v00, $v00, $v00
    li $26, %lo(LC_D)
    sqv $v00, 0,$26
    sqv $v00, 16,$26
    li $26, %lo(LC_K)
    lqv vK, 0,$26
    lqv vMASC, 16,$26
    lw $31, %lo(LC_VOLT2)($0)
    jr $31
    nop

    # $22 = fim das anotacoes
LC_Anota:
    li $23, %lo(LC_ANOT) + 192
    bne $22, $23, 1f
    sw $22, %lo(LC_LP)($0)
    sw $31, %lo(LC_VOLT2)($0)
    li $26, %lo(LC_ANOT)
    sw $26, %lo(LC_LP)($0)
    lw $27, %lo(LC_LA)($0)
    addiu $1, $27, 192
    sw $1, %lo(LC_LA)($0)
    jal LC_Leva
    li $30, 191
2:  mfc0 $1, COP0_DMA_BUSY
    bnez $1, 2b
    lw $31, %lo(LC_VOLT2)($0)
1:  jr $31
    nop

LC_Desiste:
    li $22, 2
LC_Sai:
    sw $22, %lo(LC_FIM)($0)
    lw $22, %lo(LC_LP)($0)
    li $23, %lo(LC_ANOT)
    beq $22, $23, 1f
    subu $22, $22, $23
    move $26, $23
    lw $27, %lo(LC_LA)($0)
    jal LC_Leva
    li $30, 191
1:  lw $23, %lo(LC_LA)($0)
    lw $1, %lo(LC_ARG)+8($0)
    subu $23, $23, $1
    addu $22, $22, $23
    sw $22, %lo(LC_FIM)+4($0)
@SE 1B 3F@
    # o que a ultima conta de luz deixa em MAC e IR
    lw $1, %lo(LC_LUZF)($0)
    beqz $1, 1f
    li $26, %lo(LC_GTE) + 36
    sw $0, 0($26)
    sw $0, 4($26)
    sw $0, 8($26)
    sw $0, 64($26)
    sw $0, 68($26)
    sw $0, 72($26)
    ssv vULT.e3, 2,$26
    ssv vULT.e2, 6,$26
    ssv vULT.e1, 10,$26
    ssv vULT.e3, 66,$26
    ssv vULT.e2, 70,$26
    ssv vULT.e1, 74,$26
1:
@FIM@
    li $26, %lo(LC_GTE)
    lw $27, %lo(LC_ARG)+4($0)
    jal LC_Leva
    li $30, 127
    li $26, %lo(LC_REG)
    lw $27, %lo(LC_ARG)+0($0)
    jal LC_Leva
    li $30, 127
2:  mfc0 $1, COP0_DMA_BUSY                 # a situacao vai por ultimo: a CPU so olha para ela
    bnez $1, 2b
    li $26, %lo(LC_FIM)
    lw $27, %lo(LC_ARG)+0($0)
    addiu $27, $27, 128
    jal LC_Leva
    li $30, 7
2:  mfc0 $1, COP0_DMA_BUSY
    bnez $1, 2b
    nop
    j RSPQ_Loop
    nop

@SE 1B 3F@
    # matrizes de luz e de cor em colunas; linhas 3, 2 e 1 nas posicoes 1, 2 e 3 (e 5, 6 e 7): cabem dois vertices por vez, e a cor ja sai na ordem dos bytes
    .macro COLUNA f, i, a, b, c, base
    vxor \f, \f, \f
    lsv \f\().e1, \c,\base
    lsv \f\().e2, \b,\base
    lsv \f\().e3, \a,\base
    lsv \f\().e5, \c,\base
    lsv \f\().e6, \b,\base
    lsv \f\().e7, \a,\base
    vmudm \i, \f, vK.e1
    vmudn \f, \f, vK.e1
    .endm
LC_Luz:
    li $26, %lo(LC_GTE) + 160
    COLUNA $v04, $v07, 2, 4, 14, $26
    COLUNA $v05, $v08, 0, 10, 12, $26
    COLUNA $v06, $v09, 6, 8, 18, $26
    li $27, %lo(LC_GTE) + 192
    COLUNA $v10, $v13, 2, 4, 14, $27
    COLUNA $v11, $v14, 0, 10, 12, $27
    COLUNA $v12, $v15, 6, 8, 18, $27
    # cor de fundo: 32 bits, metade de baixo com sinal e o resto x4
    vxor vBL, vBL, vBL
    vxor vBH, vBH, vBH
    li $26, %lo(LC_GTE) + 128 + 52
    li $27, 6
1:  lw $1, 0($26)
    sll $22, $1, 16
    sra $22, $22, 16
    subu $1, $1, $22
    sra $1, $1, 14
    sh $22, %lo(LC_RASC)($27)
    sh $1, %lo(LC_RASC)+8($27)
    addiu $27, $27, -2
    bnez $27, 1b
    addiu $26, $26, 4
    sh $0, %lo(LC_RASC)($0)
    sh $0, %lo(LC_RASC)+8($0)
    li $26, %lo(LC_RASC)
    ldv vBL.e0, 0,$26
    ldv vBL.e4, 0,$26
    ldv vBH.e0, 8,$26
    jr $31
    ldv vBH.e4, 8,$26

    # normal (vV: dois vertices) -> cor vC, com a cor do material. vM: valor antes de virar byte
LC_Conta:
    vmudn vT, vLF1, vV.h1
    vmadh vT, vLI1, vV.h1
    vmadn vT, vLF2, vV.h0
    vmadh vT, vLI2, vV.h0
    vmadn vT, vLF3, vV.h3
    vmadh vI, vLI3, vV.h3
    vge vI, vI, $v00
    vmudh vT, vBL, vK.e0
    vmadh vT, vBH, vK.e2
    vmadn vT, vCF1, vI.h3
    vmadh vT, vCI1, vI.h3
    vmadn vT, vCF2, vI.h2
    vmadh vT, vCI2, vI.h2
    vmadn vT, vCF3, vI.h1
    vmadh vI, vCI3, vI.h1
    vge vI, vI, $v00
    vmudm vM, vI, vRGB
    vlt vC, vM, vK.e4
    vmudh vC, vC, vK.e5
    jr $31
    vor vC, vC, vCD
LC_Cor:
    lw $1, %lo(LC_GTE)+24($0)
    li $26, %lo(LC_RASC)
    sw $1, 0($26)
    sw $1, 4($26)
    lpv vRGB, 0,$26
    luv vCD, 0,$26
    vand vCD, vCD, vMASC
    li $26, %lo(LC_GTE)
    jr $31
    sw $26, %lo(LC_LUZF)($0)
@FIM@
@SE 1B@
LC_G1B:                                     # NCCS
    sw $31, %lo(LC_VOLT2)($0)
    jal LC_Cor
    nop
    jal LC_Conta
    lqv vV, 0,$26
    li $27, %lo(LC_RASC)
    suv vC, 0,$27
    lw $1, 84($26)
    lw $22, 88($26)
    sw $1, 80($26)
    sw $22, 84($26)
    lw $1, 0($27)
    lw $31, %lo(LC_VOLT2)($0)
    sw $1, 88($26)
    jr $31
    vor vULT, vM, $v00
@FIM@
@SE 3F@
LC_G3F:                                     # NCCT
    sw $31, %lo(LC_VOLT2)($0)
    jal LC_Cor
    nop
    jal LC_Conta
    lqv vV, 0,$26
    suv vC, 80,$26
    jal LC_Conta
    lqv vV, 16,$26
    li $27, %lo(LC_RASC)
    suv vC, 0,$27
    lw $31, %lo(LC_VOLT2)($0)
    lw $1, 0($27)
    sw $1, 88($26)
    jr $31
    vor vULT, vM, $v00
@FIM@
@SE 06@
LC_G06:                                     # NCLIP: x0*y1 + x1*y2 + x2*y0 - x0*y2 - x1*y0 - x2*y1
    li $26, %lo(LC_GTE)
    lsv $v21.e0, 50,$26
    lsv $v22.e0, 54,$26
    lsv $v23.e0, 58,$26
    lsv $v24.e0, 48,$26
    lsv $v25.e0, 52,$26
    lsv $v26.e0, 56,$26
    vmudh $v28, $v21, $v25
    vmadh $v28, $v22, $v26
    vmadh $v28, $v23, $v24
    vsubc $v24, $v00, $v24
    vsubc $v25, $v00, $v25
    vsubc $v26, $v00, $v26
    vmadh $v28, $v21, $v26
    vmadh $v28, $v22, $v24
    vmadh $v28, $v23, $v25
    vsar $v28, COP2_ACC_HI
    vsar $v29, COP2_ACC_MD
    mfc2 $22, $v28.e0
    mfc2 $23, $v29.e0
    sll $22, $22, 16
    andi $23, $23, 0xFFFF
    or $22, $22, $23
    jr $31
    sw $22, 96($26)
@FIM@
@SE 2D 2E@
    # AVSZ3 e AVSZ4: soma dos z vezes o fator; OTZ de 0 a 65535
LC_G2D:
    li $26, %lo(LC_GTE)
    addiu $27, $26, 128
    vxor $v21, $v21, $v21
    b LC_Media
    lsv $v24.e0, 118,$27
LC_G2E:
    li $26, %lo(LC_GTE)
    addiu $27, $26, 128
    lsv $v21.e0, 66,$26
    lsv $v24.e0, 122,$27
LC_Media:
    lsv $v22.e0, 70,$26
    lsv $v23.e0, 74,$26
    lsv $v25.e0, 78,$26
    vmudn $v28, $v21, $v24
    vmadn $v28, $v22, $v24
    vmadn $v28, $v23, $v24
    vmadn $v28, $v25, $v24
    vsar $v27, COP2_ACC_HI
    vsar $v28, COP2_ACC_MD
    vsar $v29, COP2_ACC_LO
    mfc2 $22, $v28.e0
    mfc2 $23, $v29.e0
    mfc2 $30, $v27.e0
    sll $22, $22, 16
    andi $23, $23, 0xFFFF
    or $22, $22, $23
    sw $22, 96($26)
    bltz $30, 2f
    li $23, 0
    bnez $30, 2f
    li $23, 0xFFFF
    srl $22, $22, 12
    sltu $1, $23, $22
    bnez $1, 2f
    nop
    move $23, $22
2:  jr $31
    sw $23, 28($26)
@FIM@

@LACOS@
