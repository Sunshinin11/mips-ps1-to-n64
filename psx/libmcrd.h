#ifndef KIT_LIBMCRD
#define KIT_LIBMCRD
/* libmcrd do PS1 (memory card de alto nivel) -> sistema/mcrd64.c, no Controller Pak. chan: 0x00 = controle 1, 0x10 = controle 2 */
#include "libapi.h"
enum { McErrNone, McErrCardNotExist, McErrCardInvalid, McErrNewCard, McErrNotFormat, McErrFileNotExist, McErrAlreadyExist, McErrBlockFull };
enum { McFuncExist = 1, McFuncAccept, McFuncReadFile, McFuncWriteFile, McFuncReadData, McFuncWriteData };
#ifndef O_RDONLY
#define O_RDONLY 1
#define O_WRONLY 2
#define O_RDWR 3
#endif
#define O_CREATE 0x200
typedef void (*MemCB)(unsigned long cmds, unsigned long result);
void MemCardInit(long v), MemCardEnd(void), MemCardStart(void), MemCardStop(void); long MemCardExist(long c), MemCardAccept(long c), MemCardSync(long modo, long *cmd, long *res); MemCB MemCardCallback(MemCB f);
long MemCardOpen(long c, char *n, long modo), MemCardReadData(unsigned long *d, long o, long n), MemCardWriteData(unsigned long *d, long o, long n); void MemCardClose(void);
long MemCardReadFile(long c, char *f, unsigned long *d, long o, long n), MemCardWriteFile(long c, char *f, unsigned long *d, long o, long n), MemCardCreateFile(long c, char *f, long blocos), MemCardDeleteFile(long c, char *f), MemCardFormat(long c), MemCardUnformat(long c);
long MemCardGetDirentry(long c, char *nome, struct DIRENTRY *d, long *n, long o, long max);
#endif
