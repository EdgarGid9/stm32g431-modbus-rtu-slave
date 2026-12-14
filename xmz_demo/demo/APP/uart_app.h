#ifndef UART_APP_H
#define UART_APP_H

#include "bsp_system.h"
int my_printf(UART_HandleTypeDef *huart, const char *format, ...);
void uart_proc(void);
#endif

