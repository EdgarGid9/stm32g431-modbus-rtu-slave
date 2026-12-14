#include "modbus_crc.h"

/**
 * @brief  计算 Modbus RTU CRC-16 校验值（逐位计算法，省 Flash 无需 512B 查表）
 *
 * 算法核心口诀（4 步）：
 *   1. 初值固定 0xFFFF（全 1，避免报文开头多出 0x00 时校验值无变化）
 *   2. 逐字节与 crc 低 8 位异或（把新字节揉进当前校验值）
 *   3. 每个字节循环 8 次（按 bit 从低到高处理）：
 *      - 最低位为 1：先右移 1 位，再异或多项式 0xA001（0x8005 的按位反转）
 *      - 最低位为 0：仅右移 1 位
 *   4. 所有字节算完后返回 16 位结果（发送时低字节在前、高字节在后）
 */
uint16_t modbus_crc16(const uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF; // 1. 协议规定 CRC 寄存器初始值为 0xFFFF（16 个 bit 全为 1）

    for (uint16_t i = 0; i < len; i++) // 2. 外层循环：依次遍历待校验的每一个字节
    {
        crc ^= buf[i]; // 3. 将当前字节与 crc 低 8 位异或（相同为 0、不同为 1）

        for (uint8_t bit = 0; bit < 8; bit++) // 4. 内层循环：1 字节 = 8 bit，逐位做模 2 除法
        {
            if(crc & 0x0001) // 5. 判断最低位（bit0）是否为 1
            {
                crc >>= 1;     // 最低位为 1：先右移 1 位（最高位自动补 0）
                crc ^= 0xA001; // 再与 Modbus 标准反转多项式 0xA001 异或
            }
            else
            {
                crc >>= 1;     // 最低位为 0：直接右移 1 位即可，不异或多项式
            }
        }
    }

    return crc; // 6. 返回最终 16 位校验值（如 0x0A84 -> 发送字节流为 84 0A）
}




/**
 * @brief  用 5 组 Modbus RTU 标准报文验证 modbus_crc16() 的正确性
 */
void modbus_crc_test(void)
{
    uint8_t pass = 0; // 记录通过的测试用例数量（满分 5）

    /* 5 组标准测试报文（不包含末尾 2 字节 CRC 本身） */
    uint8_t test_data1[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x01};                               // 测试1：从站01 读保持寄存器(0x03)，起始0x0000，读1个  -> 报尾 84 0A
    uint8_t test_data2[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x0A};                               // 测试2：从站01 读保持寄存器(0x03)，起始0x0000，读10个 -> 报尾 C5 CD
    uint8_t test_data3[] = {0x01, 0x06, 0x00, 0x01, 0x00, 0x64};                               // 测试3：从站01 写单个寄存器(0x06)，地址0x0001，写100  -> 报尾 D9 E1
    uint8_t test_data4[] = {0x01, 0x10, 0x00, 0x00, 0x00, 0x02, 0x04, 0x00, 0x0A, 0x00, 0x0B}; // 测试4：从站01 写多个寄存器(0x10)，写2个(0x000A,0x000B)-> 报尾 92 6A
    uint8_t test_data5[] = {0x01, 0x83, 0x02};                                                 // 测试5：从站01 异常响应(0x03|0x80=0x83)，异常码02地址非法 -> 报尾 C0 F1

    /* 分别计算 5 组数据的 CRC-16，sizeof(数组) 自动得出该数组字节长度 */
    uint16_t crc1 = modbus_crc16(test_data1, sizeof(test_data1)); // 计算测试数据1的CRC
    uint16_t crc2 = modbus_crc16(test_data2, sizeof(test_data2)); // 计算测试数据2的CRC
    uint16_t crc3 = modbus_crc16(test_data3, sizeof(test_data3)); // 计算测试数据3的CRC
    uint16_t crc4 = modbus_crc16(test_data4, sizeof(test_data4)); // 计算测试数据4的CRC
    uint16_t crc5 = modbus_crc16(test_data5, sizeof(test_data5)); // 计算测试数据5的CRC

    /* 与标准答案逐一比对（注意：uint16_t 为 高字节<<8 | 低字节，与报尾顺序相反） */
    if (crc1 == 0x0A84) // 报尾 84 0A -> uint16_t = 0x0A84
    {
        pass++;
    }
    if (crc2 == 0xCDC5) // 报尾 C5 CD -> uint16_t = 0xCDC5
    {
        pass++;
    }
    if (crc3 == 0xE1D9) // 报尾 D9 E1 -> uint16_t = 0xE1D9
    {
        pass++;
    }
    if (crc4 == 0x6A92) // 报尾 92 6A -> uint16_t = 0x6A92
    {
        pass++;
    }
    if (crc5 == 0xF1C0) // 报尾 C0 F1 -> uint16_t = 0xF1C0
    {                                               
        pass++;
    }

    /* 通过 USART1 串口打印每组测试结果及总通过数 */
    my_printf(&huart1, "Test 1: %s\n", (crc1 == 0x0A84) ? "Pass" : "Fail");
    my_printf(&huart1, "Test 2: %s\n", (crc2 == 0xCDC5) ? "Pass" : "Fail");
    my_printf(&huart1, "Test 3: %s\n", (crc3 == 0xE1D9) ? "Pass" : "Fail");
    my_printf(&huart1, "Test 4: %s\n", (crc4 == 0x6A92) ? "Pass" : "Fail");
    my_printf(&huart1, "Test 5: %s\n", (crc5 == 0xF1C0) ? "Pass" : "Fail");
    my_printf(&huart1, "CRC Test :%d/5 PASS\r\n", pass);
}