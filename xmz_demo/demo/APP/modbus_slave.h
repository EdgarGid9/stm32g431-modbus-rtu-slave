#ifndef MODBUS_SLAVE_H
#define MODBUS_SLAVE_H

#include "bsp_system.h"

typedef struct
{
    uint32_t rx_ok;     // 正常执行完成的合法帧数（0x03 / 0x06 / 0x10）
    uint32_t crc_err;   // CRC-16 校验失败帧数
    uint32_t ex_cnt;    // 发送异常响应次数（0x01 / 0x02 / 0x03）
    uint32_t frame_err; // 长度不足 4 字节的残帧数
} mb_stats_t;

extern mb_stats_t g_mb_stats;
void modbus_process_frame(const uint8_t *rx, uint16_t len);
void mb_stats_reset(void);

#define MB_SLAVE_ADDR 0x01

#endif // MODBUS_SLAVE_H