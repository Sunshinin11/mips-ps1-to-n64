int entrada(volatile int *recado, char **v) __attribute__((section(".text.0"))); int entrada(volatile int *recado, char **v) { *recado += 1; return 1234; }
