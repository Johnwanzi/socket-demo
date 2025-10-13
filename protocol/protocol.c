#include "kfifo.h"
#include "crc8.h"
#include "proto_config.h"
#include "protocol.h"

#ifdef __GNUC__
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif

#ifndef PROTO_FRAME_MAX_LEN
#define PROTO_FRAME_MAX_LEN 300
#endif

// frame resend configuration
#ifndef PROTO_FRAME_CACHE_NUM
#define PROTO_FRAME_CACHE_NUM 10
#endif

#ifndef PROTO_FRAME_CACHE_TIMEOUT_MS
#define PROTO_FRAME_CACHE_TIMEOUT_MS 300
#endif

// frame received packet filter
#ifndef PROTO_DUPLICATE_FILTER_NUM
#define PROTO_DUPLICATE_FILTER_NUM 20
#endif

#ifndef PROTO_STATUS_MONITOR_ENABLE
#define PROTO_STATUS_MONITOR_ENABLE 0
#endif

#define PROTO_FRAME_CACHE_SIZE       PROTO_FRAME_MAX_LEN
#define SEQ_TIME_SIZE                5
#define PROTO_FRAME_CACHE_MONITOR_MS 100

enum proto_unpack_step_e {
    UNPACK_SOF = 0,
    UNPACK_PREHEAD,
    UNPACK_BODY
};

enum proto_data_type_e {
    PROTO_DATA_TYPE_PACKET = 0,
    PROTO_DATA_TYPE_ACK
};

#if (PROTO_STATUS_MONITOR_ENABLE)
static uint8_t  g_max_cache_req_num      = 0;
#endif

static uint16_t proto_get_channel_id(uint8_t router);
static int      proto_ack_send(data_frame_t *frame);

/* channal list */
static proto_channel_list_t *g_proto_chan_list = NULL;

static volatile uint8_t global_seq = 0;
static uint8_t          frame_req_cache_buf[PROTO_FRAME_CACHE_NUM * (PROTO_FRAME_CACHE_SIZE + SEQ_TIME_SIZE)]; /* seq + time_ms + data */
static uint8_t          frame_dup_cache_buf[PROTO_DUPLICATE_FILTER_NUM * SEQ_TIME_SIZE];                       /* seq + time_ms */

// seq = 0 means that this frame can be recoverd
static void data_frame_cache_req(uint8_t seq, uint8_t *data, uint16_t len)
{
    uint8_t  cached          = 0;
    uint16_t cache_unit_size = PROTO_FRAME_CACHE_SIZE + SEQ_TIME_SIZE;
    uint32_t cur_ms          = proto_get_time_ms();

    for (int i = 0; i < PROTO_FRAME_CACHE_NUM * cache_unit_size; i = i + cache_unit_size) {
        if (frame_req_cache_buf[i] == 0 && frame_req_cache_buf[i] != seq && cached == 0) {
            // Check bounds to prevent buffer overflow
            if (len > PROTO_FRAME_CACHE_SIZE) {
                proto_printf("Warning: frame too large for cache (%d > %d)\n", len, PROTO_FRAME_CACHE_SIZE);
                break;
            }

            cached                 = 1;
            frame_req_cache_buf[i] = seq;
            memcpy(frame_req_cache_buf + i + 1, &cur_ms, sizeof(cur_ms));
            memcpy(frame_req_cache_buf + i + SEQ_TIME_SIZE, data, len);

            proto_debug("cache new seq %d at idx %d\n", seq, i / cache_unit_size);

            break;
        }
    }

#if (PROTO_STATUS_MONITOR_ENABLE)
    uint8_t cur_num = 0;
    for (int i = 0; i < PROTO_FRAME_CACHE_NUM * cache_unit_size; i = i + cache_unit_size) {
        if (frame_req_cache_buf[i] != 0) {
            cur_num++;
        }
    }

    g_max_cache_req_num = g_max_cache_req_num > cur_num ? g_max_cache_req_num : cur_num;
#endif
}

static void data_frame_cache_del_req(uint8_t seq)
{
    uint16_t cache_unit_size = PROTO_FRAME_CACHE_SIZE + SEQ_TIME_SIZE;

    for (int i = 0; i < PROTO_FRAME_CACHE_NUM * cache_unit_size; i = i + cache_unit_size) {
        if (frame_req_cache_buf[i] == seq) {
            proto_debug("del peer ack seq %d at idx %d\n", seq, i / cache_unit_size);
            frame_req_cache_buf[i] = 0;
            break;
        }
    }
}

static int data_frame_dup_filter(uint8_t seq)
{
    static uint8_t dup_idx = 0;
    uint32_t       cur_ms  = proto_get_time_ms();

    for (int i = 0; i < PROTO_DUPLICATE_FILTER_NUM * SEQ_TIME_SIZE; i = i + SEQ_TIME_SIZE) {
        if (frame_dup_cache_buf[i] == seq) {
            proto_printf("dup packet %d-%d", i / SEQ_TIME_SIZE, seq);
            return -1;
        }
    }

    // new frame, cache it
    proto_debug("cache peer new seq %d at idx %d\n", seq, dup_idx);
    frame_dup_cache_buf[dup_idx * SEQ_TIME_SIZE] = seq;
    memcpy(frame_dup_cache_buf + dup_idx * SEQ_TIME_SIZE + 1, &cur_ms, sizeof(cur_ms));
    dup_idx = (dup_idx + 1) % PROTO_DUPLICATE_FILTER_NUM;

    return 0;
}

static void data_process_req_handler(data_frame_t *frame)
{
    proto_channel_list_t *list    = g_proto_chan_list;
    uint8_t              *data    = (uint8_t *)frame->data;
    uint16_t              len     = frame->len - PROTO_HEAD_CRC_SIZE;
    uint8_t               packet_src = frame->attr.packet_src;
    uint8_t               chan_id = proto_get_channel_id(frame->router);

    while (list != NULL) {
        if (chan_id == list->chan->chan_id && list->chan->cmd_handler) {
            list->chan->cmd_handler(data, len, packet_src);
            break;
        }
        list = list->next;
    }
}

static void data_process_handler(data_frame_t *frame)
{
    // receive a request/response frame
    if (frame->attr.packet_type == PROTO_DATA_TYPE_PACKET) {
        if (data_frame_dup_filter(frame->seq) == 0) {
            proto_ack_send(frame);
            data_process_req_handler(frame);
        }
    } else if (frame->attr.packet_type == PROTO_DATA_TYPE_ACK) {
        data_frame_cache_del_req(frame->seq);
    }
}

static void data_frame_unpack(proto_channel_t *channel)
{
    fifo_t            *fifo = &channel->fifo;
    data_frame_head_t *pre  = &channel->header;
    uint8_t            unpack_buf[PROTO_FRAME_MAX_LEN];

    while (1) {
        switch (channel->unpack_step) {
            case UNPACK_SOF:
                if (fifo_peek_entirely(fifo, pre, 1) == 0) {
                    return;
                }

                if (pre->sof == PROTO_HEAD_SOF) {
                    channel->unpack_step = UNPACK_PREHEAD;
                } else {
                    fifo_pop(fifo, 1);
                    proto_printf("unpack[%s] sof err, pop %02X\n", channel->name, pre->sof);
                }
                break;

            case UNPACK_PREHEAD:
                if (fifo_peek_entirely(fifo, pre, PROTO_PRE_HEAD_SIZE) == 0) {
                    return;
                }

                if ((pre->len <= PROTO_FRAME_MAX_LEN) && (pre->len >= PROTO_HEAD_CRC_SIZE) &&
                    proto_crc8_verify((uint8_t *)pre, sizeof(data_frame_head_t)) == 0) {
                    channel->unpack_step = UNPACK_BODY;
                } else {
                    fifo_pop(fifo, 1);
                    proto_printf("unpack[%s] crc8 err, pop %02X\n", channel->name, pre->sof);
                    channel->unpack_step = UNPACK_SOF;
                }
                break;

            case UNPACK_BODY:
                if (fifo_peek_entirely(fifo, unpack_buf, pre->len) == 0) {
                    return;
                }

                if (proto_crc8_verify(unpack_buf, pre->len) == 0) {
                    data_frame_t *frame = (data_frame_t *)unpack_buf;

                    /* get a correct pack here */
                    fifo_pop(fifo, pre->len);

                    proto_debug("unpack[%s] pack ok, len %d seq %d\n", channel->name, pre->len, frame->seq);

                    // TODO: for router case
                    data_process_handler(frame);
                } else {
                    fifo_pop(fifo, 1);
                    proto_printf("unpack[%s] crc16 err, pop %02X\n", channel->name, unpack_buf[0]);
                }

                channel->unpack_step = UNPACK_SOF;
                break;

            default:
                channel->unpack_step = UNPACK_SOF;
                break;
        }
    }
}

static uint16_t proto_get_channel_id(uint8_t router)
{
    // TODO calculate channel id
    (void)router;
    return 0;
}

static int proto_send_by_channel(uint16_t channel_id, uint8_t *data, uint16_t len)
{
    proto_channel_list_t *list = g_proto_chan_list;

    while (list != NULL) {
        if (channel_id == list->chan->chan_id && list->chan->send_cb) {
            return list->chan->send_cb(data, len);
        }
        list = list->next;
    }

    return -1;
}

static int proto_ack_send(data_frame_t *frame)
{
    uint8_t      chan_id                       = 0;
    data_frame_t head                          = {0};
    uint8_t      pack_buf[PROTO_HEAD_CRC_SIZE] = {0};

    chan_id = proto_get_channel_id(frame->router);

    head.sof              = PROTO_HEAD_SOF;
    head.len              = PROTO_HEAD_CRC_SIZE;
    head.attr.packet_type = PROTO_DATA_TYPE_ACK;
    head.router           = ((frame->router & 0x0F) << 4) | ((frame->router & 0xF0) >> 4);
    head.seq              = frame->seq;

    memcpy(pack_buf, &head, sizeof(head));
    proto_crc8_append(pack_buf, PROTO_PRE_HEAD_SIZE);
    proto_crc8_append(pack_buf, PROTO_HEAD_CRC_SIZE);

    return proto_send_by_channel(chan_id, pack_buf, PROTO_HEAD_CRC_SIZE);
}

static void proto_cache_manage(void)
{
    static uint32_t last_ms         = 0;
    uint32_t        cur_ms          = proto_get_time_ms();
    uint16_t        cache_unit_size = PROTO_FRAME_CACHE_SIZE + SEQ_TIME_SIZE;

    if (cur_ms - last_ms < PROTO_FRAME_CACHE_MONITOR_MS) {
        return;
    }

    for (int i = 0; i < PROTO_FRAME_CACHE_NUM * cache_unit_size; i = i + cache_unit_size) {
        uint32_t frame_ms = 0;
        memcpy(&frame_ms, frame_req_cache_buf + i + 1, sizeof(frame_ms));

        if (frame_req_cache_buf[i] && cur_ms - frame_ms > PROTO_FRAME_CACHE_TIMEOUT_MS) {
            data_frame_t *frame   = (data_frame_t *)(frame_req_cache_buf + i + SEQ_TIME_SIZE);
            uint16_t      chan_id = proto_get_channel_id(frame->router);
            proto_send_by_channel(chan_id, frame_req_cache_buf + i + SEQ_TIME_SIZE, frame->len);
            proto_printf("cache timeout, send %d length %d\n", frame->seq, frame->len);
            frame_req_cache_buf[i] = 0;
        }
    }

    for (int i = 0; i < PROTO_DUPLICATE_FILTER_NUM * SEQ_TIME_SIZE; i = i + SEQ_TIME_SIZE) {
        uint32_t frame_ms = 0;
        memcpy(&frame_ms, frame_dup_cache_buf + i + 1, sizeof(frame_ms));

        if (cur_ms - frame_ms > 2 * PROTO_FRAME_CACHE_TIMEOUT_MS) {
            frame_dup_cache_buf[i] = 0;
        }
    }
}

int proto_send_with_router(uint8_t *data, uint16_t len, uint8_t packet_src, uint8_t router)
{
    uint8_t      chan_id                       = 0;
    uint8_t      pack_buf[PROTO_FRAME_MAX_LEN] = {0};
    data_frame_t head                          = {0};

    chan_id = proto_get_channel_id(router);

    head.sof              = PROTO_HEAD_SOF;
    head.len              = len + PROTO_HEAD_CRC_SIZE;
    head.router           = router;
    head.attr.packet_type = PROTO_DATA_TYPE_PACKET;
    head.attr.packet_src  = packet_src & 0x0F;

    global_seq = (++global_seq) ? global_seq : 1;
    head.seq   = global_seq;

    memcpy(pack_buf, &head, sizeof(data_frame_t));
    memcpy(pack_buf + sizeof(data_frame_t), data, len);
    proto_crc8_append(pack_buf, PROTO_PRE_HEAD_SIZE);
    proto_crc8_append(pack_buf, head.len);

    data_frame_cache_req(head.seq, pack_buf, head.len);

    return proto_send_by_channel(chan_id, pack_buf, head.len);
}

int proto_send(uint8_t *data, uint16_t len, uint8_t packet_src)
{
    uint8_t      pack_buf[PROTO_FRAME_MAX_LEN] = {0};
    data_frame_t head                          = {0};

    head.sof              = PROTO_HEAD_SOF;
    head.len              = len + PROTO_HEAD_CRC_SIZE;
    head.router           = 0;
    head.attr.packet_type = PROTO_DATA_TYPE_PACKET;
    head.attr.packet_src  = packet_src & 0x0F;

    global_seq = (++global_seq) ? global_seq : 1;
    head.seq   = global_seq;

    memcpy(pack_buf, &head, sizeof(data_frame_t));
    memcpy(pack_buf + sizeof(data_frame_t), data, len);
    proto_crc8_append(pack_buf, PROTO_PRE_HEAD_SIZE);
    proto_crc8_append(pack_buf, head.len);

    data_frame_cache_req(head.seq, pack_buf, head.len);

    return proto_send_by_channel(0, pack_buf, head.len);
}

int proto_chan_recv(uint16_t channel_id, const uint8_t *data, uint16_t len)
{
    int                   in_len;
    fifo_t               *fifo = NULL;
    proto_channel_list_t *list = g_proto_chan_list;

    while (list != NULL) {
        if (channel_id == list->chan->chan_id) {
            fifo = &list->chan->fifo;
            break;
        }
        list = list->next;
    }

    if (!fifo) {
        return -1;
    }

    if ((in_len = fifo_in(fifo, data, len)) != len) {
        proto_printf("chan %d fifo overflow %d!=%d\n", channel_id, in_len, len);
    }

    return in_len;
}

void proto_data_unpack(void)
{
    proto_channel_list_t *list = g_proto_chan_list;

    while (list != NULL) {
        if (list->chan) {
            data_frame_unpack(list->chan);
        }
        list = list->next;
    }

    proto_cache_manage();
}

int proto_channel_register(proto_channel_list_t *chan_in)
{
    int                   ret = 0;
    proto_channel_list_t *list;

    // Initialize fifo for the channel
    if (chan_in && chan_in->chan && chan_in->chan->fifo_buf && chan_in->chan->fifo_size > 0) {
        ret = fifo_init(&chan_in->chan->fifo, chan_in->chan->fifo_buf, chan_in->chan->fifo_size, 1);
        if (ret != 0) {
            proto_printf("Failed to initialize fifo for channel %s\n", chan_in->chan->name ? chan_in->chan->name : "unknown");
            return ret;
        }
    }

    if (!g_proto_chan_list) {
        g_proto_chan_list = chan_in;
        chan_in->next     = NULL;
    } else {
        // add new channel to the end of list
        list = g_proto_chan_list;
        while (list->next) {
            list = list->next;
        }
        list->next    = chan_in;
        chan_in->next = NULL;
    }

    return ret;
}

#if (PROTO_STATUS_MONITOR_ENABLE)
void proto_status_monitor(void)
{
    proto_printf("proto status: max cache req %d\n", g_max_cache_req_num);
}
#endif
