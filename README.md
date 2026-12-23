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
    └── adc_app.c/.h          # ADC1 自校准与 R38 电位器电压采样（mV 同步至寄存器 0x0001）
```

## 开发进度

- [x] 基础工程清理：修复 DMA 早于环形队列初始化隐患、修复调度器 `uint32_t` 49.7 天溢出
- [x] `modbus_crc.c/.h`：纯手写 CRC-16（初值 `0xFFFF`、多项式 `0xA001`），5 组标准向量 5/5 PASS
- [x] 二进制 HEX 收帧：替代 `%s` 打印，防止 Modbus 报文 `0x00` 截断
- [x] `modbus_regs.c/.h` + `0x03` 读保持寄存器（数据大端、CRC 小端）
- [x] `0x06` 写单个保持寄存器 + 按位掩码联动控制 LD1–LD8
- [x] `0x10` 写多个保持寄存器 + ADC1 自校准采样（mV 定点数实时同步至寄存器 `0x0001`）
- [x] 异常码 `01 / 02 / 03`、广播地址 `0x00` 静音处理与 8 项边界压测（8/8 PASS）
- [x] 量产加固：防加法溢出、响应缓冲防栈溢出、`HAL_UART_AbortReceive` 替换 `DMAStop`、`mb_stats_t` 通信统计结构体
- [ ] 真板实测：Modbus Poll 1000 帧 0 误码 + MAX485 `TC` 换向逻辑分析仪波形

## 阶段实测截图

### `0x06` 写寄存器联动控制 LED（`01 06 00 00 00 55 49 F5` → LD1/3/5/7 点亮）

![Modbus 0x06 LED Control](docs/evidence/01-sim-modbus-06-led.jpg)

### `0x10` 写多个寄存器联动控制 LED（`01 10 00 00 00 02 04 00 0A 00 0B 92 6A` → 回 `01 10 00 00 00 02 41 C8`，LD2/LD4 点亮）

![Modbus 0x10 Write Multiple Registers](docs/evidence/02-sim-modbus-10-led.png)

### ADC1 自校准实时采集与 `0x03` 读取（R38 `1.65V → 0x0673(1651mV)`，`2.50V → 0x09C6(2502mV)`）

![Modbus 0x03 ADC Voltage Sync](docs/evidence/03-sim-modbus-adc-mv.png)

### 异常码 `01 / 02 / 03` 响应与广播地址 `0x00` 静音全亮 LED（5 项同屏实测）

![Modbus Exception and Broadcast](docs/evidence/04-sim-exception-broadcast.png)

### 传输层异常静音拦截（CRC 错 / 错从站地址 / 短帧 均 0 回复）

![Modbus Silent Drop](docs/evidence/05-sim-silent-drop.png)
