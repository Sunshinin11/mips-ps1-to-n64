#ifndef KIT_LIBCOMB
#define KIT_LIBCOMB
/* cabo de ligacao entre dois PS1: o N64 nao tem. As funcoes existem e respondem "nada ligado" */
long _comb_control(unsigned long c, unsigned long a, unsigned long p); void AddCOMB(void), DelCOMB(void), ChangeClearSIO(long v);
#define CombAsyncRequest(p) _comb_control(0, 6, (p))
#define CombBytesRemaining(p) _comb_control(0, 5, (p))
#define CombBytesToRead() _comb_control(0, 5, 1)
#define CombBytesToWrite() _comb_control(0, 5, 0)
#define CombCancelRead() _comb_control(2, 3, 0)
#define CombCancelWrite() _comb_control(2, 2, 0)
#define CombControlStatus() _comb_control(0, 1, 0)
#define CombCTS() _comb_control(3, 1, 0)
#define CombGetBPS() _comb_control(0, 3, 0)
#define CombGetMode() _comb_control(0, 2, 0)
#define CombGetPacketSize() _comb_control(0, 4, 0)
#define CombReset() _comb_control(2, 0, 0)
#define CombResetError() _comb_control(2, 1, 0)
#define CombResetVBLANK() _comb_control(5, 0, 0)
#define CombSetBPS(p) _comb_control(1, 3, (p))
#define CombSetControl(p) _comb_control(1, 1, (p))
#define CombSetMode(p) _comb_control(1, 2, (p))
#define CombSetPacketSize(p) _comb_control(1, 4, (p))
#define CombSetRTS() _comb_control(3, 0, 1)
#define CombSioStatus() _comb_control(0, 0, 0)
#define CombWaitCallback(f) _comb_control(4, 0, (unsigned long)(f))
#endif
