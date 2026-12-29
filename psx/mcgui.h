#ifndef KIT_MCGUI
#define KIT_MCGUI
/* tela pronta de memory card. Aqui nao ha tela: McGuiSave e McGuiLoad gravam e leem direto no cartao do controle 1, com o nome dado pelo jogo */
typedef struct { short mode; signed char scrollDirect, scrollSpeed; unsigned long *timadr; } sMcGuiBg; typedef struct { char file[21], title[65], frame, block; unsigned long *iconAddr, *dataAddr; int dataBytes; } sMcGuiCards;
typedef struct { volatile unsigned char *buf[2]; struct { int flag; unsigned long BUTTON_OK, BUTTON_CANCEL; } type1, type2, type3, type4; } sMcGuiController; typedef struct { char type; unsigned char r, g, b; } sMcGuiCursor;
typedef struct { int MVOL, isReverb, reverbType, reverbDepth; struct { int isbgm; unsigned long *seq, *vh, *vb; int SVOL; } bgm; struct { int isse; unsigned long *vh, *vb; int vol, prog, TONE_OK, TONE_CANCEL, TONE_CURSOR, TONE_ERROR; } se; } sMcGuiSnd; typedef struct { unsigned long *addr; } sMcGuiTexture;
typedef struct McGuiEnv { sMcGuiCards cards; sMcGuiBg bg; sMcGuiController controller; sMcGuiSnd sound; sMcGuiTexture texture; sMcGuiCursor cursor; } McGuiEnv;
int McGuiSave(McGuiEnv *e), McGuiLoad(McGuiEnv *e), McGuiSetExternalFont(McGuiEnv *e, int m);      /* 0 = certo, CARTAO_* = nao deu */
#endif
