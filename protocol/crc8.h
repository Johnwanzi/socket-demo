#ifndef __CRC8_H__
#define __CRC8_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

#define CRC8_INIT  0x30
#define CRC16_INIT 0x0789

#define BYTE_BITS  8
#define BYTE_MASK  0xFF

/**
 * @brief calc data stream crc value
 *
 * @param data data ptr
 * @param len data length
 * @param crc_init crc seed
 *
 * @return crc result
 */
uint8_t crc8_calc(const uint8_t *data, uint32_t len, uint8_t crc_init);

/**
 * @brief calc data stream crc value and append to end
 *
 * @param data data ptr
 * @param len data length, include crc byte space
 * @param crc_init crc seed
 *
 * @return none
 */
void crc8_append(uint8_t *data, uint32_t len, uint8_t init_crc);

/**
 * @brief calc data stream crc value and verify
 *
 * @param data data ptr
 * @param len data length, include crc byte space
 * @param crc_init crc seed
 *
 * @return 0 success
 * @return other fail
 */
int crc8_verify(const uint8_t *data, uint32_t len, uint8_t init_crc);

/**
 * @brief calc data stream crc value and append to end
 *
 * @param data data ptr
 * @param len data length, include crc byte space
 *
 * @return none
 */
static inline void proto_crc8_append(uint8_t *data, uint32_t len)
{
    crc8_append(data, len, CRC8_INIT);
}

/**
 * @brief calc data stream crc value and verify
 *
 * @param data data ptr
 * @param len data length, include crc byte space
 *
 * @return 0 success
 * @return other fail
 */
static inline int proto_crc8_verify(const uint8_t *data, uint32_t len)
{
    return crc8_verify(data, len, CRC8_INIT);
}

#ifdef __cplusplus
}
#endif

#endif /* __CRC8_H__ */
