#ifndef MODBUS_SLAVE_H
#define MODBUS_SLAVE_H

#include "bsp_system.h"

void modbus_process_frame(const uint8_t *rx, uint16_t len);

#define MB_SLAVE_ADDR 0x01

#endif // MODBUS_SLAVE_H