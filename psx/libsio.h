#ifndef KIT_LIBSIO
#define KIT_LIBSIO
/* porta serial do kit de desenvolvimento: nao existe aqui */
long AddSIO(int b), DelSIO(void), _sio_control(unsigned long c, unsigned long a, unsigned long p); int Sio1Callback(void (*f)());
#endif
