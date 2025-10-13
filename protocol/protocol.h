#ifndef __PROTOCOL_H__
#define __PROTOCOL_H__

#include <stdint.h>
#include "kfifo.h"

#define PROTO_HEAD_SOF      0x5A
#define PROTO_PRE_HEAD_SIZE 4
#define PROTO_HEAD_CRC_SIZE 8

typedef int (*proto_data_send)(uint8_t *data, uint16_t len);
typedef int (*proto_cmd_handler)(uint8_t *data, uint16_t len, uint8_t packet_src);

#pragma pack(push, 1)

typedef struct {
    uint8_t packet_type: 2;
    uint8_t packet_src : 4;
    uint8_t reserved   : 2;
} pack_attr_t;

typedef struct {
    uint8_t  sof;
    uint16_t len;
    uint8_t  crc;
} data_frame_head_t;

typedef struct {
    uint8_t     sof;
    uint16_t    len;
    uint8_t     crc;
    uint8_t     router;
    pack_attr_t attr;
    uint8_t     seq;
    uint8_t     data[0];
} data_frame_t;

typedef struct {
    const char       *name;
    uint16_t          chan_id;
    uint8_t          *fifo_buf;
    uint16_t          fifo_size;
    fifo_t            fifo;
    proto_data_send   send_cb;
    proto_cmd_handler cmd_handler;
    uint8_t           unpack_step;
    data_frame_head_t header;
} proto_channel_t;

typedef struct proto_channel_list {
    proto_channel_t *chan;
    struct proto_channel_list *next;
} proto_channel_list_t;

#pragma pack(pop)

#define PROTO_CHANNEL_LIST_DEFINE(list, channel) \
    static proto_channel_list_t list = {&channel, NULL};

/* extend funtion for router */
int proto_send_with_router(uint8_t *data, uint16_t len, uint8_t packet_src, uint8_t router);

int proto_send(uint8_t *data, uint16_t len, uint8_t packet_src);
int proto_chan_recv(uint16_t channel_id, const uint8_t *data, uint16_t len);
void proto_data_unpack(void);
int proto_channel_register(proto_channel_list_t *chan_in);

#endif /* __PROTOCOL_H__ */
