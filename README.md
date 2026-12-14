# STM32G431 Modbus RTU 从站（纯手写协议栈）

基于 **STM32G431RBT6（HAL 库 + CMake / Ninja）**，不依赖第三方协议库，从零手写的工业级 Modbus RTU 从站工程。

## 项目架构

```text
xmz_demo/demo/
├── Core/                     # STM32CubeMX 外设初始化（USART1 DMA+IDLE、TIM、ADC、GPIO）
├── Component/ringbuffer/     # 环形缓冲区（解耦 DMA 中断接收与主循环解析）
└── APP/
    ├── scheduler.c/.h        # 无符号差值防 49.7 天溢出时间片调度器
    ├── uart_app.c/.h         # USART1 DMA + IDLE 不定长二进制收帧
    ├── modbus_crc.c/.h       # Modbus CRC-16 逐位计算与 5 组标准向量自测
    ├── modbus_regs.c/.h      # 保持寄存器表（static 隔离 + 越界/空指针安全读写接口）
    ├── modbus_slave.c/.h     # Modbus RTU 协议解析与组帧响应
    ├── led_app.c/.h          # 74HC573 锁存器驱动（LD1~LD8）
    └── adc_app.c/.h          # TIM 触发 ADC+DMA 采样
```

## 开发进度

- [x] 基础工程清理：修复 DMA 早于环形队列初始化隐患、修复调度器 `uint32_t` 49.7 天溢出
- [x] `modbus_crc.c/.h`：纯手写 CRC-16（初值 `0xFFFF`、多项式 `0xA001`），5 组标准向量 5/5 PASS
- [x] 二进制 HEX 收帧：替代 `%s` 打印，防止 Modbus 报文 `0x00` 截断
- [x] `modbus_regs.c/.h` + `0x03` 读保持寄存器（数据大端、CRC 小端）
- [x] `0x06` 写单个保持寄存器 + 按位掩码联动控制 LD1–LD8
- [ ] `0x10` 写多个寄存器 + ADC 采样值联动
- [ ] 异常码 `01 / 02 / 03`、广播地址 `0x00` 静音处理与边界压测
- [ ] 错误统计结构体 `mb_stats_t` 与 `HAL_UART_DMAStop` 误停 TX 修复
- [ ] 真板实测：Modbus Poll 1000 帧 0 误码 + MAX485 `TC` 换向逻辑分析仪波形

## 阶段实测截图

### `0x06` 写寄存器联动控制 LED（`01 06 00 00 00 55 49 F5` → LD1/3/5/7 点亮）

![Modbus 0x06 LED Control](docs/evidence/01-sim-modbus-06-led.jpg)
