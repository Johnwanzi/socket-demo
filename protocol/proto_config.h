#ifndef __PROTO_CONFIG_H__
#define __PROTO_CONFIG_H__

#include <stdint.h>
#include <sys/time.h>
#include <stdio.h>

#define PROTO_STATUS_MONITOR_ENABLE  1

#define PROTO_FRAME_MAX_LEN          256
#define PROTO_FRAME_CACHE_NUM        10
#define PROTO_FRAME_CACHE_TIMEOUT_MS 300
#define PROTO_DUPLICATE_FILTER_NUM   20

#define proto_printf(fmt, arg...)    printf(fmt, ##arg)
#define proto_debug(fmt, arg...)     printf(fmt, ##arg)

/* Channel define */
enum {
    CHANNEL_SOCKET = 0,
    CHANNEL_UART,
    CHANNEL_USB,
};

static inline uint32_t get_time_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint32_t)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

#define proto_get_time_ms() get_time_ms()

#endif /* __PROTO_CONFIG_H__ */