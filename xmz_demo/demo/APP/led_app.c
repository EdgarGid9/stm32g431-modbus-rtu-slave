#include "led_app.h"
#include "gpio.h" // 确保包含了HAL库的GPIO头文件

uint8_t ucled[8] = {0,0,0,0,0,0,0,0};  // LED 状态数组 (LD1~LD8，初始全灭)

/**
 * @brief 根据ucLed数组状态更新6个LED的显示
 * @param ucLed Led数据储存数组 (大小为6)
 */
void led_disp(uint8_t *ucled)
{
    uint8_t temp = 0x00;                // 用于记录当前 LED 状态的临时变量 (最低6位有效)
    static uint8_t temp_old = 0xff;     // 记录之前 LED 状态的变量, 用于判断是否需要更新显示

    for (int i = 0; i < 8; i++)         // 遍历6个LED的状态
    {
        // 将LED状态整合到temp变量中，方便后续比较
        if (ucled[i]) temp |= (1 << i); // 如果ucLed[i]为1, 则将temp的第i位置1
    }

    // 仅当当前状态与之前状态不同的时候，才更新显示
    if (temp != temp_old)
    {
        // 使用HAL库函数根据temp的值设置对应引脚状态 (假设高电平点亮)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8,   (temp & 0x01) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 0 (PB12)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9,   (temp & 0x02) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 1 (PB13)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10,  (temp & 0x04) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 2 (PB14)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11,  (temp & 0x08) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 3 (PB15)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12,  (temp & 0x10) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 4 (PD8)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13,  (temp & 0x20) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 5 (PD9)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14,  (temp & 0x40) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 6 (PD8)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_15,  (temp & 0x80) ? GPIO_PIN_RESET : GPIO_PIN_SET); // LED 7 (PD9)

        // 74HC573 锁存器使能脉冲（PD2 拉高透传 -> 拉低锁存），更新 LD1~LD8 显示
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);

        temp_old = temp;                // 更新记录的旧状态
    }
}

/**
 * @brief LED 显示处理函数 (主循环调用)
 */
void led_proc(void)
{
    led_disp(ucled);                    // 调用led_disp函数更新LED状态
}
            