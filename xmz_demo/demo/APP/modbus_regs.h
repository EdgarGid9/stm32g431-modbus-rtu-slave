#ifndef MODBUS_REGS_H
#define MODBUS_REGS_H

#include "bsp_system.h"

#define MB_REG_COUNT 4

int mb_reg_read(uint16_t addr, uint16_t *val);
int mb_reg_write(uint16_t addr, uint16_t val);

#endif

