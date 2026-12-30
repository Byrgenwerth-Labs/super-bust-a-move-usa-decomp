/* sifrpc.c, libkernl1530. */
#include "rpc_private.h"

static int _sceSifInitCheck = 0;
static RpcTable _data_table;
static RpcPacket _packet_buffer[RPC_PACKETS] __attribute__((aligned(64)));
static RpcPacket _free_buffer[RPC_PACKETS] __attribute__((aligned(64)));
static RpcPacket _free_buffer2[RPC_PACKETS] __attribute__((aligned(64)));

static void _request_end(RpcPacket *packet, RpcTable *table);
extern void _request_bind();
extern void _request_call();
extern void _request_rdata();
extern void _sceRpcFreePacket(void *packet);

/* Initialize the SIF RPC packet tables, register system command handlers, and sync with IOP. */
void sceSifInitRpc(unsigned int mode)
{
    if (_sceSifInitCheck) {
        return;
    }
    _sceSifInitCheck = 1;
    sceSifInitCmd();

    DI();
    _data_table.packets = UNCACHED(_packet_buffer);
    _data_table.count = RPC_PACKETS;
    _data_table.reserved[0] = 0;
    _data_table.reserved[1] = 0;
    _data_table.replies = UNCACHED(_free_buffer);
    _data_table.nreplies = RPC_PACKETS;
    _data_table.indexed = UNCACHED(_free_buffer2);
    _data_table.nindexed = RPC_PACKETS;
    _data_table.next = 0;
    _data_table.pid = 1;
    sceSifAddCmdHandler(RPC_END, _request_end, &_data_table);
    sceSifAddCmdHandler(RPC_BIND, _request_bind, &_data_table);
    sceSifAddCmdHandler(RPC_CALL, _request_call, &_data_table);
    sceSifAddCmdHandler(RPC_RDATA, _request_rdata, &_data_table);
    EI();

    if (sceSifGetReg(SIF_INIT_CMD)) {
        return;
    }
    {
        RpcPacket *p = &_packet_buffer[1];
        p->hdr.opt = 1;
        sceSifSendCmd(SIF_INIT_CMD, p, sizeof(p->hdr), NULL, NULL, 0);
    }
    while (!sceSifGetSreg(0)) {
    }
    sceSifSetReg(SIF_INIT_CMD, 1);
}

/* Reserve a packet under interrupt exclusion and give it a new sequence number. */
static RpcPacket *_sceRpcGetPacket(RpcTable *table)
{
    RpcPacket *packet;
    int i;
    unsigned int pid;

    DI();
    packet = table->packets;
    for (i = 0; i < table->count; i++, packet++) {
        if (!(packet->rid & RPC_BUSY)) {
            packet->rid = (i << RPC_SLOT_SHIFT) | RPC_INDEXED | RPC_BUSY;
            if (++table->pid == 1) {
                pid = table->pid++;
            } else {
                pid = table->pid;
            }
            packet->pid = pid;
            packet->paddr = packet;
            EI();
            return packet;
        }
    }
    EI();
    return NULL;
}

/* Handle an RPC completion notification from the IOP and wake any waiting thread. */
static void _request_end(RpcPacket *packet, RpcTable *table)
{
    sceSifClientData *client;
    sceSifRpcData *rpc;

    switch (packet->u.end.command) {
    case RPC_RDATA:
        break;
    case RPC_CALL:
        client = packet->client;
        if (client->func) {
            client->func(client->para);
        }
        break;
    case RPC_BIND:
        client = packet->client;
        client->serve = packet->u.end.serve;
        client->buff = packet->u.end.buff;
        client->cbuff = packet->u.end.cbuff;
        break;
    }
    rpc = packet->client;
    if (rpc->tid >= 0) {
        iSignalSema(rpc->tid);
    }
    _sceRpcFreePacket(rpc->paddr);
    rpc->paddr = NULL;
}

/* Request a copy from the other processor's memory. */
int sceSifGetOtherData(sceSifReceiveData *client, void *src, void *dest, int size, unsigned int mode)
{
    RpcPacket *packet;
    struct SemaParam sema;

    packet = _sceRpcGetPacket(&_data_table);
    if (!packet) {
        return RPC_NO_PACKET;
    }
    client->rpcd.paddr = packet;
    client->rpcd.pid = packet->pid;
    packet->u.copy.src = src;
    packet->u.copy.dest = dest;
    packet->u.copy.size = size;
    packet->paddr = packet;
    packet->client = client;
    if (!(mode & SIF_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            return RPC_NO_SEMA;
        }
        if (!sceSifSendCmd(RPC_RDATA, packet, sizeof(*packet), NULL, NULL, 0)) {
            return RPC_SEND_FAILED;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    } else {
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_RDATA, packet, sizeof(*packet), NULL, NULL, 0)) {
            return RPC_SEND_FAILED;
        }
    }
    return 0;
}

/* Ask the other processor for the server and its transfer buffers. */
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode)
{
    RpcPacket *packet;
    struct SemaParam sema;

    client->command = 0;
    client->serve = NULL;
    packet = _sceRpcGetPacket(&_data_table);
    if (!packet) {
        return RPC_NO_PACKET;
    }
    client->rpcd.paddr = packet;
    client->rpcd.pid = packet->pid;
    packet->u.bind.id = id;
    packet->paddr = packet;
    packet->client = client;
    if (!(mode & SIF_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            return RPC_NO_SEMA;
        }
        if (!sceSifSendCmd(RPC_BIND, packet, sizeof(*packet), NULL, NULL, 0)) {
            return RPC_SEND_FAILED;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    } else {
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_BIND, packet, sizeof(*packet), NULL, NULL, 0)) {
            return RPC_SEND_FAILED;
        }
    }
    return 0;
}

/* Submit an RPC, requesting a completion interrupt for a waiter or a callback. */
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode,
                  void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param)
{
    RpcPacket *packet;
    struct SemaParam sema;

    packet = _sceRpcGetPacket(&_data_table);
    if (!packet) {
        return RPC_NO_PACKET;
    }
    client->rpcd.paddr = packet;
    client->rpcd.pid = packet->pid;
    client->func = end;
    client->para = end_param;
    packet->u.call.fno = function;
    packet->u.call.size = ssize;
    packet->u.call.receive = receive;
    packet->u.call.rsize = rsize;
    packet->paddr = packet;
    packet->client = client;
    packet->u.call.serve = client->serve;
    if (!(mode & SIF_NOWBDC)) {
        if (ssize > 0) {
            sceSifWriteBackDCache(send, ssize);
        }
        if (rsize > 0 && send != receive) {
            sceSifWriteBackDCache(receive, rsize);
        }
    }
    if (mode & SIF_NOWAIT) {
        if (!end) {
            packet->u.call.rmode = 0;
        } else {
            packet->u.call.rmode = 1;
        }
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_CALL, packet, sizeof(*packet), send, client->buff, ssize)) {
            return RPC_SEND_FAILED;
        }
    } else {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            return RPC_NO_SEMA;
        }
        packet->u.call.rmode = 1;
        if (!sceSifSendCmd(RPC_CALL, packet, sizeof(*packet), send, client->buff, ssize)) {
            return RPC_SEND_FAILED;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    }
    return 0;
}
