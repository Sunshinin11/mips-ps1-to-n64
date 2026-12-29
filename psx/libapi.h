#ifndef KIT_LIBAPI
#define KIT_LIBAPI
/* BIOS do PS1 -> sistema/. O memory card vai para o Controller Pak: nos arquivos do jogo que salvam, defina KIT_CARTAO antes de incluir (ou KIT_CARTAO no projeto todo) */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
typedef struct DIRENTRY { char name[20]; int32_t attr, size; struct DIRENTRY *next; int32_t head; char system[4]; } DIRENTRY;
int bu_open(const char *n, int modo);
int bu_lseek(int f, int o, int m);
int bu_read(int f, void *d, int n);
int bu_write(int f, const void *d, int n);
int bu_close(int f);
int bu_erase(const char *n);
int bu_format(const char *n);
DIRENTRY *bu_nextfile(DIRENTRY *d);
DIRENTRY *bu_firstfile(const char *n, DIRENTRY *d);
extern int bu64_erro;
struct XF_HDR { char key[8]; unsigned long text, data; }; struct EXEC { unsigned long pc0, gp0, t_addr, t_size, d_addr, d_size, b_addr, b_size, s_addr, s_size, sp, fp, gp, ret, base; };
/* linhas de execucao: sistema/tarefa64.c. A troca so acontece quando o jogo chama ChangeTh */
struct TCB { long status, mode; unsigned long reg[40]; long system[6]; }; struct TCBH { struct TCB *entry; long flag; }; struct ToT { unsigned long *head; long size; };
long OpenTh(long (*f)(void), unsigned long sp, unsigned long gp); int CloseTh(long t), ChangeTh(long t); unsigned long GetGp(void), GetSp(void);
/* eventos e contadores: sistema/bios64.c. bios64_passo: uma vez por quadro (VSync ja chama) */
long OpenEvent(unsigned long cl, long esp, long modo, long (*f)(void)), CloseEvent(long d), EnableEvent(long d), DisableEvent(long d), TestEvent(long d), WaitEvent(long d);
void DeliverEvent(unsigned long cl, long esp), UnDeliverEvent(unsigned long cl, long esp), bios64_passo(void);
long SetRCnt(unsigned long c, unsigned long alvo, long modo), GetRCnt(unsigned long c), StartRCnt(unsigned long c), StopRCnt(unsigned long c), ResetRCnt(unsigned long c);
long _card_info(long c), _card_load(long c), _card_clear(long c), _card_status(long d), _card_wait(long d), _card_chan(void); void _new_card(void);
long _card_auto(long v), _card_write(long c, long b, unsigned char *d), _card_read(long c, long b, unsigned char *d), _card_format(long c);
long LoadTest(char *n, struct EXEC *e), Load(char *n, struct EXEC *e), Exec(struct EXEC *e, long c, char **v); void LoadExec(char *n, unsigned long s, unsigned long t);
static inline void InitHeap(unsigned long *p, unsigned long n) {}      /* malloc e o do N64, com a memoria que sobra acima do programa */
static inline long SetConf(unsigned long ev, unsigned long tcb, unsigned long sp) { return 1; } static inline void GetConf(unsigned long *ev, unsigned long *tcb, unsigned long *sp) { *ev = 16; *tcb = 4; *sp = 0x801FFF00; } static inline void SetMem(unsigned long n) {} static inline unsigned long SetSp(unsigned long n) { return n; }
static inline unsigned long GetSr(void) { return 0x40000401; } static inline unsigned long GetCr(void) { return 0; } static inline long GetSysSp(void) { return 0; } static inline void Exception(void) {} static inline void ReturnFromException(void) {} static inline long closeTh(unsigned long t) { return CloseTh(t); }
static inline int _get_errno(void) { return bu64_erro; } static inline int _get_error(int f) { return bu64_erro; } static inline void EnablePAD(void) {} static inline void DisablePAD(void) {} static inline long undelete(char *n) { return 0; }
int PAD_init(int t, void *b), PAD_dr(void); void SystemError(char c, long n), _boot(void); unsigned long Krom2RawAdd(unsigned short s), Krom2RawAdd2(unsigned short s); int bu_rename(const char *a, const char *b), bu_ioctl(int f, int c, int a);
#define DescRC 0xF2000000
#define RCntCNT0 (DescRC | 0)
#define RCntCNT1 (DescRC | 1)
#define RCntCNT2 (DescRC | 2)
#define RCntCNT3 (DescRC | 3)
#define SwCARD 0xF4000001
#define HwCARD 0xF0000011
#define EvSpINT 2
#define EvSpIOE 4
#define EvSpTIMOUT 0x100
#define EvSpNEW 0x2000
#define EvSpERROR 0x8000
#define EvMdINTR 0x1000
#define EvMdNOINTR 0x2000
#define RCntMdINTR 0x1000
#define RCntMdNOINTR 0x2000
#define RCntMdSC 1
#define RCntMdSP 0
#define RCntMdFR 0
#define RCntMdGATE 0x10
/* nada interrompe o jogo aqui: as chamadas de preparo nao fazem nada */
static inline long EnterCriticalSection(void) { return 1; } static inline void ExitCriticalSection(void) {} static inline void SwEnterCriticalSection(void) {} static inline void SwExitCriticalSection(void) {}
static inline void InitCARD(int a) {} static inline void StartCARD(void) {} static inline void StopCARD(void) {} static inline void _bu_init(void) {} static inline void FlushCache(void) {} static inline void ChangeClearPAD(int a) {} static inline void ChangeClearRCnt(int a, int b) {} static inline void _96_remove(void) {} static inline void _96_init(void) {}
#ifdef KIT_CARTAO
#define open bu_open
#define lseek bu_lseek
#define read bu_read
#define write bu_write
#define close bu_close
#define erase bu_erase
#define delete bu_erase
#define format bu_format
#define firstfile bu_firstfile
#define nextfile bu_nextfile
#define rename bu_rename
#define ioctl bu_ioctl
#endif
#endif
