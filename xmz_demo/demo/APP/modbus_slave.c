#include "modbus_slave.h"

void modbus_process_frame(const uint8_t *rx, uint16_t len)
{
    /* 1. 长度安检: 不足 4 字节直接丢弃*/
    if (len < 4) return;

    /* 2. 地址安检: 不是发给本从站的静音忽略*/
    if (rx[0] != MB_SLAVE_ADDR) return;

    /* 3. CRC安检: CRC校验失败直接丢弃*/
    uint16_t calc_crc = modbus_crc16(rx, len - 2); // 计算接收到的数据的 CRC
    uint16_t rx_crc = ((uint16_t)rx[len - 1] << 8) | rx[len - 2]; // 接收的 CRC（低字节在前，高字节在后）
    if (calc_crc != rx_crc) return;

    /* 4. 功能码 0x03: 读取保持寄存器 */
    if (rx[1] == 0x03)
    {
        if (len != 8) return; // 读取保持寄存器请求长度必须为 8 字节

        //大端拼出 16 位起始地址和读取数量
        uint16_t start = ((uint16_t)rx[2] << 8) | rx[3];
        uint16_t qty   = ((uint16_t)rx[4] << 8) | rx[5];

        //边界安检: 数量不能位 0, 且不能超过寄存器表范围
        if (qty == 0 || start >= MB_REG_COUNT || (start + qty) > MB_REG_COUNT) return;

        /* 5. 组相应帧: [地址][0x03][字节数][数据(大端)...][CRC(小端)]*/
        uint8_t tx[64]; // 假设寄存器数量不会超过 32 个
        uint16_t idx = 0;

        tx[idx++] = MB_SLAVE_ADDR;  
        tx[idx++] = 0x03;
        tx[idx++] = (uint8_t)(qty * 2); // 字节数 
        
        for (uint16_t i = 0; i < qty; i++)
        {
            uint16_t val = 0;
            if (mb_reg_read(start + i, &val) != 0) return; // 读取寄存器失败，直接丢弃请求
            tx[idx++] = (uint8_t)((val >> 8) & 0xFF); // 高字节
            tx[idx++] = (uint8_t)(val & 0xFF);        // 低
        }

        uint16_t tx_crc = modbus_crc16(tx, idx);
        tx[idx++] = (uint8_t)(tx_crc & 0xFF);        // CRC 低字节
        tx[idx++] = (uint8_t)((tx_crc >> 8) & 0xFF); // CRC 高字节

        HAL_UART_Transmit(&huart1, tx, idx, 100); // 发送响应帧
    }
    else if (rx[1] == 0x06) // 0x06 写单个寄存器
    {
        if (len !=8) return; // 写单个寄存器请求长度必须为 8 字节
        //大端拼出 16 位寄存器地址和写入值
        uint16_t addr = ((uint16_t)rx[2] << 8) | rx[3];
        uint16_t val  = ((uint16_t)rx[4] << 8) | rx[5];

        //写入寄存器表 (地址越界直接丢弃请求)
        if (mb_reg_write(addr, val) != 0) return;

        //联动 LED: 写入 0x0000 寄存器时，用低 8 位更新 LED1~LED8
        if (addr == 0x0000)
        {
            for (uint8_t i = 0; i < 8; i++)
            {
               ucled[i] = (val >> i) & 0x01; // 更新 LED 状态
            }
        }
        // 0x06 正常响应 = 原样回显这 8 字节请求帧
        HAL_UART_Transmit(&huart1, (uint8_t *)rx, 8, 100);        
    }
}

