#ifndef KIT_LIBMCX
#define KIT_LIBMCX
/* PocketStation: nao existe no N64. Todo pedido e aceito e termina em McxErrNoCard */
enum { McxErrSuccess, McxErrNoCard, McxErrInvalid, McxErrNewCard }; enum { McxSyncNone = -1, McxSyncRun, McxSyncFin };
enum { McxFuncGetApl = 1, McxFuncExecApl = 2, McxFuncGetTime = 3, McxFuncGetMem = 4, McxFuncSetMem = 5, McxFuncShowTrans = 6, McxFuncHideTrans = 7, McxFuncCurrCtrl = 8, McxFuncSetLED = 9, McxFuncGetSerial = 10, McxFuncExecFlag = 11, McxFuncAllInfo = 12, McxFuncFlashAcs = 13, McxFuncReadDev = 14, McxFuncWriteDev = 15, McxFuncGetUIFS = 16, McxFuncSetUIFS = 17, McxFuncSetTime = 18, McxFuncCardType = 19 };
void McxStartCom(void), McxStopCom(void); int McxSync(int modo, long *c, long *r);
int McxGetApl(int p, int *n);
int McxExecApl(int p, int n, long a);
int McxGetTime(int p, unsigned char *t);
int McxGetMem(int p, unsigned char *d, unsigned o, unsigned n);
int McxSetMem(int p, unsigned char *d, unsigned o, unsigned n);
int McxShowTrans(int p, int dir, int t);
int McxHideTrans(int p);
int McxCurrCtrl(int p, int s, int i, int l);
int McxSetLED(int p, int m);
int McxGetSerial(int p, unsigned long *s);
int McxExecFlag(int p, int b, int e);
int McxAllInfo(int p, unsigned char *s);
int McxFlashAcs(int p, int m);
int McxReadDev(int p, int dev, unsigned char *a, unsigned char *d);
int McxWriteDev(int p, int dev, unsigned char *a, unsigned char *d);
int McxGetUIFS(int p, unsigned char *d);
int McxSetUIFS(int p, unsigned char *d);
int McxSetTime(int p, unsigned char *t);
int McxCardType(int p);
#endif
