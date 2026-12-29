#ifndef KIT_LIBSN
#define KIT_LIBSN
/* arquivos do PC pelo kit de desenvolvimento da SN: no console final nunca funcionavam. Aqui tambem nao */
static inline int PCinit(void) { return -1; } static inline int PCopen(char *n, int f, int p) { return -1; } static inline int PCcreat(char *n, int p) { return -1; } static inline int PClseek(int f, int o, int m) { return -1; }
static inline int PCread(int f, char *b, int n) { return -1; } static inline int PCwrite(int f, char *b, int n) { return -1; } static inline int PCclose(int f) { return -1; }
#define pollhost() ((void)0)
#endif
