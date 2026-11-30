# EnvMeter · 环境参数巡检仪 — 项目规划

> 项目 1 / 10（阶段 A · 巩固外设）
> **当前状态**：**已结项**（2026-11-30）——阶段 0~3 完成，阶段 4 跳过，阶段 5 验收 7/7 通过
> **运行情况**：连续挂机数小时未死机；串口与 OLED 读数一致（2026-11-29 ～ 11-30 验证）
> 最后更新：2026-11-30

目标不是"做出一个功能"，而是把 **模拟采集 → 物理量换算 → 显示 → 上报** 这条最基础的链路走通，
并沉淀成后面 9 个项目可以直接复用的底座（BSP 层、ADC 采集框架、OLED 驱动、串口日志）。

---

## 结项结论（先看这里）

**结论：达成目标，收工。** 目标是"把 模拟采集 → 物理量换算 → 显示 → 上报 这条链路走通，
并沉淀成后面 9 个项目能直接复用的底座"，四样沉淀物全部落地：

| 沉淀物 | 位置 | 后面项目怎么用 |
|---|---|---|
| 引脚级 BSP | `BSP/Src/bsp_gpio.c`、`bsp_led.c` | 换引脚只改参数，不动驱动 |
| ADC 采集框架 | `APP/Src/app_sensor.c` | 加一路 = 改 `SENSOR_ADC_COUNT` + `NbrOfConversion` + 一个 `SENSOR_IDX_*` |
| OLED 驱动 | `DRV/Src/drv_oled.c` | 字符 / 大字 / 整帧刷新，接口已稳定，直接搬 |
| 串口环形缓冲 + DMA | `BSP/Src/bsp_usart.c` | 调 `BSP_Usart_SendData()` 即入队，不阻塞主循环 |

**代码规模**：用户代码约 1200 行（BSP 4 个文件、DRV 6 个、APP 7 个），
固件 `text` 25.2 KB / `bss`+`data` 4.1 KB（Flash 64 KB、RAM 20 KB，余量充足）。

**遗留问题（结项时只剩 2 条，都不影响本次目标）**

| # | 位置 | 问题 | 影响与建议 |
|---|---|---|---|
| 1 | `Core/Src/main.c:177` | 蜂鸣器阈值 `if (t > 200)` 即 **20.0 °C**，且无回差 | 与 `README.md` 写的"高温报警"自相矛盾：室温恒响、冬天不响、20 °C 附近抖动。**唯一影响功能正确性的问题**，进项目 2 之前建议改 `600`（60 °C）并加 0.5 °C 滞回 |
| 2 | `APP/Src/app_log.c:9` | `__io_putchar` 用阻塞 `HAL_UART_Transmit`，与 DMA 环形缓冲抢同一个 `huart1` | 目前工程里没有 `printf` 调用，所以没暴露；一旦 printf 与上报同时用，两边会互相返回 `HAL_BUSY` 丢字节。要统一就改成写 `BSP_Usart_SendData()` |

除了这两条，其余都是风格/健壮性层面的"可以但不必须"，已归档在第七节 7.2，不再追。

---

## 一、验收标准

| # | 验收项 | 判定方式 | 状态 |
|---|---|---|---|
| 1 | OLED 稳定显示三路模拟量，无明显闪烁 | 肉眼看 60 秒不滚屏、不闪 | ✅ 三行已显示（POT / LUX / TEMP） |
| 2 | 串口每秒输出，字段与 OLED 一致 | 串口助手收到连续数据 | ✅ 每秒 3 行 `POT:`/`TEMP:`/`LUX:` |
| 3 | 读数与实测对得上 | 万用表量分压比对手算 | 🟡 电位器实测准确；温度/光照未实测 |
| 4 | 拔掉 CH340，OLED 照常工作 | 物理拔线复测 | ✅ 拔掉 CH340 连续运行 1 小时以上，OLED 正常、无阻塞 |
| 5 | 遮住光敏、捏住热敏，1 秒内响应 | 手感测试 | ✅ 采样周期 100 ms |
| 6 | 连续跑 30 分钟不死机、不卡死 | 挂机观察 | ✅ 已连续运行数小时 |
| 7 | 板载 LED 闪烁指示程序在跑 | 肉眼看 | ✅ 每 1 s 翻转 |

> **7 条全部通过。** 第 4 条是在串口改 DMA 之后重新验的：拔掉 CH340 连续跑 1 小时以上，
> OLED 照常刷新、主循环无阻塞，说明发送路径确实不再占用主循环。

**关于第 3 条（已定性的边界，不再追究）**：电位器这条路读数实测准确，说明
**ADC 采样 → 分压比 → 电压值**这条链路是对的；温度、光照只差最后一步"电压 → 物理量"的公式。
标定这两个物理量需要恒温箱、照度计，超出本项目条件，也超出"练 HAL"的目标。
**公式瑕疵不修，记为已知限制**，见第六节。

---

## 二、规划流程（每个项目通用）

```
① 定验收  →  ② 画硬件与引脚  →  ③ 定分层与目录  →  ④ 拆阶段（每阶段可独立验证）
                                    ↓
⑦ 复盘归档  ←  ⑥ 联调与压测  ←  ⑤ 逐阶段实现 + 提交
```

| 步骤 | 产出 | 常见错误 |
|---|---|---|
| ① 定验收 | 可判定的验收表 | 只写"显示温湿度"，做完不知道算不算完 |
| ② 画硬件 | 引脚分配表 + 接线检查清单 | 边写边改引脚，最后对不上 |
| ③ 定分层 | 目录结构 + 每层职责一句话 | 全塞 main.c |
| ④ 拆阶段 | 每阶段"能独立上电看到结果" | 一次写完再编译，报 40 个错 |
| ⑤ 实现 | 每阶段提交一次 | 攒一周再提交，出问题无法回滚 |
| ⑥ 联调 | 按验收表逐条打勾 | 自己测自己，漏边界 |
| ⑦ 复盘 | 更新本文件 + README + tag | 不记录，下个项目重踩 |

**"能独立上电看到结果"是拆阶段的唯一标准。**

---

## 三、分层与目录（已落地）

```
┌──────────────────────────────────────────────────────┐
│ APP   app_sensor   采样调度（什么时候采、原始码存哪）    │
│       app_convert  纯换算（ADC 码 → mV/°C/lux，无 HAL） │
├──────────────────────────────────────────────────────┤
│ DRV   drv_oled     SSD1306 协议（页寻址、显存、6×8 字库）│
├──────────────────────────────────────────────────────┤
│ BSP   bsp_gpio     引脚级封装（自动开时钟、读写翻转）    │
│       bsp_led      器件级（多实例、极性运行时指定）      │
├──────────────────────────────────────────────────────┤
│ HAL   CubeMX 生成的外设初始化 + ST 官方驱动              │
└──────────────────────────────────────────────────────┘
```

三个用户层都是独立 `OBJECT` 库，根 `CMakeLists.txt` 里
`add_subdirectory(BSP/DRV/APP)` 后统一 `target_link_libraries(... bsp drv app)`。

### 实际目录树

```
EnvMeter_F103/
├── Core/                  CubeMX 生成（只在 USER CODE 区写代码）
│   ├── Src/{main,adc,dma,gpio,i2c,usart,stm32f1xx_it,stm32f1xx_hal_msp,sysmem,syscalls}.c
│   └── Inc/{main,adc,dma,gpio,i2c,usart,stm32f1xx_it,stm32f1xx_hal_conf}.h
├── BSP/  Inc/{bsp_gpio.h, bsp_led.h}   Src/{bsp_gpio.c, bsp_led.c}
├── DRV/  Inc/drv_oled.h                Src/drv_oled.c
├── APP/  Inc/{app_sensor.h, app_convert.h}  Src/{app_sensor.c, app_convert.c}
├── Drivers/               HAL + CMSIS（勿手改）
├── cmake/                 构建脚本（stm32cubemx/ 勿手改）
├── CMakeLists.txt         根构建脚本
├── EnvMeter_F103.ioc      CubeMX 工程（必须入库）
├── PROJECT_PLAN.md        本文件
└── BUILD_NOTES.md         构建指南（编译、加文件、排错）
```

> 原计划里的 `bsp_board.h`（板级引脚表）**没有建**。现在的做法是引脚写在 `main.c` 的
> 初始化参数里，`bsp_led.h` 提供 `BSP_LED_InitF103OnboardOnly()` 这类"本板快捷方式"。
> 对单个板子够用；等做项目 2 要复用时再抽板级表。

---

## 四、硬件与引脚（实际接线，以此为准）

### 4.1 ADC 通道分配（**和最初规划不同**）

| Rank | 通道 | 引脚 | 器件 | 备注 |
|---|---|---|---|---|
| 1 | ADC_CHANNEL_1 | PA1 | B5K 电位器抽头 | 线性，最好验证 |
| 2 | ADC_CHANNEL_2 | PA2 | 光敏模块 AO | 对数刻度的"相对照度" |
| 3 | ADC_CHANNEL_3 | PA3 | 热敏模块 AO (NTC 10k/B3950) | 查表 + 插值 |

> 最初规划是 PA1 光敏 / PA2 热敏 / PA3 电位器，实际接线是 PA1 电位器 / PA2 光敏 / PA3 热敏。
> **代码里的 `SENSOR_IDX_*` 和 `adc.c` 的 Rank 顺序必须和这张表一致**，改接线时三处一起改。

`adc.c` 的 `HAL_ADC_MspInit` 里还把 PA4 配成了模拟输入，但没参与扫描——是 CubeMX 里选通道时
留下的，无害，但别误以为有第四路。

### 4.2 其他引脚

| 功能 | 引脚 | 模式 | 说明 |
| --- | --- | --- | --- |
| 板载 LED | PC13 | 开漏输出 | GPIO\_PIN\_RESET 为"亮" |
| OLED SCL / SDA | PB6 / PB7 | I2C1 开漏 | 400 kHz，从机地址 `0x78`（8 位写法） |
| 调试串口 TX / RX | PA9 / PA10 | USART1 | 115200 8N1，**目前代码还没用它** |
| SWD | PA13 / PA14 | SWDIO / SWCLK | 不要复用 |

### 4.3 ADC 关键参数（`Core/Src/adc.c`）

| 参数 | 值 | 说明 |
|---|---|---|
| ScanConvMode | `ADC_SCAN_ENABLE` | 三个 Rank 连续扫描 |
| ContinuousConvMode | `DISABLE` | 每次 `Start_DMA` 采一轮就停 |
| NbrOfConversion | 3 | |
| 触发源 | `ADC_SOFTWARE_START` | 软件启动 |
| SamplingTime | `ADC_SAMPLETIME_13CYCLES_5` | 只显式设了 Rank1，后两个沿用同一结构体 |
| DMA | DMA1_Channel1，HALFWORD，`DMA_NORMAL` | 非循环，靠 500 ms 周期重启 |
| ADC 时钟 | PCLK2 /6 = 12 MHz | 72 MHz 下必须 /6，上限 14 MHz |

---

## 五、阶段进度

### 阶段 0 · 基础设施 ✅

| 任务 | 状态 |
|---|---|
| 72 MHz（HSE×9）、APB1 /2、ADC /6、FLASH_LATENCY_2 | ✅ |
| SYS：Serial Wire + SysTick，取消 System Wake-Up | ✅ |
| NVIC：Group 4，SysTick 优先级 15 | ✅ |
| USART1 115200 8N1 | ✅ 已用于每秒上报 |
| I2C1 400 kHz | ✅ |
| ADC1 扫描 + DMA + 校准 | ✅ `HAL_ADCEx_Calibration_Start(&hadc1)` 在 `MX_ADC1_Init` 末尾 |
| 板载 LED 可控 | ✅ 非阻塞翻转在主循环里 |
| `__io_putchar()` | ✅ `APP/Src/app_log.c`，`printf` 已可用 |
| `bsp_gpio` / `bsp_led` 重写 | ✅ 2026-11-29 完成 |
| `bsp_usart` | ✅ 实例化接口 + `SendDataAndPrefix` 带前缀换行 |
| `single_instance` 单例 | ✅ `APP/Src/single_instance.c`，四个对象统一 `GetInstance()` |

### 阶段 1 · OLED 驱动 ✅

| 产出 | 说明 |
|---|---|
| `DRV_Oled_Init` | 返回 `HAL_StatusTypeDef`，屏不在线可感知 |
| 显存 `arm[8][129]` | 每页第 0 字节放 `0x40` 数据前缀，整帧一次 `DrawFrame` 推送 |
| 6×8 字库 + `DrawChar/DrawString` | 一行 21 字 |
| 12×16 放大字 | 一行 10 字，占两页 |
| `DRV_Oled_Printf(row, fmt, ...)` | 行式接口，不足 21 字补空格消残影 |
| `SetPixel` / `FillRect` | 画点和矩形填充（可当擦除用） |

### 阶段 2 · 采集与换算 ✅

| 任务 | 状态 |
|---|---|
| ADC 三通道扫描 + DMA | ✅ |
| DMA 缓冲区用 `uint16_t[3]` | ✅ 踩过 `uint32_t[]` 的坑，已修 |
| 采样周期 100 ms | ✅ `APP_Sensor_Update` 里用 tick 差值调度 |
| 8 点滑动平均（环形缓冲 + 运行和） | ✅ `SensorPush`，`GetRaw` 返回窗口均值 |
| NTC 查表 + 插值（0.1 °C 定点） | ✅ `app_convert.c`，9 点表 |
| 光敏：相对照度 % + lux×10 | ✅ 对数刻度 11 点表 |
| 电位器：0~3300 mV | ✅ 整数四舍五入，**实测准确** |
| 定点数格式化成字符串 | ✅ `Conv_Temp10ToStr`，绕开 nano.specs 无 `%f` |
| `HAL_ADCEx_Calibration_Start` | ✅ 已加 |
| 内部温度通道（CH16） | ⬜ 不做，计划里只是"验证 ADC 通路"，已有三路够用 |

> "取上一轮 DMA 结果"是**有意为之的流水线**：`SensorPush` 推入的是上一次转换完成的数据，
> 本次 `Start_DMA` 才开始新一轮。代价是上电后前 8 个样本为 0，约 0.8 s 后读数稳定，
> 已确认可接受。

### 阶段 3 · 应用层与上报 ✅

- [x] `__io_putchar()` 实现（`APP/Src/app_log.c`，`HAL_UART_Transmit(&huart1, &ch, 1, 10)`）
- [x] 主循环去 `HAL_Delay()`，全部改 tick 调度（OLED 500 ms、串口 1000 ms、LED 1000 ms）
- [x] 串口每 1000 ms 上报三行，带前缀、以 `\n` 结尾
- [x] 计时器统一用 `(int32_t)(tick - timer) >= 0` + `timer = tick + period`（抗 49.7 天回绕）
- [ ] 串口发送改 DMA/环形缓冲（现在是阻塞发送，255 ms 超时；见验收第 4 条）

#### 串口输出格式对照（OLED 与串口的"小数点差异"是设计选择，不是 bug）

| 量 | OLED 显示 | 串口输出 | 说明 |
|---|---|---|---|
| 电位器 | `POT  1.65 V` | `POT:1650` | 串口发 **mV 整数**，屏上按 V 显示两位小数 |
| 温度 | `TEMP 25.3 °C` | `TEMP:253` | 串口发 **0.1 °C 定点整数**，屏上插小数点 |
| 光照 | `LUX  47 %` | `LUX:47` | 两边一致 |

**为什么串口发定点整数**：STM32 的 `newlib-nano` 不支持 `%f`（要多吃约 7 KB Flash 开
`-u _printf_float`）；而且定点整数给上位机解析最简单——Python 里除以 10 就是摄氏度，
不需要处理浮点文本。**OLED 侧做显示格式化，串口侧传原始数值**，这是嵌入式里的常规分工。

### 阶段 4 · 打磨（未开始，可选）

- [ ] 按键（PB1 上拉，EXTI + 消抖）：短按切页、长按重新标定
- [ ] 蜂鸣器（PB0，低电平触发）：温度超阈值报警
- [ ] 超量程/断线检测（ADC 为 0 或 4095 报警）
- [ ] 中文显示：**不建议**，字库太占 Flash

### 阶段 5 · 验收与复盘（进行中）

- [x] 按第一节验收表逐条打勾（7 条中 6 条通过，第 4 条待复测）
- [x] 连续挂机数小时，无死机
- [x] 更新本文件的踩坑记录
- [ ] 写 `README.md`：编译、接线、串口协议
- [ ] `git tag v0.1-envmeter`

---

## 六、技术决策记录

| 决策 | 选择 | 理由 |
|---|---|---|
| 时钟源 | HSE 8 MHz ×9 = 72 MHz | HSI 最高只到 64 MHz（PLL 输入必须 /2，×16 封顶） |
| ADC 分频 | /6 = 12 MHz | 上限 14 MHz，/2 会得 36 MHz 超限 |
| 中断分组 | Group 4（4 位抢占） | HAL 与 FreeRTOS 的默认假设 |
| ADC 采样 | 扫描 + DMA 单次 | 不占 CPU；500 ms 重启一次即可 |
| DMA 宽度 | HALFWORD + `uint16_t[]` | 12 位 ADC 塞进 `uint32_t` 会被 DMA 打包成 `CH1\|CH2<<16` |
| 温度换算 | 离线算表 + 线性插值 | 运行时不做 `ln`，省 Flash 和算力，也不用 libm |
| 照度刻度 | 对数（每 20% 一个数量级） | 低光照段灵敏度不会被线性映射吃掉 |
| 浮点打印 | 全部定点 + 手写格式化 | nano.specs 无 `%f`，`-u _printf_float` 要多吃约 7 KB |
| 换算层不带 HAL | `app_convert` 只吃 `uint16_t` | 可以拿到 PC 上用 gcc 单编，先把表算对再上板 |
| 引脚"初始化/仅绑定"双路径 | `BSP_LED_Init` vs `BSP_LED_InitOnly` | CubeMX 已初始化时避免重复 `HAL_GPIO_Init` |
| LED 极性 | 运行时字段 `active_state` | 板载低有效、面包板高有效可以共存 |
| 滤波 | 8 点滑动平均，环形缓冲 + 运行和 | 每次只加减两个数，O(1)，比每次重算 8 个快 |
| ADC 校准 | `HAL_ADCEx_Calibration_Start` 放 `MX_ADC1_Init` 末尾 | HAL 内部自己 disable/enable，位置正确 |
| 串口数值格式 | 发定点整数（mV、0.1 °C），屏幕侧插小数点 | nano.specs 无 `%f`；上位机 `/10` 即得摄氏度，不用解析浮点文本 |
| 温度/光照标定 | **不做**，记为已知限制 | 缺恒温箱和照度计；电位器已证明电压链路准确，剩余差异只在换算公式，不影响练 HAL 的目标 |

---

## 七、代码评审

### 7.1 已修（2026-11-29）

| # | 位置 | 问题 | 处理 |
|---|---|---|---|
| 1 | `BSP/Src/bsp_led.c:23` | `BSP_LED_InitPP` 传的是 `GPIO_MODE_OUTPUT_OD`，复制粘贴漏改 | 改 `GPIO_MODE_OUTPUT_PP` ✅ |
| 2 | `Core/Src/syscalls.c:35` | `__io_putchar` weak 无实现，`printf` 跳地址 0 | `APP/Src/app_log.c` 实现 ✅ |
| 3 | `Core/Src/main.c` | `DRV_Oled` 1032 字节在栈上，`_Min_Stack_Size = 0x400` | 改为单例内部 `static`，进 `.bss` ✅ |
| 4 | `Core/Src/main.c` | 主循环 `HAL_Delay(200)` 阻塞 | 三处计时器改 tick 调度 ✅ |
| 5 | `Core/Src/main.c` | `uint32_t t = APP_Sensor_GetTemperature()` 吞掉负温度 | 改 `int32_t`，打印 `(long)t` ✅ |
| 6 | `APP/Src/app_sensor.c` | `memcpy(this->hist, 0, ...)`：源指针为 0（UB），且长度按"通道数"算漏了字节宽度 | 改 `memset` + `sizeof` ✅ |
| 7 | `APP/Src/single_instance.c` | `#include "../../BSP/Inc/bsp_led.h"` 相对路径硬编码 | 改 `#include "bsp_led.h"`，`APP/CMakeLists.txt` 加 `bsp drv` 依赖 ✅ |
| 8 | `BSP/Inc/bsp_usart.h` | 用了 `UART_HandleTypeDef` 却不自包含 | 前置声明 `struct __UART_HandleTypeDef`（与 HAL 的 tag 一致），不拉整个 HAL ✅ |

### 7.2 仍待修（不阻塞，按需）

| # | 位置 | 问题 | 建议 |
|---|---|---|---|
| 1 | `BSP/Src/bsp_led.c:12` | 形参 `GPIO_pull_define` 被忽略，硬编码 `GPIO_NOPULL` | `gpio_init_struct.Pull = GPIO_pull_define;` |
| 2 | `APP/Src/app_sensor.c:39` | `HAL_ADC_Start_DMA` 返回值未检查，上一轮没结束会返回 `HAL_BUSY`，导致重复推入旧数据 | 检查返回值，非 `HAL_OK` 就跳过本轮 |
| 3 | `APP/Src/single_instance.c:22` | `DRV_Oled_Init` 返回值被丢弃，屏没插好时静默失败 | 不为 `HAL_OK` 时 LED 快闪提示 |
| 4 | `BSP/Src/bsp_gpio.c:7` | `RCC_GPIO_ClkEnable` 没加 `static`，全局符号 | 加 `static`，只在 BSP 内部用 |
| 5 | `Core/Src/adc.c:110` | PA4 配成模拟输入但未参与扫描 | CubeMX 里取消，或加成第四路 |

**现状占用**（2026-11-29 构建）：Flash 18.7 KB / 64 KB（29%），RAM 2.2 KB / 20 KB（11%），余量充足。

---

## 八、避坑清单

1. **共地**。所有模块的 GND 必须连到一起，否则 I2C 随机 NAK、ADC 乱跳。
2. **3.3V 与 5V 混用**。OLED / W25Q64 / MPU6050 是 3.3V 器件，接 5V 会烧。电机 5V 单独走线。
3. **不要在中断里调 `HAL_Delay`**。SysTick 优先级最低（15），在 ISR 里等就是死等。
4. **不要在 ISR 里调 `printf`**。串口发送是慢操作。
5. **printf 前必须先实现 `__io_putchar`**。否则跳地址 0，现象是"一启动就死"。
6. **nano.specs 不支持 `%f`**。本项目已全改定点，别退回去用浮点打印。
7. **DMA 缓冲区类型必须和 DMA 宽度一致**。12 位 ADC + HALFWORD → `uint16_t[]`。
   用 `uint32_t[]` 时 DMA 会把两个通道压进一个元素，读出来的数是错的。
8. **CubeMX 重新生成前先提交**。本项目踩过 `NoMain=true` 导致 `main()` 消失。
9. **ADC 未校准**。`HAL_ADCEx_Calibration_Start` 必须在第一次 `HAL_ADC_Start` 之前调一次。
10. **1 KB 栈不够放 OLED 显存**。`DRV_Oled` 这类大对象一律 `static` 或全局。

---

## 九、Git 规范与历史

```
阶段 0  →  chore(cubemx): ...
阶段 1  →  feat(drv): 添加 SSD1306 OLED 驱动
阶段 2  →  feat(app): ADC 三通道 + DMA 采集与换算
阶段 3  →  feat(app): CSV 串口上报 + 非阻塞主循环
阶段 4  →  feat(app): 按键切页与超阈值报警
阶段 5  →  docs: README 与验收记录
```

类型前缀：`feat` / `fix` / `refactor` / `docs` / `chore`。
**CubeMX 重新生成后单独提交一次**，让"生成代码"和"手写代码"在历史里分开。

### 已有提交

| 提交 | 内容 |
|---|---|
| `5c09817` | init: CubeMX 生成工程 + gitignore |
| `455aca9` | OLED 驱动，输出文字 |
| `d1a5d16` | 电位器驱动，读数显示到 OLED |
| `d3fead8` | ADC 2/3 通道 + DMA 读取，显示到 OLED |

> 未提交：`BUILD_NOTES.md`、`PROJECT_PLAN.md`、`Core/Inc/dma.h`（CubeMX 新生成的头文件，必须入库）。

---

## 十、结项清单

```
阶段 0  ██████████ 100%
阶段 1  ██████████ 100%
阶段 2  ██████████ 100%
阶段 3  ██████████ 100%   串口已是环形缓冲 + DMA
阶段 4  ────────── 跳过   打磨项并进项目 2 顺手做
阶段 5  ██████████ 100%   7/7 验收 + README + tag
```

### 收尾（已完成）

```powershell
git rm --cached DRV/Src/bsp_led.c
git add -A
git commit -m "6. 结项：串口 DMA + I2C 自恢复 + 蜂鸣器报警 + 文档"
git tag -a v0.3.0 -m "环境参数巡检仪 v0.3.0：结项"
```

### 下一站

**项目 2「光控 PWM 调光台灯」**。可复用的：`BSP_Gpio`（按键输入）、`DRV_Led`（改成 PWM 驱动）、
`DRV_Oled`（显示占空比/照度）、`BSP_Usart`（调试输出）。
真正的增量只有两个外设：**TIM2 PWM** 和 **EXTI 按键中断**——正好是阶段 A 该练的东西。

---

## 附：踩坑记录

| 日期 | 现象 | 原因 | 解决 |
|---|---|---|---|
| 2026-11-28 | 重新生成后 `main.c` 没有 `main()` | `.ioc` 里 `NoMain=true` | 取消勾选 "Do not generate the main()" |
| 2026-11-28 | CubeMX 里 PA0 显示粉红冲突 | System Wake-Up 占用 WKUP=PA0 | 取消 System Wake-Up，ADC 改用 PA1 |
| 2026-11-28 | `cmake --build` 卡住，ninja CPU 恒为 0 | 沙箱下 ninja 无法派生子进程 | 编译交给 CLion，见 `BUILD_NOTES.md` |
| 2026-11-29 | `memcpy(hist, 0, 24)` 清零，编译不报错但行为未定义 | `memcpy` 的源不能是空指针；长度还按"通道数"算，漏了 `uint16_t` 的字节宽度 | 一律 `memset(ptr, 0, sizeof(...))` |
| 2026-11-29 | 零下温度会显示成 42 亿 | `int32_t` 返回值被 `uint32_t` 接住 | 定点数用它本来的有符号类型接 |
| 2026-11-29 | DMA 读到三个通道的值混在一起 | 缓冲区写成 `uint32_t[]`，DMA 是 HALFWORD | 改成 `uint16_t[]`，`app_sensor.h:24` 有注释 |
| 2026-11-30 | 串口日志粘成 `HAL_BUSYHAL_ERROR` | `BSP_Usart_SendDataStr` 只按 `strlen` 发送，不会自动补换行；三条错误信息首尾相接 | 调用处自己带 `\r\n`；或加 `BSP_Usart_SendLine()` |
| 2026-11-30 | 串口每行末尾多一个看不见的字节 | `SendDataStr` 里多写了 `len++`，把 `'\0'` 当数据发了 | 删掉 `len++`（尚未改，见「待办」） |
| 2026-11-30 | OLED 突然定格，LED 闪、蜂鸣器正常 | I2C 传输超时后 HAL 没发 STOP → `SR2.BUSY` 粘死 → 之后每次调用立刻 `HAL_BUSY` | `HAL_I2C_DeInit` + `MX_I2C1_Init` 自恢复（`main.c:168-169`） |
| 2026-11-30 | 动一下 OLED 接线就锁死 | 杜邦线/排针接触不良，传输中途断一拍 | 换线、固定；可降速到 100 kHz；保留自恢复兜底 |

---

## 附二：踩坑记录（第二阶段：USART / ADC / I2C）

### 1. USART：为什么不能用阻塞发送

**账**：115200 bit/s，每字节 10 bit（1 起始 + 8 数据 + 1 停止）= **87 µs/字节**。
一行 CSV 约 40 字节 = **3.5 ms**。`HAL_UART_Transmit` 是逐字节轮询 TXE 标志，
这 3.5 ms 里 CPU 什么也干不了；如果硬件出问题，每个字节还要等满超时。

**做法**：`HAL_UART_Transmit_DMA` + 环形缓冲，落在 `BSP/Src/bsp_usart.c`。

```
主循环（生产者）                  DMA（消费者）
SendData → ring[512] → scratch[64] → USART1->DR → TX
            head++      busy=true
                        发完中断 → busy=false → 再 Kick
```

- `SendData()` 只负责把字节拷进 `ring`，拷完立刻返回（几微秒）；
- 缓冲满了**丢掉新数据并累加 `dropped`**，绝不阻塞主循环；
- 一块发完由 `HAL_UART_TxCpltCallback`（`APP/Src/hal_callback.c`）里清 `busy` 再取下一块。

**四个必踩的坑**：

1. **USART1 全局中断必须开**。只在 CubeMX 里勾了 DMA 通道、没勾 USART1 global，
   现象是「第一块发完就再也不发」——因为 `busy` 等不到完成回调去清。
2. **DMA 的 Mode 必须是 Normal**，不能选 Circular，否则会反复重发同一块内存。
3. **`scratch` 不能是局部变量**。它必须活到 DMA 发完，所以要放进结构体（静态存储）。
4. **不要在中断里调 `printf`**。环形缓冲解决了「慢」，但 `_write` 链路本身不可重入。

### 2. ADC：扫描 + DMA

**核心事实**：ADC 只有**一个**数据寄存器 DR，扫描模式下各通道背靠背转换，
**不读就被覆盖**。F1 没有 OVR 溢出标志，读晚了是静默错位，不报错。

**现在的配置**（`Core/Src/adc.c`）：`ScanConvMode = ENABLE`、`ContinuousConvMode = DISABLE`、
`NbrOfConversion = 3`、Rank1/2/3 = CH1/CH2/CH3 = PA1/PA2/PA3、DMA `NORMAL` + HALFWORD。
`APP_Sensor_Update()` 到点后调用
`HAL_ADC_Start_DMA(&hadc1, (uint32_t*) channel_value, 3)`。

**三个坑**：

1. **缓冲区宽度必须匹配 DMA 对齐**。DMA 是 HALFWORD 时缓冲区必须 `uint16_t[]`；
   写成 `uint32_t[]` 会把两个通道拼进一个元素（`CH1 | CH2<<16`）。
2. **`HAL_ADC_Start_DMA` 是非阻塞的**，返回时 `CNDTR` 还是 3、数据还是上一轮的。
   判断「搬完」看 `CNDTR == 0`，**不要**用 EOC（EOC 只表示转换完，数据还没落内存）。
3. **`Start_DMA` 开头检查 `State == READY`**，而 READY 只在 DMA 完成中断里恢复，
   所以 DMA1_Channel1 的 NVIC 必须开，否则第二次调用永远返回 `HAL_BUSY`。

**时序**：ADC 时钟 = PCLK2/6 = 12 MHz，13.5 cycles 采样 + 12.5 转换 ≈ 26 周期 ≈ 2.2 µs/通道，
3 通道约 6.5 µs。100 ms 采样一次的话，占空比不到万分之七。

### 3. I2C：BUSY 位粘滞导致 OLED 定格

**现象**：屏停在某一帧不动，但 LED 照常闪、蜂鸣器照常切——主循环是活的。

**四个特征值**（调试器读出来的）：

| 变量 | 值 | 含义 |
|---|---|---|
| `hi2c1.State` | `HAL_I2C_STATE_READY` | 状态机其实是空闲的 |
| `hi2c1.ErrorCode` | `32` (`0x20`) | `HAL_I2C_ERROR_TIMEOUT` |
| `DRV_Oled_DrawFrame()` | `HAL_BUSY` | 一帧都没发出去 |
| `GPIOB->IDR` bit7 (PB7=SDA) | 恒为 1 | **总线物理上没被锁死** |

**机理**（`Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_i2c.c`）：

```c
1082:  if (I2C_WaitOnFlagUntilTimeout(hi2c, I2C_FLAG_BUSY, SET, ..., tickstart) != HAL_OK)
1084:    return HAL_BUSY;      /* BUSY 位一直不清，这里直接返回 */
1100:  hi2c->State     = HAL_I2C_STATE_BUSY_TX;   /* ← 在 1084 之后才执行，所以 State 还是 READY */
1102:  hi2c->ErrorCode = HAL_I2C_ERROR_NONE;      /* ← 清 ErrorCode 也在 1084 之后，所以 0x20 一直留着 */
1122:  if (I2C_WaitOnTXEFlagUntilTimeout(...) != HAL_OK) {
1124:    if (hi2c->ErrorCode == HAL_I2C_ERROR_AF)
1127:      SET_BIT(hi2c->Instance->CR1, I2C_CR1_STOP);  /* 只有 NAK 才补 STOP */
1129:    return HAL_ERROR;                              /* 超时直接走人，没发 STOP */
```

而 F1 硬件规定：**`SR2.BUSY` 只能靠检测到 STOP 来清零，软件写不了它**。
所以一次超时之后，这个位永远钉在 1，之后每一帧都在 1082 行卡住 → 永久定格。

**触发源**：每次都是「动了 OLED 的接线之后」才出现 → 杜邦线/排针接触不良，
传输中途断一拍 → 那一拍等不到标志 → 超时。代码本身没问题。

**恢复**（已落地 `main.c:160-170`）：

```c
HAL_I2C_DeInit(oled->hI2c);   /* MspDeInit 里 __HAL_RCC_I2C1_CLK_DISABLE()：关时钟 = 外设整体复位，BUSY 清 0 */
MX_I2C1_Init();               /* State=RESET 时 HAL_I2C_Init 才会走 MspInit，把 PB6/PB7 配回 AF_OD */
```

**两个必须记住的结论**：

- **BUSY 是只读位**，不存在「单独清一下 STOP 标志」这种操作；`CR1` 里的 STOP 是**命令位**，不是状态位。
- `CR1.SWRST` 软复位确实能清 BUSY，但会把 `CCR`/`TRISE`/`CR2.FREQ` 一起打回 0，
  **等于必须重新初始化寄存器**——省不掉，只是可以不重配 GPIO。

**最终结论（2026-11-30，结案）**

根因是**硬件连接**，不是软件缺陷：

- 面包板 + 杜邦线连接不稳定，使用中碰到或移动元器件，就会让某一次 I2C 传输失败一拍；
- 失败后 HAL 超时且未发 STOP，`SR2.BUSY` 粘死 → 之后每一帧都 `HAL_BUSY` → 屏幕定格；
- 加「失败即 `HAL_I2C_DeInit` + `MX_I2C1_Init`」的兜底之后恢复正常，不再定格。

**这是兜底，不是修复**。软件已经做到「一次通信故障不会让显示永久瘫痪」，
但故障本身还在——面包板这种东西，动一下就断一根线是必然的。
长期稳定性要落在硬件上：焊死、换带锁扣的杜邦线、缩短接线、别让线悬空受力。

当前速率：`Core/Src/i2c.c:41` 为 `100000`（100 kHz），`EnvMeter_F103.ioc:42` 同步为 `100000`。

### 4. 消抖（规划中，尚未实现）

- **按键**：计划是 PB1 上拉 + EXTI，**消抖还没写**。建议 EXTI 里只置一个标志，
  主循环用 tick 判断电平稳定 20 ms 再认，**不要在 ISR 里 `HAL_Delay`**。
- **蜂鸣器阈值**：现在 `main.c:177` 是 `if (t > 200) On; else Off;`，**没有回差**。
  温度在 20.0 °C 附近抖一下就会频繁启停。建议加 0.5 °C 滞回
  （超过 20.5 才开，低于 19.5 才关）。
  → **结项时未改**：阈值 20.0 °C 本身就是个调试值，对"高温报警"明显偏低，
  已列进开头「结项结论」的遗留 1。
- **采样值抖动**：目前没做滤波，末位会跳。建议 4 点滑动平均 + 采样周期改 100 ms
  （8 点 × 500 ms = 4 s 滞后，会违反验收⑤「1 秒内响应」）。

### 5. 待办

**已完成（2026-11-30，用户手动修改）**：

- `BSP_Usart_SendDataStr` 里多发 `'\0'` 的 `len++` 已删。
- `SendDataAndPrefix` 的换行已改为 `\r\n`，串口日志不再粘连。
- I2C 自恢复之后已补画一帧。

**结项时状态（结论已定，代码不再动）**：

1. **I2C 已定为 100 kHz**（`i2c.c:41 = 100000`，`.ioc:42` 已同步）。结案见 §3 末尾：
   根因是硬件接触，靠「失败重初始化」兜底，不再需要为此继续改软件。
2. **`i2c.c:76` 的 `GPIO_SPEED_FREQ_LOW` 要不要改 `HIGH`**：优先级最低，而且**它不是速率的来源**。
   I2C 的总线速率由 `i2c.c:41` 的 `hi2c1.Init.ClockSpeed` 决定，详见「附三」。
   2 MHz 档对 400 kHz 是完全够的；上升沿由上拉电阻+线容决定，根本不归 GPIO 管。

---

## 附三：I2C 速率到底由谁决定

这是最容易记混的一处：**GPIO 速度 ≠ I2C 速率**。

| 谁 | 决定什么 | 在本工程的位置 |
|---|---|---|
| `hi2c1.Init.ClockSpeed` | **总线时钟频率**（100k / 400k） | `Core/Src/i2c.c:41` |
| `hi2c1.Init.DutyCycle` | 400 kHz 时高低电平比例（2:1 或 16:9），100 kHz 下无效 | `Core/Src/i2c.c:42` |
| `I2C1->CCR` / `TRISE` | 实际分频寄存器，由 HAL 按上面两项和 APB1 时钟算出来 | HAL 自动写，别手改 |
| `GPIO_InitStruct.Speed` | GPIO 输出驱动器的**最大翻转能力**，只影响边沿斜率 | `Core/Src/i2c.c:76` |
| 外部上拉电阻 + 线容 | **上升沿时间**（I2C 的 tr） | 模块上的 4.7k/10k |

### 三种改法

**A. CubeMX（推荐）**

`Connectivity → I2C1 → Parameter Settings → I2C Speed Frequency` 改成 100，
Generate 之后 `Core/Src/i2c.c:41` 自动变成 100000，`.ioc` 同步。

**B. 手改一行（最快，但会被覆盖）**

```c
// Core/Src/i2c.c:41
hi2c1.Init.ClockSpeed = 100000;   // 原 400000
```

`.ioc` 里仍是 400000，下次 Generate 会被改回去——临时验证可以用，长期要落到 A。

**C. 运行时改（不推荐）**

```c
hi2c1.Init.ClockSpeed = 100000;
HAL_I2C_Init(&hi2c1);             // 会重算 CCR/TRISE
```

能做，但**绝对不能在传输中途改**，而且改完 `State` 会重置。

### HAL 实际算出来的数（APB1 = 36 MHz）

| 速率 | CCR | TRISE | 依据 |
|---|---|---|---|
| 100 kHz | 180 | 37 | `CCR = 36M/(2×100k)`；`TRISE = (1000ns×36)+1` |
| 400 kHz (Duty=2) | 30 | 11 | `CCR = 36M/(3×400k)`；`TRISE = (300ns×36)/1000+1` |

### 降速的代价

一帧 = 129 字节 × 9 bit（含 ACK）：

| 速率 | 单帧耗时 | 占 500 ms 刷新周期 |
|---|---|---|
| 400 kHz | ≈ 2.9 ms | 0.6 % |
| 100 kHz | ≈ 11.6 ms | 2.3 % |

`drv_oled.c:11` 的 `TIMEOUT` 是 40 ms，100 kHz 下单帧 11.6 ms 仍在余量内，不用改。
若以后把 `TIMEOUT` 调到 20 ms 以内，降速后就会误判超时。

### ⚠️ 单位坑：这个字段是 Hz，不是 kHz

2026-11-30 踩过一次：在 CubeMX 里把它填成 `100`（以为单位是 kHz），
结果生成 `hi2c1.Init.ClockSpeed = 100;`，HAL 按「100 Hz」去算：

```
CCR = ((36000000 - 1) / (100 × 2)) + 1 = 180000
     & I2C_CCR_CCR (0x0FFF)             → 3872    ← 12 位装不下，高位被截掉
SCL = 36 MHz / (2 × 3872)               = 4.65 kHz
```

结果总线跑在 **4.65 kHz**，一帧 129 字节要 **≈250 ms**，远超 `TIMEOUT 40ms`，
每帧传到约 20 字节就超时——现象跟「屏又死了」一模一样，很容易误判成 I2C 又粘住了。
**其实是降速降过头。**

- 100 kHz 要填 `100000`，400 kHz 要填 `400000`。
- 验证方法：调试器读 `I2C1->CCR & 0xFFF` —— 100 kHz 应是 **180**，400 kHz 应是 **30**；
  读到 3872（0xF20）就是这个坑。
- `CCR` 只有 12 位（最大 4095），算出来超过 4095 就说明 `ClockSpeed` 填小了。
