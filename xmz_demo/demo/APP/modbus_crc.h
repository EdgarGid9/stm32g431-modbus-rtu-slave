#ifndef MODBUS_CRC_H
#define MODBUS_CRC_H

/* 引入工程总管头文件，统一获取 stdint 类型、HAL 句柄及 my_printf 声明 */
#include "bsp_system.h"

/**
 * @brief  计算 Modbus RTU 协议标准的 CRC-16 校验码
 * @param  buf  指向待校验字节数组的首地址（const 表示只读，不会修改原报文）
 * @param  len  待校验的字节数（注意：校验接收帧时要传 总长度-2，不能把末尾 2 字节 CRC 也算进去）
 * @return 16 位 CRC 校验结果（uint16_t）
 * @note   Modbus RTU 串口发送时为【低字节在前、高字节在后】：
 *         - 先发低字节： (uint8_t)(crc & 0xFF)
 *         - 后发高字节： (uint8_t)((crc >> 8) & 0xFF)
 *         例如返回值 0x0A84，在报文末尾依次是 0x84、0x0A
 */
uint16_t modbus_crc16(const uint8_t *buf, uint16_t len);

/**
 * @brief  Modbus CRC-16 开机自测函数（使用 5 组标准报文向量验证算法是否正确）
 * @note   在 main.c 的 scheduler_init() 之前调用，结果通过 USART1 打印
 */
void modbus_crc_test(void);

#endif /* MODBUS_CRC_H */
