#ifndef RPC_PRIVATE_H
#define RPC_PRIVATE_H
#include "sif.h"

/* Private packet and table names are ours. Each wire packet occupies one cache line. */
enum {
    RPC_PACKETS = 32, RPC_BUSY = 1, RPC_INDEXED = 4, RPC_SLOT_SHIFT = 16,
    RPC_NO_PACKET = -1, RPC_SEND_FAILED = -2, RPC_NO_SEMA = -3
};
#define RPC_END   (SIF_SYSTEM | 8)
#define RPC_BIND  (SIF_SYSTEM | 9)
#define RPC_CALL  (SIF_SYSTEM | 10)
#define RPC_RDATA (SIF_SYSTEM | 12)

typedef struct {
    sceSifCmdHdr hdr;
    unsigned int rid;
    void *paddr;
    unsigned int pid;
    void *client;
    union {
        struct {
            unsigned int id;
        } bind;
        struct {
            unsigned int fno;
            int size;
            void *receive;
            int rsize, rmode;
            sceSifServeData *serve;
        } call;
        struct {
            void *src, *dest;
            int size;
        } copy;
        struct {
            unsigned int command;
            sceSifServeData *serve;
            void *buff, *cbuff;
        } end;
        unsigned int payload[8];
    } u;
} RpcPacket;

typedef struct {
    unsigned int pid;
    RpcPacket *packets;
    int count;
    int reserved[2];
    RpcPacket *replies;
    int nreplies;
    RpcPacket *indexed;
    int nindexed, next;
    sceSifQueueData *queues;
} RpcTable;
#endif
