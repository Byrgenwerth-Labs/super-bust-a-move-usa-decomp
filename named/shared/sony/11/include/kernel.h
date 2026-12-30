#ifndef KERNEL_H
#define KERNEL_H

/* Types and field names from the game's include/types.h. */
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef int long128 __attribute__((mode(TI)));
typedef unsigned int u_long128 __attribute__((mode(TI)));
struct ThreadParam {
    int status;
    void *entry;
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr;
    u_int option;
    int waitType;
    int waitId;
    int wakeupCount;
};
struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    u_int attr;
    u_int option;
};

#define NULL ((void *)0)
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))
#define CACHE_LINE 64
#define BIND_DELAY 0x100000

/* EE memory-mapped register addresses and bit masks . */
#define INTC_STAT_PORT ((u_int *)0x1000f000)
#define INTC_VBLANK_S 4
#define SIO_ISR_PORT ((u_int *)0x1000f130)
#define SIO_TXFIFO (*(u_char *)0x1000f180)
#define SIO_TX_FULL 0x8000
#define D_STAT ((u_int *)0x1000e010)
#define D_STAT_CIS5 0x20
#define D5_CHCR ((u_int *)0x1000c000)
#define DMA_STR 0x100
#define DMAC_SIF0 5

#define WRITE_HW(port, value) \
    __asm__("sw %z0,0(%1)" : : "rJ"((u_int)(value)), "r"(port) : "memory")
#define PUSH_Q(port, value) \
    __asm__("sq %0,0(%1)" : : "r"(value), "r"(port) : "memory")

/* Sample an EE hardware register with a single load (inline assembly helper ). */
static __inline__ u_int readEEReg(const u_int *addr)
{
    u_int value;
    __asm__("lw %0,0(%1)" : "=&r"(value) : "r"(addr), "m"(*addr) : "memory");
    return value;
}

/* EE COP0 Status and interrupt control are inline assembly. */
#define STATUS_EIE 0x10000
#define READ_EIE(enabled) \
    ({ u_int mask; \
       __asm__("mfc0 %0, $12\n\tli %1, %2" \
               : "=r"(enabled), "=r"(mask) : "i"(STATUS_EIE) : "memory"); \
       (enabled) &= mask; })
#define DI() __asm__( \
    ".set push\n\t.set noreorder\n\tlui $3, 1\n\t.p2align 3\n" \
    "1: di\n\tsync.p\n\tmfc0 $2, $12\n\tand $2, $2, $3\n\t" \
    "nop\n\tbnez $2, 1b\n\tnop\n\t.set pop" : : : "$2", "$3", "memory")
#define EI() __asm__("ei" : : : "memory")

/* Our union for 8-byte EE varargs save-area slots used by _printf. */
typedef union {
    long l;
    u_long ul;
    int i;
    u_int ui;
    short s;
    u_short us;
    char c;
    float f;
    char *p;
} PrintArg;
typedef PrintArg *PrintArgs;

int AddDmacHandler(int channel, int (*handler)(int), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);

int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int WaitSema(int id);
int iSignalSema(int id);
int iWakeupThread(int id);
int _iWakeupThread(int id);
int iReferThreadStatus(int id, struct ThreadParam *param);
int iSuspendThread(int id);
int iResumeThread(int id);
int RotateThreadReadyQueue(int priority);
void FlushCache(int operation);
void SetVSyncFlag(int *flag, long *csr);
void VSync(void);
long VSync2(void);
char *EndOfHeap(void);
void *sbrk(int incr);
int *__errno(void);
void *memcpy(void *dst, const void *src, u_int n);
char *strncpy(char *dst, const char *src, u_int n);
int printf(const char *format, ...);
void kprintf(const char *format, ...);
void scePrintf(const char *format, ...);
void kputs(const char *s);
int Deci2Call(int request, u_int *args);
#endif
