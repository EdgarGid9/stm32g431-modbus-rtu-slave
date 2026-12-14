#include "modbus_regs.h"



static uint16_t mb_regs[MB_REG_COUNT] = {0x0000 , 0x0064 , 0x00C8 , 0x0000} ; 

int mb_reg_read(uint16_t addr, uint16_t *val)
{
    if(addr >= MB_REG_COUNT || val == NULL)
    {
        return -1; // 地址越界或指针为空，返回错误
    }
    *val = mb_regs[addr];
    return 0; // 成功读取寄存器
}

int mb_reg_write(uint16_t addr, uint16_t val)
{
    if(addr >= MB_REG_COUNT)
    {
        return -1; // 地址越界，返回错误
    }
    mb_regs[addr] = val;
    return 0; // 成功写入寄存器
}
