#include "scheduler.h"  // 包含调度器相关的头文件

// 定义任务结构体，用于存储任务的相关信息
typedef struct {
    void (*task_func)(void); // 函数指针，指向具体任务的执行函数
    uint32_t rate_ms;        // 任务执行的时间间隔（单位：毫秒）
    uint32_t last_run;       // 上次任务运行的时间戳（单位：毫秒）
} task_t;

// 全局变量
uint8_t task_num;           // 存储当前任务的数量


// 静态任务数组，存储所有需要调度的任务
static task_t scheduler_task[] = {
    {led_proc, 1, 0},       // 定义一个任务：led_proc，每隔 1 毫秒执行一次，初始 last_run 为 0
		{uart_proc,10,0},
		{adc_task,100,0},
		
//	  {key_task,100,0},

};

// 调度器初始化函数
void scheduler_init(void) {
    // 计算任务的数量
    // sizeof(scheduler_task)：任务数组的总大小（字节数）
    // sizeof(task_t)：单个任务结构体的大小（字节数）
    // 相除即可得到任务的数量
    task_num = sizeof(scheduler_task) / sizeof(task_t);
}

// 调度器运行函数
void scheduler_run(void) {
    // 遍历任务数组，逐一检查任务是否需要执行
    for (uint8_t i = 0; i < task_num; i++) 
    {
        uint32_t now_time = HAL_GetTick(); // 获取当前系统时间（单位：毫秒）

        // 判断距离上次执行是否已满 rate_ms（无符号相减自动处理 uint32 49天回绕）
        if ((uint32_t)(now_time - scheduler_task[i].last_run) >= scheduler_task[i].rate_ms) {
            scheduler_task[i].last_run = now_time;  // 更新任务的上次运行时间为当前时间
            scheduler_task[i].task_func();         // 执行任务函数
        }
    }
}
