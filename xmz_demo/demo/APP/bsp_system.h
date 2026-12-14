#ifndef BSP_SYSTEM_H
#define BSP_SYSTEM_H

//�ܵ����ӵĵײ�
#include "stdio.h"
#include "stdarg.h"
#include "string.h"
#include "math.h"

#include "main.h"

#include "scheduler.h"
#include "led_app.h"
#include "key_app.h"
//���ڲ���
#include "uart_app.h"
#include "usart.h"
#include "ringbuffer.h"

#include "adc_app.h"
#include "adc.h"
#include "dac.h"
//#include "dac_app.h"
#include "tim.h"
#include "modbus_crc.h"
#include "modbus_regs.h"
#include "modbus_slave.h"

extern uint8_t ucled[8];
extern uint16_t uart_rx_index;
extern uint32_t uart_rx_ticks;
extern uint8_t uart_rx_buffer[128];
extern uint8_t uart_rx_dma_buffer[128];
extern uint8_t uart_flag;
extern uint8_t uart_dma_buffer[128];


extern UART_HandleTypeDef huart1;
extern DMA_HandleTypeDef hdma_usart1_rx;


extern struct rt_ringbuffer uart_ringbuffer;
extern uint8_t ringbuffer_pool[128];
extern uint8_t ringbuffer_out[128]; 


extern uint32_t dma_buff[2][30];
extern float adc_value[2];

extern uint8_t uart_send_flag;
extern uint8_t wave_analysis_flag;

#endif
