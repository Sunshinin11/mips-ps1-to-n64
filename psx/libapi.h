#ifndef KIT_LIBAPI
#define KIT_LIBAPI
/* BIOS do PS1. O memory card vai para o Controller Pak: nos arquivos do jogo que salvam, defina KIT_CARTAO antes de incluir */
#include <stdint.h>
#include <stdbool.h>
typedef struct { char name[20]; int32_t attr, size; void *next; int32_t head; char system[4]; } DIRENTRY;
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
/* interrupcoes, eventos e linhas de execucao do PS1 nao existem aqui: as chamadas de preparo nao fazem nada */
static inline void EnterCriticalSection(void) {} static inline void ExitCriticalSection(void) {} static inline void InitCARD(int a) {} static inline void StartCARD(void) {} static inline void StopCARD(void) {} static inline void _bu_init(void) {} static inline void FlushCache(void) {}
#ifdef KIT_CARTAO
#define open bu_open
#define lseek bu_lseek
#define read bu_read
#define write bu_write
#define close bu_close
#define erase bu_erase
#define format bu_format
#define firstfile bu_firstfile
#define nextfile bu_nextfile
#endif
#endif
