#include "modbus_slave.h"


mb_stats_t g_mb_stats = {0};

void mb_stats_reset(void)
{
    memset(&g_mb_stats, 0, sizeof(g_mb_stats));
}

/**
 * @brief  发送 5 字节 Modbus RTU 异常响应帧
 * @param  func    原始请求功能码（响应时最高位置 1：func | 0x80）
 * @param  ex_code 标准异常码（0x01 非法功能码 / 0x02 非法数据地址 / 0x03 非法数据值）
 */
static void send_exception(uint8_t func, uint8_t ex_code)
{
    g_mb_stats.ex_cnt++;
    /* 组 5 字节异常帧：[地址][功能码|0x80][异常码][CRC(小端)] */
    uint8_t tx[5];
    tx[0] = MB_SLAVE_ADDR;
    tx[1] = (uint8_t)(func | 0x80);       // 功能码最高位置 1，标识本帧为异常响应
    tx[2] = ex_code;                      // 填入标准异常码

    uint16_t crc = modbus_crc16(tx, 3);
    tx[3] = (uint8_t)(crc & 0xFF);        // CRC 低字节先发（小端）
    tx[4] = (uint8_t)((crc >> 8) & 0xFF); // CRC 高字节后发（小端）

    HAL_UART_Transmit(&huart1, tx, 5, 100); // 发送异常响应帧
}

/**
 * @brief  Modbus RTU 从站协议帧解析与响应入口
 * @param  rx  接收到的完整一帧原生二进制报文缓冲区
 * @param  len 报文总字节数（含末尾 2 字节 CRC-16）
 * @note   当前支持功能码：
 *         - 0x03 读多个保持寄存器
 *         - 0x06 写单个保持寄存器（写入 0x0000 联动 LD1~LD8，支持 0x00 广播静音执行）
 *         - 0x10 写多个保持寄存器（写入 0x0000 联动 LD1~LD8，支持 0x00 广播静音执行）
 *         - 异常响应：0x01 非法功能码 / 0x02 非法数据地址 / 0x03 非法数据值
 */
void modbus_process_frame(const uint8_t *rx, uint16_t len)
{
    /* 1. 长度安检：最短合法帧 = 地址(1) + 功能码(1) + CRC(2) = 4 字节，防止 len-2 无符号下溢 */
    if (len < 4) { g_mb_stats.frame_err++; return; }

    /* 2. 地址安检：仅接收发给本从站或广播地址 0x00 的报文，其他地址静音忽略避免总线冲突 */
    if (rx[0] != MB_SLAVE_ADDR && rx[0] != 0x00) return;
    uint8_t is_broadcast = (rx[0] == 0x00); // 广播标志：为 1 时只执行动作、绝不回帧

    /* 3. CRC 安检：数据域用大端，唯独末尾 2 字节 CRC 用小端（先低后高）；校验失败静音丢弃 */
    uint16_t calc_crc = modbus_crc16(rx, len - 2);                  // 对除末尾 2 字节 CRC 外的全部数据现算校验值
    uint16_t rx_crc   = ((uint16_t)rx[len - 1] << 8) | rx[len - 2]; // 将接收到的 CRC 按小端拼回 16 位整数
    if (calc_crc != rx_crc) { g_mb_stats.crc_err++; return; }

    /* 4. 功能码 0x03：读取多个保持寄存器 */
    if (rx[1] == 0x03)
    {
        if (is_broadcast) return; // 读命令不支持广播，直接静音忽略
        if (len != 8)             // 0x03 请求帧长度固定为 8 字节
        {
            send_exception(0x03, 0x03);
            return;
        }

        /* 大端拼出 16 位起始寄存器地址和读取数量 */
        uint16_t start = ((uint16_t)rx[2] << 8) | rx[3];
        uint16_t qty   = ((uint16_t)rx[4] << 8) | rx[5];

        /* 边界安检：先查数量不能为 0（异常 03），再查起始地址及末尾不能越界（异常 02） */
        if (qty == 0)
        {
            send_exception(0x03, 0x03);
            return;
        }
       // if (start >= MB_REG_COUNT || (start + qty) > MB_REG_COUNT)
        if (start >= MB_REG_COUNT || qty > (MB_REG_COUNT - start))
        {
            send_exception(0x03, 0x02);
            return;
        }

        /* 组响应帧：[地址][0x03][字节数(qty*2)][寄存器数据(大端)...][CRC(小端)] */
        //uint8_t tx[64]; // 响应发送缓冲区（最多支持约 29 个寄存器连续读）
        uint8_t tx[5 + MB_REG_COUNT * 2]; // 地址(1)+功能码(1)+字节数(1)+数据(N*2)+CRC(2)
        uint16_t idx = 0;

        tx[idx++] = MB_SLAVE_ADDR;
        tx[idx++] = 0x03;
        tx[idx++] = (uint8_t)(qty * 2); // 1 个保持寄存器占 2 字节

        for (uint16_t i = 0; i < qty; i++)
        {
            uint16_t val = 0;
            if (mb_reg_read(start + i, &val) != 0) // 安全读寄存器失败回异常 02
            {
                send_exception(0x03, 0x02);
                return;
            }
            tx[idx++] = (uint8_t)((val >> 8) & 0xFF);      // 寄存器数据高字节（大端）
            tx[idx++] = (uint8_t)(val & 0xFF);             // 寄存器数据低字节（大端）
        }

        uint16_t tx_crc = modbus_crc16(tx, idx);
        tx[idx++] = (uint8_t)(tx_crc & 0xFF);              // CRC 低字节先发（小端）
        tx[idx++] = (uint8_t)((tx_crc >> 8) & 0xFF);       // CRC 高字节后发（小端）

        HAL_UART_Transmit(&huart1, tx, idx, 100);          // 发送响应帧
        g_mb_stats.rx_ok++;
    }
    /* 5. 功能码 0x06：写单个保持寄存器 */
    else if (rx[1] == 0x06)
    {
        if (len != 8) // 0x06 请求帧长度固定为 8 字节
        {
            if (!is_broadcast) send_exception(0x06, 0x03);
            return;
        }

        /* 大端拼出 16 位目标寄存器地址和写入值 */
        uint16_t addr = ((uint16_t)rx[2] << 8) | rx[3];
        uint16_t val  = ((uint16_t)rx[4] << 8) | rx[5];

        /* 写入寄存器表（地址越界时非广播回异常 02） */
        if (mb_reg_write(addr, val) != 0)
        {
            if (!is_broadcast) send_exception(0x06, 0x02);
            return;
        }

        /* 硬件联动：写入 0x0000 寄存器时，用低 8 位（bit0=LD1 .. bit7=LD8）更新 LED 状态 */
        if (addr == 0x0000)
        {
            for (uint8_t i = 0; i < 8; i++)
            {
                ucled[i] = (val >> i) & 0x01;
            }
        }

        /* 0x06 协议规定：非广播正常响应 = 原样回显这 8 字节请求帧；广播静音不回 */
        if (!is_broadcast)
        {
            HAL_UART_Transmit(&huart1, (uint8_t *)rx, 8, 100);
        }
        g_mb_stats.rx_ok++;
    }
    /* 6. 功能码 0x10：写多个保持寄存器 */
    else if (rx[1] == 0x10)
    {
        if (len < 9) // 固定头 7 字节 + 尾 CRC 2 字节 = 至少 9 字节，防读 rx[6] 越界
        {
            if (!is_broadcast) send_exception(0x10, 0x03);
            return;
        }

        /* 大端拼出起始地址和写入数量，取出数据区字节数 */
        uint16_t start    = ((uint16_t)rx[2] << 8) | rx[3];
        uint16_t qty      = ((uint16_t)rx[4] << 8) | rx[5];
        uint8_t  byte_cnt = rx[6];

        /* 字节数一致性安检（异常 03）+ 寄存器地址边界安检（异常 02） */
        if (qty == 0 || byte_cnt != qty * 2 || len != (9 + byte_cnt))
        {
            if (!is_broadcast) send_exception(0x10, 0x03);
            return;
        }
        if (start >= MB_REG_COUNT || qty > (MB_REG_COUNT - start))
        {
            if (!is_broadcast) send_exception(0x10, 0x02);
            return;
        }

        /* 循环取出每个 16 位数据（大端）并写入寄存器表 */
        for (uint16_t i = 0; i < qty; i++)
        {
            uint16_t val = ((uint16_t)rx[7 + i * 2] << 8) | rx[8 + i * 2];
            if (mb_reg_write(start + i, val) != 0)
            {
                if (!is_broadcast) send_exception(0x10, 0x02);
                return;
            }

            /* 硬件联动：若本次批量写入覆盖了 0x0000，同步更新 LD1~LD8 */
            if ((start + i) == 0x0000)
            {
                for (uint8_t j = 0; j < 8; j++)
                {
                    ucled[j] = (val >> j) & 0x01;
                }
            }
        }

        /* 组 0x10 固定 8 字节响应帧：[地址][0x10][起始地址(大端)][写入数量(大端)][CRC(小端)]；广播静音不回 */
        if (!is_broadcast)
        {
            uint8_t tx[8];
            tx[0] = MB_SLAVE_ADDR;
            tx[1] = 0x10;
            tx[2] = (uint8_t)((start >> 8) & 0xFF);            // 起始地址高字节
            tx[3] = (uint8_t)(start & 0xFF);                   // 起始地址低字节
            tx[4] = (uint8_t)((qty >> 8) & 0xFF);              // 写入数量高字节
            tx[5] = (uint8_t)(qty & 0xFF);                     // 写入数量低字节

            uint16_t tx_crc = modbus_crc16(tx, 6);
            tx[6] = (uint8_t)(tx_crc & 0xFF);                  // CRC 低字节先发（小端）
            tx[7] = (uint8_t)((tx_crc >> 8) & 0xFF);           // CRC 高字节后发（小端）

            HAL_UART_Transmit(&huart1, tx, 8, 100);            // 发送响应帧
        }
        g_mb_stats.rx_ok++;
    }
    /* 7. 兜底分支：不支持的功能码，非广播回异常码 0x01（非法功能码） */
    else
    {
        if (!is_broadcast)
        {
            send_exception(rx[1], 0x01);
        }
    }
}