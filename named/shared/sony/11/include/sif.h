#ifndef SIF_H
#define SIF_H
#include "kernel.h"

/* Interfaces and types preserved by the game's types.h and library.h. */
struct _sif_rpc_data {
    void *paddr;
    unsigned int pid;
    int tid;
    unsigned int mode;
};
typedef struct _sif_rpc_data sceSifRpcData;
typedef void (*sceSifEndFunc)();
struct _sif_client_data {
    struct _sif_rpc_data rpcd;
    unsigned int command;
    void *buff;
    void *cbuff;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
};
typedef struct _sif_client_data sceSifClientData;
struct _sif_receive_data {
    struct _sif_rpc_data rpcd;
    void *src;
    void *dest;
    int size;
};
typedef struct _sif_receive_data sceSifReceiveData;
typedef void *(*sceSifRpcFunc)();
struct _sif_serve_data {
    unsigned int command;
    sceSifRpcFunc func;
    void *buff;
    int size;
    sceSifRpcFunc cfunc;
    void *cbuff;
    int csize;
    sceSifClientData *client;
    void *paddr;
    unsigned int fno;
    void *receive;
    int rsize;
    int rmode;
    unsigned int rid;
    struct _sif_serve_data *link;
    struct _sif_serve_data *next;
    struct _sif_queue_data *base;
};
typedef struct _sif_serve_data sceSifServeData;
struct _sif_queue_data {
    int key;
    int active;
    struct _sif_serve_data *link;
    struct _sif_serve_data *start;
    struct _sif_serve_data *end;
    struct _sif_queue_data *next;
};
typedef struct _sif_queue_data sceSifQueueData;
typedef struct {
    unsigned int epc;
    unsigned int gp;
    unsigned int sp;
    unsigned int dummy;
} sceExecData;
typedef struct {
    unsigned int data;
    unsigned int addr;
    unsigned int size;
    unsigned int mode;
} sceSifDmaData;
typedef struct {
    unsigned int psize : 8;
    unsigned int dsize : 24;
    unsigned int daddr;
    unsigned int fcode;
    unsigned int opt;
} sceSifCmdHdr;
typedef void (*sceSifCmdHandler)();
typedef struct {
    sceSifCmdHandler func;
    void *data;
} sceSifCmdData;
typedef struct {
    sceSifCmdHdr chdr;
    void *newaddr;
} sceSifCmdCSData;
typedef struct {
    sceSifCmdHdr chdr;
    int rno;
    unsigned int value;
} sceSifCmdSRData;
typedef struct {
    sceSifCmdHdr chdr;
    int size;
    int flag;
    char arg[80];
} sceSifCmdResetData;

/* Our name for the SIF command subsystem state table. */
typedef struct {
    void *pktbuf;
    void *unused;
    void *iopbuf;
    sceSifCmdData *sys_cmd;
    int nr_sys_cmd;
    sceSifCmdData *usr_cmd;
    int nr_usr_cmd;
    unsigned int *sregs;
} SifCmdTable;

#define SIF_NOWAIT 1
#define SIF_NOWBDC 2
#define SIF_SYSTEM 0x80000000
#define SIF_CMD_CHANGE_ADDR (SIF_SYSTEM | 0)
#define SIF_CMD_SET_SREG (SIF_SYSTEM | 1)
#define SIF_INIT_CMD (SIF_SYSTEM | 2)
#define SIF_REG_SUBADDR 2
#define SIF_REG_SMFLAG 4
#define SIF_ALIVE 0x10000
#define SIF_READY 0x20000
#define SIF_STAT_CMDINIT 0x20000
#define SIF_DMA_CMD 0x44
#define SIF_CMD_ADDR (SIF_SYSTEM | 0)
#define SIF_RPC_ADDR (SIF_SYSTEM | 2)
#define SIF_RESET (SIF_SYSTEM | 3)
#define SIF_RESET_ARG_SIZE 80

void sceSifInitRpc(unsigned int mode);
void sceSifExitRpc(void);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode,
                  void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param);
int sceSifCheckStatRpc(sceSifRpcData *rpcd);
void sceSifWriteBackDCache(const void *addr, int size);
void sceSifStopDma(void);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
unsigned int isceSifSetDma(sceSifDmaData *data, int n);
void sceSifSetDChain(void);
void isceSifSetDChain(void);
unsigned int sceSifGetReg(unsigned int reg);
void sceSifSetReg(unsigned int reg, unsigned int value);
unsigned int sceSifGetSreg(int reg);
void sceSifInitCmd(void);
void sceSifExitCmd(void);
void sceSifAddCmdHandler(unsigned int code, sceSifCmdHandler func, void *arg);
unsigned int sceSifSendCmd(unsigned int code, void *packet, int size, void *src, void *dest, int len);
unsigned int isceSifSendCmd(unsigned int code, void *packet, int size, void *src, void *dest, int len);
/* Names and  (iopheap.c). */
enum {
    HEAP_PATH = 252,
    HEAP_WORDS = 16
};

typedef struct {
    void *load_addr;
    char name[HEAP_PATH];
} _sceLoadIHData;

int sceSifInitIopHeap(void);
int sceSifLoadIopHeap(const char *name, void *addr);
int sceSifLoadFileReset(void);
int sceSifSetIopAddr(void *addr, const void *data, u_int type);
int sceSifResetIop(const char *arg, int flag);
int sceSifRebootIop(char *image);
#endif
