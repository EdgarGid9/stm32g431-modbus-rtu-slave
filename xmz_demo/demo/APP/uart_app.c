#include "uart_app.h"

//超时解析
//uint16_t uart_rx_index = 0;
//uint32_t uart_rx_ticks = 0;
//uint8_t uart_rx_buffer[128] = {0};

//DMA空闲中断
uint8_t uart_rx_dma_buffer[128] = {0};
uint8_t uart_dma_buffer[128] = {0};
uint8_t uart_flag=0;

//环形缓冲区
struct rt_ringbuffer uart_ringbuffer;
uint8_t ringbuffer_pool[128]= {0};
uint8_t ringbuffer_out[128]= {0};  //等效于uint8_t uart_dma_buffer[128] = {0};

int my_printf(UART_HandleTypeDef *huart, const char *format, ...)
{
	char buffer[512]; // 临时存储格式化后的字符串
	va_list arg;      // 处理可变参数
	int len;          // 最终字符串长度

	va_start(arg, format);
	// 安全地格式化字符串到 buffer
	len = vsnprintf(buffer, sizeof(buffer), format, arg);
	va_end(arg);

	// 通过 HAL 库发送 buffer 中的内容
	HAL_UART_Transmit(huart, (uint8_t *)buffer, (uint16_t)len, 0xFF);
	return len;
}

/**
 * @brief UART DMA接收完成或空闲事件回调函数
 * @param huart UART句柄
 * @param Size 指示在事件发生前，DMA已经成功接收了多少字节的数据
 * @retval None
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    // 1. 确认是目标串口 (USART1)
    if (huart->Instance == USART1)
    {
        // 2. 紧急停止当前的 DMA 传输 (如果还在进行中)
        //    因为空闲中断意味着发送方已经停止，防止 DMA 继续等待或出错
        //HAL_UART_DMAStop(huart);
        HAL_UART_AbortReceive(huart);     // 只精准中止接收，不误杀正在发送的 TX
//        // 3. 将 DMA 缓冲区中有效的数据 (Size 个字节) 复制到待处理缓冲区
//        memcpy(uart_dma_buffer, uart_rx_dma_buffer, Size); 
//        // 注意：这里使用了 Size，只复制实际接收到的数据
//        
//        // 4. 举起"到货通知旗"，告诉主循环有数据待处理
//        uart_flag = 1;
				
				rt_ringbuffer_put(&uart_ringbuffer,uart_rx_dma_buffer,Size);

        // 5. 清空 DMA 接收缓冲区，为下次接收做准备
        //    虽然 memcpy 只复制了 Size 个，但清空整个缓冲区更保险
        memset(uart_rx_dma_buffer, 0, sizeof(uart_rx_dma_buffer));

        // 6. **关键：重新启动下一次 DMA 空闲接收**
        //    必须再次调用，否则只会接收这一次
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_dma_buffer, sizeof(uart_rx_dma_buffer));
        
        // 7. 如果之前关闭了半满中断，可能需要在这里再次关闭 (根据需要)
          __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
    }
}

/**
 * @brief  处理 DMA 接收到的 UART 数据
 * @param  None
 * @retval None
 */
void uart_proc(void)
{
//    // 1. 检查"到货通知旗"
//    if(uart_flag == 0) 
//        return; // 旗子没举起来，说明没新货，直接返回
//    
//    // 2. 放下旗子，表示我们已经注意到新货了
//    //    防止重复处理同一批数据
//    uart_flag = 0;
		uint16_t length;
		length = rt_ringbuffer_data_len(&uart_ringbuffer);
	
		if(length==0)  return;
	
		rt_ringbuffer_get(&uart_ringbuffer,ringbuffer_out,length);
    // 3. 处理 "待处理货架" (uart_dma_buffer) 中的数据
    //    这里简单地打印出来，实际应用中会进行解析、执行命令等
   // my_printf(&huart1,"Ringbuffer: %s\n", ringbuffer_out);
    //    (注意：如果数据不是字符串，需要用其他方式处理，比如按字节解析)

    // my_printf(&huart1, "RX(%d): ", length);
    // for (uint16_t i = 0; i < length; i++)
    // {
    //     my_printf(&huart1, "%02X ", ringbuffer_out[i]); // 以十六进制打印每个字节

    // }
    // my_printf(&huart1, "\r\n"); 
    // 4. 清空"待处理货架"，为下次接收做准备

    modbus_process_frame(ringbuffer_out, length);

    memset(ringbuffer_out, 0, sizeof(ringbuffer_out));
}
