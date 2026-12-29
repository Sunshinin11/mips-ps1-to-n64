# rsp_mdec64: o descompressor de imagens do PS1 (MDEC) inteiro no RSP. Le a lista de codigos direto da memoria, desfaz a quantizacao, faz a transformada
# inversa por multiplicacao de matrizes (como o aparelho), monta as cores em 15 bits e grava cada bloco de 16x16 pronto. A CPU so manda a tira.
# A saida vai com as meias palavras trocadas dentro de cada palavra: a ordem da memoria do jogo na ponte (e bswap32 da ordem do PS1).
#include <rsp_queue.inc>

    .data
    RSPQ_BeginOverlayHeader
        RSPQ_DefineCommand MD_Tira, 28    # 0: marca | lista | fim da lista | saida | blocos | onde escrever a posicao | 0
    RSPQ_EndOverlayHeader

    RSPQ_EmptySavedState

    .data
    .align 4
MD_K:   .half 16383, -16384, -32768, 0, 2120, 4095, 512, 0        # limites do coeficiente, 1/2; (128 + 4 + 1/2)*16, teto da cor, 1/128
MD_CR:  .half 13173, -23406, -11262, 25297, 0, 0, 0, 0            # 0.402 (r de Cr), -0.7143 (g de Cr), -0.3437 (g de Cb), 0.772 (b de Cb)
MD_JUNTA: .half 1, 32, 1024, 0, 0, 0, 0, 0                        # posicao de cada cor; o quarto e o bit de mascara
MD_VERT:
    .half  23170,  32138,  30274,  27246,  23170,  18205,  12540,   6393
    .half  23170,  27246,  12540,  -6393, -23170, -32138, -30274, -18205
    .half  23170,  18205, -12540, -32138, -23170,   6393,  30274,  27246
    .half  23170,   6393, -30274, -18205,  23170,  27246, -12540, -32138
    .half  23170,  -6393, -30274,  18205,  23170, -27246, -12540,  32138
    .half  23170, -18205, -12540,  32138, -23170,  -6393,  30274, -27246
    .half  23170, -27246,  12540,   6393, -23170,  32138, -30274,  18205
    .half  23170, -32138,  30274, -27246,  23170, -18205,  12540,  -6393
MD_Y:
    .half  23170,  23170,  23170,  23170,  23170,  23170,  23170,  23170
    .half  27246,  32138,   6393,  18205, -18205,  -6393, -32138, -27246
    .half  12540,  30274, -30274, -12540, -12540, -30274,  30274,  12540
    .half  -6393,  27246, -18205, -32138,  32138,  18205, -27246,   6393
    .half -23170,  23170,  23170, -23170, -23170,  23170,  23170, -23170
    .half -32138,  18205,  27246,   6393,  -6393, -27246, -18205,  32138
    .half -30274,  12540, -12540,  30274,  30274, -12540,  12540, -30274
    .half -18205,   6393, -32138,  27246, -27246,  32138,  -6393,  18205
MD_ESQ:
    .half  23170,  23170,  23170,  23170,  23170,  23170,  23170,  23170
    .half  32138,  32138,  27246,  27246,  18205,  18205,   6393,   6393
    .half  30274,  30274,  12540,  12540, -12540, -12540, -30274, -30274
    .half  27246,  27246,  -6393,  -6393, -32138, -32138, -18205, -18205
    .half  23170,  23170, -23170, -23170, -23170, -23170,  23170,  23170
    .half  18205,  18205, -32138, -32138,   6393,   6393,  27246,  27246
    .half  12540,  12540, -30274, -30274,  30274,  30274, -12540, -12540
    .half   6393,   6393, -18205, -18205,  27246,  27246, -32138, -32138
MD_DIR:
    .half  23170,  23170,  23170,  23170,  23170,  23170,  23170,  23170
    .half  -6393,  -6393, -18205, -18205, -27246, -27246, -32138, -32138
    .half -30274, -30274, -12540, -12540,  12540,  12540,  30274,  30274
    .half  18205,  18205,  32138,  32138,   6393,   6393, -27246, -27246
    .half  23170,  23170, -23170, -23170, -23170, -23170,  23170,  23170
    .half -27246, -27246,  -6393,  -6393,  32138,  32138, -18205, -18205
    .half -12540, -12540,  30274,  30274, -30274, -30274,  12540,  12540
    .half  32138,  32138, -27246, -27246,  18205,  18205,  -6393,  -6393
MD_QT:
    .half   2,  16,  19,  22,  26,  27,  29,  34
    .half  16,  16,  22,  24,  27,  29,  34,  37
    .half  19,  22,  26,  27,  29,  34,  34,  38
    .half  22,  22,  26,  27,  29,  34,  37,  40
    .half  22,  26,  27,  29,  32,  35,  40,  48
    .half  26,  27,  29,  32,  35,  40,  48,  58
    .half  26,  27,  29,  34,  38,  46,  56,  69
    .half  27,  29,  35,  38,  46,  56,  69,  83
MD_ZZ:
    .byte   0,   2,  16,  32,  18,   4,   6,  20,  34,  48,  64,  50,  36,  22,   8,  10
    .byte  24,  38,  52,  66,  80,  96,  82,  68,  54,  40,  26,  12,  14,  28,  42,  56
    .byte  70,  84,  98, 112, 114, 100,  86,  72,  58,  44,  30,  46,  60,  74,  88, 102
    .byte 116, 118, 104,  90,  76,  62,  78,  92, 106, 120, 122, 108,  94, 110, 124, 126

    .bss
    .align 4
MD_COEF:  .ds.b 128
MD_LISTA: .ds.b 256
MD_SAI:   .ds.b 512
MD_CORES: .ds.b 768                       # o que Cr e Cb somam em r, g, b: 8 linhas de 16 pontos cada
MD_FIM:   .ds.b 8

#define pos   t8
#define lim   t9
#define troca s1
#define base  s2
#define pfim  s3
#define saida s5
#define conta s6
#define bloco s7
#define k     t3
#define w     t4
#define volta a2
#define FE00  v1

    .text
    .func MD_Tira
MD_Tira:
    andi troca, a0, 2
    andi t0, a0, 0x8000
    sh t0, %lo(MD_JUNTA) + 6
    move pos, a1
    move pfim, a2
    move saida, a3
    lw conta, CMD_ADDR(16, 28)
    li FE00, 0xFE00
    # primeiro pedaco da lista
    andi t7, pos, 7
    sub base, pos, t7
    jal MD_Pega
    nop
    addu pos, pos, t7
MD_Macro:
    li bloco, 0
MD_ProxBloco:
    li s4, %lo(MD_COEF)
    sqv vzero, 0x00,s4
    sqv vzero, 0x10,s4
    sqv vzero, 0x20,s4
    sqv vzero, 0x30,s4
    sqv vzero, 0x40,s4
    sqv vzero, 0x50,s4
    sqv vzero, 0x60,s4
    sqv vzero, 0x70,s4
    li k, -1
    li t7, 0
    li a1, 0
MD_Pula:
    beq pos, lim, MD_Recarrega
    li volta, %lo(MD_Pula)
    xor t0, pos, troca
    lhu w, 0(t0)
    beq w, FE00, MD_Pula
    addiu pos, pos, 2
    srl t7, w, 10                 # escala do bloco
    sll a1, w, 22
    sra a1, a1, 19                # primeiro coeficiente, x8
    li k, 0
MD_Codigo:
    beq pos, lim, MD_Recarrega
    li volta, %lo(MD_Codigo)
    xor t0, pos, troca
    lhu w, 0(t0)
    addiu pos, pos, 2
    srl t1, w, 10
    beq w, FE00, MD_Abre
    add k, k, t1
    addiu k, k, 1
    sltiu t1, k, 64
    beqz t1, MD_Abre
    sll w, w, 22
    lbu t2, %lo(MD_ZZ)(k)
    sra w, w, 22
    j MD_Codigo
    sh w, %lo(MD_COEF)(t2)

MD_Recarrega:
    li t0, %lo(MD_LISTA) + 256
    bne pos, t0, MD_Acabou
    addiu t1, base, 256
    sub t1, pfim, t1
    blez t1, MD_Acabou
    nop
    jal MD_Pega
    addiu base, base, 256
    jr volta
    nop
MD_Acabou:                                # fim da lista: o bloco fica com o que ja veio
MD_Abre:
    li s0, %lo(MD_COEF)
    li s4, %lo(MD_QT)
    li t0, %lo(MD_K)
    lqv $v26, 0,t0
    mtc2 t7, $v28.e0
    lqv $v01, 0*16,s0
    lqv $v17, 0*16,s4
    lqv $v02, 1*16,s0
    lqv $v18, 1*16,s4
    lqv $v03, 2*16,s0
    lqv $v19, 2*16,s4
    lqv $v04, 3*16,s0
    lqv $v20, 3*16,s4
    lqv $v05, 4*16,s0
    lqv $v21, 4*16,s4
    lqv $v06, 5*16,s0
    lqv $v22, 5*16,s4
    lqv $v07, 6*16,s0
    lqv $v23, 6*16,s4
    lqv $v08, 7*16,s0
    lqv $v24, 7*16,s4
    vmudh $v17, $v17, $v28.e0
    vmudh $v01, $v01, $v17
    vlt $v01, $v01, $v26.e0
    vge $v01, $v01, $v26.e1
    vmudm $v01, $v01, $v26.e2
    vmudh $v18, $v18, $v28.e0
    vmudh $v02, $v02, $v18
    vlt $v02, $v02, $v26.e0
    vge $v02, $v02, $v26.e1
    vmudm $v02, $v02, $v26.e2
    vmudh $v19, $v19, $v28.e0
    vmudh $v03, $v03, $v19
    vlt $v03, $v03, $v26.e0
    vge $v03, $v03, $v26.e1
    vmudm $v03, $v03, $v26.e2
    vmudh $v20, $v20, $v28.e0
    vmudh $v04, $v04, $v20
    vlt $v04, $v04, $v26.e0
    vge $v04, $v04, $v26.e1
    vmudm $v04, $v04, $v26.e2
    vmudh $v21, $v21, $v28.e0
    vmudh $v05, $v05, $v21
    vlt $v05, $v05, $v26.e0
    vge $v05, $v05, $v26.e1
    vmudm $v05, $v05, $v26.e2
    vmudh $v22, $v22, $v28.e0
    vmudh $v06, $v06, $v22
    vlt $v06, $v06, $v26.e0
    vge $v06, $v06, $v26.e1
    vmudm $v06, $v06, $v26.e2
    vmudh $v23, $v23, $v28.e0
    vmudh $v07, $v07, $v23
    vlt $v07, $v07, $v26.e0
    vge $v07, $v07, $v26.e1
    vmudm $v07, $v07, $v26.e2
    vmudh $v24, $v24, $v28.e0
    vmudh $v08, $v08, $v24
    vlt $v08, $v08, $v26.e0
    vge $v08, $v08, $v26.e1
    vmudm $v08, $v08, $v26.e2
    mtc2 a1, $v01.e0
    li s4, %lo(MD_VERT)
    lqv $v25, 0*16,s4
    vmulf $v09, $v01, $v25.e0
    vmacf $v09, $v02, $v25.e1
    vmacf $v09, $v03, $v25.e2
    vmacf $v09, $v04, $v25.e3
    vmacf $v09, $v05, $v25.e4
    vmacf $v09, $v06, $v25.e5
    vmacf $v09, $v07, $v25.e6
    vmacf $v09, $v08, $v25.e7
    lqv $v25, 1*16,s4
    vmulf $v10, $v01, $v25.e0
    vmacf $v10, $v02, $v25.e1
    vmacf $v10, $v03, $v25.e2
    vmacf $v10, $v04, $v25.e3
    vmacf $v10, $v05, $v25.e4
    vmacf $v10, $v06, $v25.e5
    vmacf $v10, $v07, $v25.e6
    vmacf $v10, $v08, $v25.e7
    lqv $v25, 2*16,s4
    vmulf $v11, $v01, $v25.e0
    vmacf $v11, $v02, $v25.e1
    vmacf $v11, $v03, $v25.e2
    vmacf $v11, $v04, $v25.e3
    vmacf $v11, $v05, $v25.e4
    vmacf $v11, $v06, $v25.e5
    vmacf $v11, $v07, $v25.e6
    vmacf $v11, $v08, $v25.e7
    lqv $v25, 3*16,s4
    vmulf $v12, $v01, $v25.e0
    vmacf $v12, $v02, $v25.e1
    vmacf $v12, $v03, $v25.e2
    vmacf $v12, $v04, $v25.e3
    vmacf $v12, $v05, $v25.e4
    vmacf $v12, $v06, $v25.e5
    vmacf $v12, $v07, $v25.e6
    vmacf $v12, $v08, $v25.e7
    lqv $v25, 4*16,s4
    vmulf $v13, $v01, $v25.e0
    vmacf $v13, $v02, $v25.e1
    vmacf $v13, $v03, $v25.e2
    vmacf $v13, $v04, $v25.e3
    vmacf $v13, $v05, $v25.e4
    vmacf $v13, $v06, $v25.e5
    vmacf $v13, $v07, $v25.e6
    vmacf $v13, $v08, $v25.e7
    lqv $v25, 5*16,s4
    vmulf $v14, $v01, $v25.e0
    vmacf $v14, $v02, $v25.e1
    vmacf $v14, $v03, $v25.e2
    vmacf $v14, $v04, $v25.e3
    vmacf $v14, $v05, $v25.e4
    vmacf $v14, $v06, $v25.e5
    vmacf $v14, $v07, $v25.e6
    vmacf $v14, $v08, $v25.e7
    lqv $v25, 6*16,s4
    vmulf $v15, $v01, $v25.e0
    vmacf $v15, $v02, $v25.e1
    vmacf $v15, $v03, $v25.e2
    vmacf $v15, $v04, $v25.e3
    vmacf $v15, $v05, $v25.e4
    vmacf $v15, $v06, $v25.e5
    vmacf $v15, $v07, $v25.e6
    vmacf $v15, $v08, $v25.e7
    lqv $v25, 7*16,s4
    vmulf $v16, $v01, $v25.e0
    vmacf $v16, $v02, $v25.e1
    vmacf $v16, $v03, $v25.e2
    vmacf $v16, $v04, $v25.e3
    vmacf $v16, $v05, $v25.e4
    vmacf $v16, $v06, $v25.e5
    vmacf $v16, $v07, $v25.e6
    vmacf $v16, $v08, $v25.e7
    slti t0, bloco, 2
    beqz t0, MD_Luz
    sll t0, bloco, 9
    # ------ Cr (0) e Cb (1): a mesma linha sai duas vezes mais larga
    addiu s0, t0, %lo(MD_CORES)
    li s4, %lo(MD_ESQ)
    lqv $v17, 0*16,s4
    lqv $v18, 1*16,s4
    lqv $v19, 2*16,s4
    lqv $v20, 3*16,s4
    lqv $v21, 4*16,s4
    lqv $v22, 5*16,s4
    lqv $v23, 6*16,s4
    lqv $v24, 7*16,s4
    vmulf $v27, $v17, $v09.e0
    vmacf $v27, $v18, $v09.e1
    vmacf $v27, $v19, $v09.e2
    vmacf $v27, $v20, $v09.e3
    vmacf $v27, $v21, $v09.e4
    vmacf $v27, $v22, $v09.e5
    vmacf $v27, $v23, $v09.e6
    vmacf $v27, $v24, $v09.e7
    sqv $v27, 0*32,s0
    vmulf $v27, $v17, $v10.e0
    vmacf $v27, $v18, $v10.e1
    vmacf $v27, $v19, $v10.e2
    vmacf $v27, $v20, $v10.e3
    vmacf $v27, $v21, $v10.e4
    vmacf $v27, $v22, $v10.e5
    vmacf $v27, $v23, $v10.e6
    vmacf $v27, $v24, $v10.e7
    sqv $v27, 1*32,s0
    vmulf $v27, $v17, $v11.e0
    vmacf $v27, $v18, $v11.e1
    vmacf $v27, $v19, $v11.e2
    vmacf $v27, $v20, $v11.e3
    vmacf $v27, $v21, $v11.e4
    vmacf $v27, $v22, $v11.e5
    vmacf $v27, $v23, $v11.e6
    vmacf $v27, $v24, $v11.e7
    sqv $v27, 2*32,s0
    vmulf $v27, $v17, $v12.e0
    vmacf $v27, $v18, $v12.e1
    vmacf $v27, $v19, $v12.e2
    vmacf $v27, $v20, $v12.e3
    vmacf $v27, $v21, $v12.e4
    vmacf $v27, $v22, $v12.e5
    vmacf $v27, $v23, $v12.e6
    vmacf $v27, $v24, $v12.e7
    sqv $v27, 3*32,s0
    vmulf $v27, $v17, $v13.e0
    vmacf $v27, $v18, $v13.e1
    vmacf $v27, $v19, $v13.e2
    vmacf $v27, $v20, $v13.e3
    vmacf $v27, $v21, $v13.e4
    vmacf $v27, $v22, $v13.e5
    vmacf $v27, $v23, $v13.e6
    vmacf $v27, $v24, $v13.e7
    sqv $v27, 4*32,s0
    vmulf $v27, $v17, $v14.e0
    vmacf $v27, $v18, $v14.e1
    vmacf $v27, $v19, $v14.e2
    vmacf $v27, $v20, $v14.e3
    vmacf $v27, $v21, $v14.e4
    vmacf $v27, $v22, $v14.e5
    vmacf $v27, $v23, $v14.e6
    vmacf $v27, $v24, $v14.e7
    sqv $v27, 5*32,s0
    vmulf $v27, $v17, $v15.e0
    vmacf $v27, $v18, $v15.e1
    vmacf $v27, $v19, $v15.e2
    vmacf $v27, $v20, $v15.e3
    vmacf $v27, $v21, $v15.e4
    vmacf $v27, $v22, $v15.e5
    vmacf $v27, $v23, $v15.e6
    vmacf $v27, $v24, $v15.e7
    sqv $v27, 6*32,s0
    vmulf $v27, $v17, $v16.e0
    vmacf $v27, $v18, $v16.e1
    vmacf $v27, $v19, $v16.e2
    vmacf $v27, $v20, $v16.e3
    vmacf $v27, $v21, $v16.e4
    vmacf $v27, $v22, $v16.e5
    vmacf $v27, $v23, $v16.e6
    vmacf $v27, $v24, $v16.e7
    sqv $v27, 7*32,s0
    li s4, %lo(MD_DIR)
    lqv $v17, 0*16,s4
    lqv $v18, 1*16,s4
    lqv $v19, 2*16,s4
    lqv $v20, 3*16,s4
    lqv $v21, 4*16,s4
    lqv $v22, 5*16,s4
    lqv $v23, 6*16,s4
    lqv $v24, 7*16,s4
    addiu s0, s0, 16
    vmulf $v27, $v17, $v09.e0
    vmacf $v27, $v18, $v09.e1
    vmacf $v27, $v19, $v09.e2
    vmacf $v27, $v20, $v09.e3
    vmacf $v27, $v21, $v09.e4
    vmacf $v27, $v22, $v09.e5
    vmacf $v27, $v23, $v09.e6
    vmacf $v27, $v24, $v09.e7
    sqv $v27, 0*32,s0
    vmulf $v27, $v17, $v10.e0
    vmacf $v27, $v18, $v10.e1
    vmacf $v27, $v19, $v10.e2
    vmacf $v27, $v20, $v10.e3
    vmacf $v27, $v21, $v10.e4
    vmacf $v27, $v22, $v10.e5
    vmacf $v27, $v23, $v10.e6
    vmacf $v27, $v24, $v10.e7
    sqv $v27, 1*32,s0
    vmulf $v27, $v17, $v11.e0
    vmacf $v27, $v18, $v11.e1
    vmacf $v27, $v19, $v11.e2
    vmacf $v27, $v20, $v11.e3
    vmacf $v27, $v21, $v11.e4
    vmacf $v27, $v22, $v11.e5
    vmacf $v27, $v23, $v11.e6
    vmacf $v27, $v24, $v11.e7
    sqv $v27, 2*32,s0
    vmulf $v27, $v17, $v12.e0
    vmacf $v27, $v18, $v12.e1
    vmacf $v27, $v19, $v12.e2
    vmacf $v27, $v20, $v12.e3
    vmacf $v27, $v21, $v12.e4
    vmacf $v27, $v22, $v12.e5
    vmacf $v27, $v23, $v12.e6
    vmacf $v27, $v24, $v12.e7
    sqv $v27, 3*32,s0
    vmulf $v27, $v17, $v13.e0
    vmacf $v27, $v18, $v13.e1
    vmacf $v27, $v19, $v13.e2
    vmacf $v27, $v20, $v13.e3
    vmacf $v27, $v21, $v13.e4
    vmacf $v27, $v22, $v13.e5
    vmacf $v27, $v23, $v13.e6
    vmacf $v27, $v24, $v13.e7
    sqv $v27, 4*32,s0
    vmulf $v27, $v17, $v14.e0
    vmacf $v27, $v18, $v14.e1
    vmacf $v27, $v19, $v14.e2
    vmacf $v27, $v20, $v14.e3
    vmacf $v27, $v21, $v14.e4
    vmacf $v27, $v22, $v14.e5
    vmacf $v27, $v23, $v14.e6
    vmacf $v27, $v24, $v14.e7
    sqv $v27, 5*32,s0
    vmulf $v27, $v17, $v15.e0
    vmacf $v27, $v18, $v15.e1
    vmacf $v27, $v19, $v15.e2
    vmacf $v27, $v20, $v15.e3
    vmacf $v27, $v21, $v15.e4
    vmacf $v27, $v22, $v15.e5
    vmacf $v27, $v23, $v15.e6
    vmacf $v27, $v24, $v15.e7
    sqv $v27, 6*32,s0
    vmulf $v27, $v17, $v16.e0
    vmacf $v27, $v18, $v16.e1
    vmacf $v27, $v19, $v16.e2
    vmacf $v27, $v20, $v16.e3
    vmacf $v27, $v21, $v16.e4
    vmacf $v27, $v22, $v16.e5
    vmacf $v27, $v23, $v16.e6
    vmacf $v27, $v24, $v16.e7
    sqv $v27, 7*32,s0
    beqz bloco, MD_ProxBloco
    li bloco, 1
    # as duas prontas: troca Cr e Cb pelo que somam em cada cor
    li s0, %lo(MD_CORES)
    li s4, %lo(MD_CR)
    lqv $v28, 0,s4
    li t0, 16
1:  lqv $v02, 0x000,s0
    lqv $v04, 0x200,s0
    vmulf $v03, $v02, $v28.e1
    vmacf $v03, $v04, $v28.e2
    vmulf $v05, $v02, $v28.e0
    vmulf $v06, $v04, $v28.e3
    vadd $v02, $v02, $v05
    vadd $v04, $v04, $v06
    sqv $v03, 0x100,s0
    sqv $v02, 0x000,s0
    sqv $v04, 0x200,s0
    addiu t0, t0, -1
    bnez t0, 1b
    addiu s0, s0, 16
    jal DMAWaitIdle                       # o bloco anterior ja saiu de MD_SAI
    nop
    j MD_ProxBloco
    li bloco, 2
MD_Luz:
    # ------ os quatro blocos de luz: fecha a cor e escreve 8x8 pontos
    li s4, %lo(MD_JUNTA)
    lqv $v29, 0,s4
    andi t0, bloco, 1                     # 0 esquerda, 1 direita
    sll t0, t0, 4
    addiu t1, bloco, -2
    srl t1, t1, 1                         # 0 em cima, 1 embaixo
    sll t2, t1, 7
    addu t5, t0, t2
    addiu t5, t5, %lo(MD_CORES)
    sll t2, t1, 8
    addu t6, t0, t2
    addiu t6, t6, %lo(MD_SAI)
    li s4, %lo(MD_Y)
    lqv $v17, 0*16,s4
    lqv $v18, 1*16,s4
    lqv $v19, 2*16,s4
    lqv $v20, 3*16,s4
    lqv $v21, 4*16,s4
    lqv $v22, 5*16,s4
    lqv $v23, 6*16,s4
    lqv $v24, 7*16,s4
    vmulf $v27, $v17, $v09.e0
    vmacf $v27, $v18, $v09.e1
    vmacf $v27, $v19, $v09.e2
    vmacf $v27, $v20, $v09.e3
    vmacf $v27, $v21, $v09.e4
    vmacf $v27, $v22, $v09.e5
    vmacf $v27, $v23, $v09.e6
    vmacf $v27, $v24, $v09.e7
    lqv $v02, 0x000 + 0*16,t5
    lqv $v03, 0x100 + 0*16,t5
    lqv $v04, 0x200 + 0*16,t5
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 0*32,t6
    vmulf $v27, $v17, $v10.e0
    vmacf $v27, $v18, $v10.e1
    vmacf $v27, $v19, $v10.e2
    vmacf $v27, $v20, $v10.e3
    vmacf $v27, $v21, $v10.e4
    vmacf $v27, $v22, $v10.e5
    vmacf $v27, $v23, $v10.e6
    vmacf $v27, $v24, $v10.e7
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 1*32,t6
    vmulf $v27, $v17, $v11.e0
    vmacf $v27, $v18, $v11.e1
    vmacf $v27, $v19, $v11.e2
    vmacf $v27, $v20, $v11.e3
    vmacf $v27, $v21, $v11.e4
    vmacf $v27, $v22, $v11.e5
    vmacf $v27, $v23, $v11.e6
    vmacf $v27, $v24, $v11.e7
    lqv $v02, 0x000 + 2*16,t5
    lqv $v03, 0x100 + 2*16,t5
    lqv $v04, 0x200 + 2*16,t5
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 2*32,t6
    vmulf $v27, $v17, $v12.e0
    vmacf $v27, $v18, $v12.e1
    vmacf $v27, $v19, $v12.e2
    vmacf $v27, $v20, $v12.e3
    vmacf $v27, $v21, $v12.e4
    vmacf $v27, $v22, $v12.e5
    vmacf $v27, $v23, $v12.e6
    vmacf $v27, $v24, $v12.e7
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 3*32,t6
    vmulf $v27, $v17, $v13.e0
    vmacf $v27, $v18, $v13.e1
    vmacf $v27, $v19, $v13.e2
    vmacf $v27, $v20, $v13.e3
    vmacf $v27, $v21, $v13.e4
    vmacf $v27, $v22, $v13.e5
    vmacf $v27, $v23, $v13.e6
    vmacf $v27, $v24, $v13.e7
    lqv $v02, 0x000 + 4*16,t5
    lqv $v03, 0x100 + 4*16,t5
    lqv $v04, 0x200 + 4*16,t5
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 4*32,t6
    vmulf $v27, $v17, $v14.e0
    vmacf $v27, $v18, $v14.e1
    vmacf $v27, $v19, $v14.e2
    vmacf $v27, $v20, $v14.e3
    vmacf $v27, $v21, $v14.e4
    vmacf $v27, $v22, $v14.e5
    vmacf $v27, $v23, $v14.e6
    vmacf $v27, $v24, $v14.e7
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 5*32,t6
    vmulf $v27, $v17, $v15.e0
    vmacf $v27, $v18, $v15.e1
    vmacf $v27, $v19, $v15.e2
    vmacf $v27, $v20, $v15.e3
    vmacf $v27, $v21, $v15.e4
    vmacf $v27, $v22, $v15.e5
    vmacf $v27, $v23, $v15.e6
    vmacf $v27, $v24, $v15.e7
    lqv $v02, 0x000 + 6*16,t5
    lqv $v03, 0x100 + 6*16,t5
    lqv $v04, 0x200 + 6*16,t5
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 6*32,t6
    vmulf $v27, $v17, $v16.e0
    vmacf $v27, $v18, $v16.e1
    vmacf $v27, $v19, $v16.e2
    vmacf $v27, $v20, $v16.e3
    vmacf $v27, $v21, $v16.e4
    vmacf $v27, $v22, $v16.e5
    vmacf $v27, $v23, $v16.e6
    vmacf $v27, $v24, $v16.e7
    vadd $v27, $v27, $v26.e4          # +128 e meio passo de 5 bits
    vadd $v05, $v27, $v02
    vadd $v06, $v27, $v03
    vadd $v07, $v27, $v04
    vge $v05, $v05, vzero
    vlt $v05, $v05, $v26.e5
    vmudm $v05, $v05, $v26.e6
    vge $v06, $v06, vzero
    vlt $v06, $v06, $v26.e5
    vmudm $v06, $v06, $v26.e6
    vge $v07, $v07, vzero
    vlt $v07, $v07, $v26.e5
    vmudm $v07, $v07, $v26.e6
    vmudh $v08, $v05, $v29.e0         # r | g << 5 | b << 10
    vmadh $v08, $v06, $v29.e1
    vmadh $v08, $v07, $v29.e2
    vor $v08, $v08, $v29.e3
    sqv $v08, 7*32,t6
    addiu bloco, bloco, 1
    sltiu t0, bloco, 6
    bnez t0, MD_ProxBloco
    nop
    li s4, %lo(MD_SAI)
    move s0, saida
    jal DMAOutAsync
    li t0, DMA_SIZE(512, 1)
    addiu conta, conta, -1
    bgtz conta, MD_Macro
    addiu saida, saida, 512
    # onde a leitura parou
    li t1, %lo(MD_LISTA)
    sub t0, pos, t1
    addu t0, t0, base
    li s4, %lo(MD_FIM)
    sw t0, 0(s4)
    lw s0, CMD_ADDR(20, 28)
    jal DMAOut
    li t0, DMA_SIZE(8, 1)
    j RSPQ_Loop
    nop
    .endfunc

    # traz 256 bytes da lista a partir de base; pos volta ao comeco e lim marca o fim do que vale
    .func MD_Pega
MD_Pega:
    move a3, ra
    move s0, base
    li s4, %lo(MD_LISTA)
    jal DMAIn
    li t0, DMA_SIZE(256, 1)
    li pos, %lo(MD_LISTA)
    sub lim, pfim, base
    slti t0, lim, 256
    bnez t0, 1f
    nop
    li lim, 256
1:  jr a3
    addiu lim, lim, %lo(MD_LISTA)
    .endfunc
