# rsp_pac64: poligonos do PS1 sem passar pela CPU. Ela confere a textura e manda quatro palavras; aqui o RSP busca o pacote na lista do jogo, desembaralha,
# prende textura e paleta e monta o triangulo. Mesmo motor do rsp_poli64.S; so vale com a memoria do jogo na ordem do PS1 (TELA64_PALAVRAS, a ponte).
#include <rsp_queue.inc>

    .data

    RSPQ_BeginOverlayHeader
        RSPQ_DefineCommand D2G_Cmd_SetOffset,    8   # 0
        RSPQ_DefineCommand JrRa,                 4   # 1
        RSPQ_DefineCommand JrRa,                 4   # 2
        RSPQ_DefineCommand JrRa,                 4   # 3
        RSPQ_DefineCommand D2G_Cmd_Resync,       16  # 4
        RSPQ_DefineCommand JrRa,                 4   # 5
        RSPQ_DefineCommand D2G_Cmd_DrawEnd,      4   # 6
        RSPQ_DefineCommand PAC_Cmd_Pacote,       16  # 7
        RSPQ_DefineCommand JrRa,                 4   # 8
        RSPQ_DefineCommand JrRa,                 4   # 9
        RSPQ_DefineCommand D2G_Cmd_Tex8,         28  # 10
    RSPQ_EndOverlayHeader

    RSPQ_BeginSavedState
D2G_OUTPUT_OFFSET:  .byte 0
                    .align 1
D2G_OFX:            .short 0
D2G_OFY:            .short 0
D2G_TEX_OU:         .short 0
D2G_TEX_OV:         .short 0
                    .align 2
                    .align 3
# Estado de textura mantido pelo RSP (comandos *W): janela na TMEM, imagem de textura, bancos de paleta 1..8
D2G_PAL_KEYS:       .half 0,0,0,0,0,0,0,0     # CLUT de cada banco (0 = vazio)
D2G_TLUT8:          .word 0                   # paleta de 256 cores na TMEM (0 = nenhuma)
D2G_PAL_BASE:       .word 0                   # tabela de paletas RGBA16 (32 bytes por CLUT), endereco fisico
D2G_IMG_L:          .word 0                   # VRAM x < 512
D2G_IMG_R:          .word 0                   # VRAM x >= 512
D2G_IMG_CUR:        .word 0                   # imagem de textura ativa (0 = outra)
D2G_W_PAGE:         .byte 0xFF                # pagina da janela (0xFF = invalida)
D2G_W_U0:           .byte 0
D2G_W_V0:           .byte 0
D2G_PAL_CUR:        .byte 0                   # banco no TILE0 (0 = desconhecido)
D2G_PAL_NEXT:       .byte 0
                    .align 3
    RSPQ_EndSavedState

    .data
    .align 4
    # Vertices no formato de RDPQ_Triangle (rsp_rdpq_tri.inc): XY s13.2, Z/flags (0x3F = dentro), RGBA, ST s10.5, W, 1/W
D2G_VTX_BUFFER:
    .word 0, 0x003F, 0, 0, 0x00010000, 0x00010000, 0, 0
    .word 0, 0x003F, 0, 0, 0x00010000, 0x00010000, 0, 0
    .word 0, 0x003F, 0, 0, 0x00010000, 0x00010000, 0, 0
    .word 0, 0x003F, 0, 0, 0x00010000, 0x00010000, 0, 0
    .align 3

    .bss
    .align 4
D2G_OUTPUT_BUFFER:  .ds.b 0xB0 * 2
    .align 3
PAC_BUF:            .ds.b 64                 # o pacote do jogo, como esta na memoria dele
PAC_COR:            .ds.b 8
PAC_FL:             .ds.b 4

    .text

    #############################################################
    # D2G_Cmd_SetOffset (Command 0, size 8)
    # a1: [31..16: ofx] [15..0: ofy]
    #############################################################
    .func D2G_Cmd_SetOffset
D2G_Cmd_SetOffset:
    sra t0, a1, 16
    sh t0, %lo(D2G_OFX)
    jr ra
    sh a1, %lo(D2G_OFY)
    .endfunc

    #############################################################
    # D2G_Cmd_DrawEnd (Command 6, size 4)
    # Flush pending async triangle DMA and update DP_END.
    #############################################################
    .func D2G_Cmd_DrawEnd
D2G_Cmd_DrawEnd:
    sb zero, %lo(D2G_OUTPUT_OFFSET)
    j RDPQ_Triangle_Send_End
    nop
    .endfunc








    #############################################################
    # Envio: s7 = comando do triangulo (0x0C00 cor, 0x0E00 cor + textura), s4 = vertices
    # D2G_SendTri: triangulo 0-1-2    D2G_SendQuad: triangulos 0-1-2 mais 1-3-2
    # RDPQ_Triangle_Send_Async preserva s4/s7 (usa t0-t6, a0-a3, s3, v0, fp).
    #############################################################
    .func D2G_SendOne
D2G_SendOne:
    move s2, ra
    lbu t7, %lo(D2G_OUTPUT_OFFSET)
    li sp, %lo(RSPQ_Loop)
    move a0, s7
    move a1, s4
    li v0, 2
    jal RDPQ_Triangle_Send_Async
    addi s3, t7, %lo(D2G_OUTPUT_BUFFER)
    xor t7, 0xB0
    jr s2
    sb t7, %lo(D2G_OUTPUT_OFFSET)
    .endfunc

    .func D2G_SendQuad
D2G_SendQuad:
    addiu a2, s4, 0x20
    jal D2G_SendOne
    addiu a3, s4, 0x40
    addiu s4, s4, 0x20          # segundo triangulo: (1, 3, 2) = s4+0x20, s4+0x60, s4+0x40
    addiu a2, s4, 0x40
    j D2G_SendTri2
    addiu a3, s4, 0x20
    .endfunc

    .func D2G_SendTri
D2G_SendTri:
    addiu a2, s4, 0x20
    addiu a3, s4, 0x40
D2G_SendTri2:
    jal D2G_SendOne
    nop
    j RSPQ_Loop
    nop
    .endfunc





    #############################################################
    # Comandos *W: o RSP decide janela de textura, imagem, banco de paleta e perspectiva. A CPU manda o pacote do poligono
    # como ele esta na RAM (XY e UV sem conversao) mais os limites de UV.
    #
    # D2G_Cmd_Resync (14, 16 bytes): a0 bit 0 = esquece as paletas; a1 = tabela de paletas; a2 = VRAM esquerda; a3 = direita
    # A CPU mexeu em TILE0/TMEM/imagem de textura desde o ultimo comando *W: a janela e os descritores sao refeitos.
    #############################################################
    .func D2G_Cmd_Resync
D2G_Cmd_Resync:
    andi t0, a0, 1
    sw a1, %lo(D2G_PAL_BASE)
    sw a2, %lo(D2G_IMG_L)
    sw a3, %lo(D2G_IMG_R)
    sw zero, %lo(D2G_IMG_CUR)
    sw zero, %lo(D2G_TLUT8)
    li t1, 0xFF
    sb t1, %lo(D2G_W_PAGE)
    beqz t0, JrRa
    sb zero, %lo(D2G_PAL_CUR)
    sw zero, %lo(D2G_PAL_KEYS) + 0
    sw zero, %lo(D2G_PAL_KEYS) + 4
    sw zero, %lo(D2G_PAL_KEYS) + 8
    jr ra
    sw zero, %lo(D2G_PAL_KEYS) + 12
    .endfunc

    #############################################################
    # D2G_WinAxis: t8 = inicio do UV, t9 = extensao -> v1 = origem da janela de 64 texels (mesma regra de upload_win)
    #############################################################
    .func D2G_WinAxis
D2G_WinAxis:
    andi v1, t8, 0xE0            # grade de 32 texels, se o quad couber
    add t3, t8, t9               # fim
    addi t4, v1, 64
    bgt t3, t4, 1f
    addi t4, t4, -256
    blez t4, JrRa
    nop
1:  srl v1, t9, 1                # centralizada e alinhada a 16
    add v1, v1, t8
    addi v1, v1, -32
    bgez v1, 2f
    addi t4, v1, -192
    li v1, 0
    li t4, -1
2:  blez t4, 3f
    nop
    li v1, 192
3:  andi v1, v1, 0xF0
    bge t8, v1, 4f
    nop
    andi v1, t8, 0xF0
4:  addi t4, v1, 64
    ble t3, t4, 5f
    addi t4, t3, -49             # (fim - 64 + 15)
    andi v1, t4, 0x1F0
5:  addi t4, v1, -192
    blez t4, JrRa
    nop
    jr ra
    li v1, 192
    .endfunc

    #############################################################
    # D2G_Bind: a1 = pagina (0..31), a2 = CLUT, a3 = umin | vmin | largura | altura, v0 = bit de perspectiva do SOM (0 ou 1 << 19)
    # Monta de uma vez os comandos que faltam (perspectiva, paleta, janela, descritor) e envia num unico DMA. Sem nada a mudar, so compara.
    #############################################################
    .func D2G_Bind
D2G_Bind:
    andi t0, a1, 0x8000          # textura ja presa por D2G_Cmd_Tex8
    bnez t0, JrRa
    move s7, ra
    andi a1, a1, 31
    li s0, %lo(RDPQ_CMD_STAGING)
    li fp, 0                     # fp = 1 depois dos SYNCs deste lote

    # --- paleta: procura o CLUT nos 8 bancos de uma vez
    li t0, %lo(D2G_PAL_KEYS)
    lqv $v01, 0,t0
    mtc2 a2, $v02.e0
    vaddc $v04, vzero, vzero     # zera VCO (o VEQ usa)
    veq $v03, $v01, $v02.e0
    cfc2 t1, COP2_CTRL_VCC
    andi t1, 0xFF
    beqz t1, D2G_PalMiss
    li t2, 1
2:  andi t3, t1, 1
    bnez t3, D2G_PalOk
    srl t1, t1, 1
    b 2b
    addi t2, 1
D2G_PalMiss:
    sw zero, %lo(D2G_TLUT8)
    lbu t3, %lo(D2G_PAL_NEXT)
    addi t2, t3, 1               # banco = 1..8
    andi t4, t2, 7
    sb t4, %lo(D2G_PAL_NEXT)
    sll t4, t3, 1
    sh a2, %lo(D2G_PAL_KEYS)(t4)
    jal D2G_Syncs
    sw zero, %lo(D2G_IMG_CUR)
    lw t0, %lo(D2G_PAL_BASE)
    addi t1, a2, -1
    sll t1, t1, 5
    add t0, t0, t1
    lui t1, 0x3D10               # SET_TEX_IMAGE RGBA16, largura 16
    ori t1, t1, 0x000F
    sw t1, 0x00(s0)
    sw t0, 0x04(s0)
    lui t1, 0x3580               # SET_TILE 7, I4, TMEM 0x100 + banco * 16
    ori t1, t1, 0x4300
    sll t0, t2, 4
    or t1, t1, t0
    sw t1, 0x08(s0)
    lui t1, 0x0708
    ori t1, t1, 0x0200
    sw t1, 0x0C(s0)
    lui t1, 0x3000               # LOAD_TLUT 7, 0..15
    sw t1, 0x10(s0)
    lui t1, 0x0703
    ori t1, t1, 0xC000
    sw t1, 0x14(s0)
    lui t1, 0x2700               # SYNC_PIPE: a imagem de textura pode mudar de novo neste lote
    sw t1, 0x18(s0)
    sw zero, 0x1C(s0)
    addi s0, 0x20
D2G_PalOk:
    lbu t0, %lo(D2G_PAL_CUR)
    beq t0, t2, 3f
    nop
    jal D2G_Syncs
    sb t2, %lo(D2G_PAL_CUR)
    lui t0, 0x3540               # SET_TILE TILE0 CI4, linha 32 bytes, paleta = banco
    ori t0, t0, 0x0800
    sw t0, 0x00(s0)
    sll t0, t2, 20
    sw t0, 0x04(s0)
    addi s0, 8
3:
    # --- janela
    srl t8, a3, 24               # umin
    srl t5, a3, 16
    andi t5, 0xFF                # vmin
    srl t9, a3, 8
    andi t9, 0xFF                # largura
    andi t6, a3, 0xFF            # altura
    lbu t0, %lo(D2G_W_PAGE)
    lbu t1, %lo(D2G_W_U0)
    lbu t2, %lo(D2G_W_V0)
    bne t0, a1, D2G_WinMiss
    sub t1, t8, t1
    bltz t1, D2G_WinMiss
    add t1, t9
    addi t1, -64
    bgtz t1, D2G_WinMiss
    sub t2, t5, t2
    bltz t2, D2G_WinMiss
    add t2, t6
    addi t2, -64
    blez t2, D2G_BindEnd
    nop
D2G_WinMiss:
    jal D2G_WinAxis
    sb a1, %lo(D2G_W_PAGE)
    sb v1, %lo(D2G_W_U0)
    sh v1, %lo(D2G_TEX_OU)
    move t8, t5
    move t9, t6
    jal D2G_WinAxis
    srl s5, v1, 2                # deslocamento da janela em palavras de 16 bits
    sb v1, %lo(D2G_W_V0)
    sh v1, %lo(D2G_TEX_OV)
    andi t0, a1, 15
    sll t0, t0, 6
    add s5, s5, t0               # coluna
    andi t0, a1, 16
    sll t0, t0, 4
    add s6, v1, t0               # linha
    jal D2G_Syncs
    lw t1, %lo(D2G_IMG_L)
    lw t0, %lo(D2G_IMG_CUR)
    beq t0, t1, 5f
    lui t2, 0x3D10               # SET_TEX_IMAGE RGBA16, 1024 por linha
    ori t2, t2, 0x03FF
    sw t2, 0x00(s0)
    sw t1, 0x04(s0)
    addi s0, 8
    sw t1, %lo(D2G_IMG_CUR)
5:  lui t2, 0x3510               # SET_TILE 6 RGBA16, linha de 32 bytes (Tex8 usa outra)
    ori t2, t2, 0x0800
    sw t2, 0x00(s0)
    lui t2, 0x0600
    sw t2, 0x04(s0)
    addi s0, 8
    sll t0, s5, 14               # LOAD_TILE TILE6: (x * 4) << 12 | y * 4
    sll t1, s6, 2
    or t0, t0, t1
    lui t2, 0x3400
    or t2, t2, t0
    sw t2, 0x00(s0)
    lui t2, 0x0603               # TILE6, (x + 16) * 4 - 4, (y + 64) * 4 - 4
    ori t2, t2, 0xC0FC
    add t2, t2, t0
    sw t2, 0x04(s0)
    addi s0, 8
D2G_BindEnd:
    li t0, %lo(RDPQ_CMD_STAGING)
    beq s0, t0, D2G_BindRet
    nop
D2G_BindFlush:
    move s3, s0
    # triangulo anterior: espera o DMA e avisa o RDP antes de acrescentar comandos
1:  mfc0 t0, COP0_DMA_BUSY
    bnez t0, 1b
    sb zero, %lo(D2G_OUTPUT_OFFSET)
    jal RSPQCmd_RdpAppendBuffer
    lw a0, %lo(RDPQ_CURRENT)
    jal RDPQ_Send
    li s4, %lo(RDPQ_CMD_STAGING)
D2G_BindRet:
    jr s7
    nop
    .endfunc

    # SYNC_PIPE + SYNC_TILE + SYNC_LOAD, uma vez por lote (usa t7)
    .func D2G_Syncs
D2G_Syncs:
    bnez fp, JrRa
    lui t7, 0x2700
    sw t7, 0x00(s0)
    sw zero, 0x04(s0)
    lui t7, 0x2800
    sw t7, 0x08(s0)
    sw zero, 0x0C(s0)
    lui t7, 0x2600
    sw t7, 0x10(s0)
    sw zero, 0x14(s0)
    li fp, 1
    jr ra
    addi s0, 0x18
    .endfunc


    #############################################################
    # D2G_Cmd_Tex8 (10, 28 bytes; Tekken 3): prende uma textura de 8 bits no retangulo exato (os poligonos seguintes levam o bit 15 na pagina).
    # w1 paleta de 256 cores; w2 origem u | v; w3 SET_TILE 6; w4 w5 LOAD_TILE; w6 SET_TILE 0
    #############################################################
    .func D2G_Cmd_Tex8
D2G_Cmd_Tex8:
    li s0, %lo(RDPQ_CMD_STAGING)
    li fp, 0
    srl t0, a2, 16
    sh t0, %lo(D2G_TEX_OU)
    sh a2, %lo(D2G_TEX_OV)
    li t0, 0xFF
    sb t0, %lo(D2G_W_PAGE)
    sb zero, %lo(D2G_PAL_CUR)
    jal D2G_Syncs
    lw t0, %lo(D2G_TLUT8)
    beq t0, a1, 1f
    sw a1, %lo(D2G_TLUT8)
    sw zero, %lo(D2G_PAL_KEYS) + 0
    sw zero, %lo(D2G_PAL_KEYS) + 4
    sw zero, %lo(D2G_PAL_KEYS) + 8
    sw zero, %lo(D2G_PAL_KEYS) + 12
    sw zero, %lo(D2G_IMG_CUR)
    lui t1, 0x3D10               # SET_TEX_IMAGE RGBA16, largura 256
    ori t1, t1, 0x00FF
    sw t1, 0x00(s0)
    sw a1, 0x04(s0)
    lui t1, 0x3580               # SET_TILE 7, TMEM 0x100 (metade de cima)
    ori t1, t1, 0x0100
    sw t1, 0x08(s0)
    lui t1, 0x0700
    sw t1, 0x0C(s0)
    lui t1, 0x3000               # LOAD_TLUT 7, 0..255
    sw t1, 0x10(s0)
    lui t1, 0x073F
    ori t1, t1, 0xC000
    sw t1, 0x14(s0)
    lui t1, 0x2700
    sw t1, 0x18(s0)
    sw zero, 0x1C(s0)
    addi s0, 0x20
1:  lw t1, %lo(D2G_IMG_L)
    lw t0, %lo(D2G_IMG_CUR)
    beq t0, t1, 2f
    lui t2, 0x3D10
    ori t2, t2, 0x03FF
    sw t2, 0x00(s0)
    sw t1, 0x04(s0)
    addi s0, 8
    sw t1, %lo(D2G_IMG_CUR)
2:  sw a3, 0x00(s0)
    lui t0, 0x0600
    sw t0, 0x04(s0)
    lw t0, CMD_ADDR(16, 28)
    lw t1, CMD_ADDR(20, 28)
    lw t2, CMD_ADDR(24, 28)
    sw t0, 0x08(s0)
    sw t1, 0x0C(s0)
    sw t2, 0x10(s0)
    sw zero, 0x14(s0)
    addi s0, 0x18
    jal D2G_BindFlush
    move s7, ra
    j RSPQ_Loop
    nop
    .endfunc





    #############################################################
    # PAC_Cmd_Pacote (7, 16 bytes): um poligono do PS1, buscado direto na lista do jogo.
    # a0: bit 0 quadrilatero, 1 cor por canto, 2 textura, 3 sem luz (cor cheia), 4 luz forte (conta de dois passos: 192 do PS1 = 255); a1: endereco fisico da palavra de cor
    # a2: pagina (bit 15 = textura de 8 bits ja presa) | paleta; a3: umin | vmin | largura | altura
    # Palavras do PS1 (a memoria guarda cada palavra ja no valor certo): cor = codigo B G R; XY = y | x; UV = (paleta ou pagina) | v u
    #############################################################
    .func PAC_Cmd_Pacote
PAC_Cmd_Pacote:
    andi s2, a1, 7
    li s4, %lo(PAC_BUF)
    li t0, DMA_SIZE(56, 1)
    jal DMAInAsync
    sub s0, a1, s2
    andi s1, a0, 4               # textura
    sw a0, %lo(PAC_FL)
    beqz s1, 1f
    addiu s2, s2, %lo(PAC_BUF)
    srl a1, a2, 16
    jal D2G_Bind
    andi a2, a2, 0xFFFF
1:  jal DMAWaitIdle
    lw v0, %lo(PAC_FL)
    li s4, %lo(D2G_VTX_BUFFER)
    lh s5, %lo(D2G_OFX)
    lh s6, %lo(D2G_OFY)
    lh s3, %lo(D2G_TEX_OU)
    lh s0, %lo(D2G_TEX_OV)
    andi a0, v0, 1
    addiu a0, a0, 3              # cantos
    li t7, -1                    # cor cheia
    andi t0, v0, 16
    beqz t0, PAC_Cor
    nop
    lui t7, 0xAAAA               # luz forte: 128 do PS1 = 170
    ori t7, t7, 0xAAFF
PAC_Cor:
    andi t0, v0, 8
    bnez t0, PAC_Canto
    luv $v01, 0,s2           # dobra a cor, com teto: 128 do PS1 = 255
    beqz s1, 5f                  # sem textura a cor vale como esta
    vaddc $v02, vzero, vzero
    andi t0, v0, 16
    beqz t0, 6f
    li t1, 0x5555
    mtc2 t1, $v03.e0
    vmudm $v02, $v01, $v03.e0    # um terco
    vadd $v01, $v01, $v02
    j 5f
    nop
6:  vadd $v01, $v01, $v01
5:  li t2, %lo(PAC_COR)
    suv $v01, 0,t2
    lbu t0, %lo(PAC_COR) + 3
    lbu t1, %lo(PAC_COR) + 2
    lbu t2, %lo(PAC_COR) + 1
    sll t0, t0, 24
    sll t1, t1, 16
    or t0, t0, t1
    sll t2, t2, 8
    or t0, t0, t2
    ori t7, t0, 0xFF
PAC_Canto:
    sw t7, 0x08(s4)
    lh t0, 6(s2)                 # x
    lh t1, 4(s2)                 # y
    add t0, t0, s5
    sll t0, t0, 2
    sh t0, 0x00(s4)
    add t1, t1, s6
    sll t1, t1, 2
    beqz s1, 2f
    sh t1, 0x02(s4)
    lbu t2, 11(s2)               # u
    lbu t3, 10(s2)               # v
    sub t2, t2, s3
    sll t2, t2, 5
    addiu t2, t2, 16             # meio texel
    sh t2, 0x0C(s4)
    sub t3, t3, s0
    sll t3, t3, 5
    addiu t3, t3, 16
    sh t3, 0x0E(s4)
    addiu s2, s2, 4
2:  addiu s2, s2, 4
    addiu a0, a0, -1
    andi t0, v0, 2
    beqz a0, PAC_Fim
    addiu s4, s4, 0x20
    beqz t0, PAC_Canto           # cor unica: a palavra seguinte ja e um XY
    nop
    j PAC_Cor
    addiu s2, s2, 4
PAC_Fim:
    andi t0, v0, 1
    sll t1, s1, 7                # 0x0C00, mais 0x0200 com textura
    li s4, %lo(D2G_VTX_BUFFER)
    bnez t0, D2G_SendQuad
    ori s7, t1, 0x0C00
    j D2G_SendTri
    nop
    .endfunc

RDPQ_Triangle_Cull:
RDPQ_Triangle_Clip:
    jr ra
    nop

#include <rsp_rdpq.inc>
