# EnvMeter_F103

基于 STM32F103C8T6（Blue Pill）的环境参数小仪表：**电位器电压 / 热敏电阻温度 / 光敏电阻照度**三路模拟量，
OLED 本地显示，串口每秒上报一次，温度超过阈值时蜂鸣器报警。

- MCU：STM32F103C8T6，HSE 8 MHz × PLL9 = **72 MHz**
- 工具链：arm-none-eabi-gcc 13.3.1 + CMake + Ninja（STM32CubeCLT 1.18.0）
- 固件框架：STM32 HAL（CubeMX 生成 `Core/`，用户代码在 `BSP/` `DRV/` `APP/`）

---

## 功能

| 功能 | 实现 |
|---|---|
| 三路模拟量采集 | ADC1 扫描模式 + DMA1_Channel1，100 ms 一轮，8 点滑动平均 |
| 本地显示 | SSD1306 128×64 OLED，I2C1 100 kHz，6×8 字体，500 ms 整帧刷新 |
| 串口上报 | USART1 115200，环形缓冲 + DMA 发送，不阻塞主循环，1 s 一帧 |
| 运行指示 | 板载 LED（PC13）1 s 心跳 |
| 高温报警 | 蜂鸣器（PA0，低电平触发），温度 > 20.0 °C 时响 |
| I2C 容错 | 单帧发送失败自动 `DeInit` + 重新初始化，避免总线 BUSY 粘死导致屏永久定格 |

---

## 实物照片

四张拍于功能打通当天（2026-11-30），放在 [`docs/photo/`](docs/photo/)。

| 照片 | 说明 |
|---|---|
| ![整机俯视](docs/photo/01-overview.jpg) | 整机俯视：OLED 显示 `POT 3.29 V` / `LUX 32 %`（照度） / `TEMP 16.3 °C`，左侧黑色旋钮是 B5K 电位器 |
| ![接线全景](docs/photo/02-wiring.jpg) | 接线全景：Blue Pill 插在面包板中间，右侧 OLED（GND/VCC/SCL/SDA 四线），下方光敏模块 |
| ![OLED 特写](docs/photo/03-oled-face.jpg) | OLED 特写：三行读数每 500 ms 整帧刷新，无残影（字符不透明 + 整行先擦的实现见 `drv_oled.c`） |
| ![电位器拧到 1.15 V](docs/photo/04-pot-1v15.jpg) | 把电位器从 3.29 V 拧到 `1.15 V`：`LUX` 从 32 % 涨到 43 %——面包板被绿色 LED 照亮，光敏读数跟着上来，说明两路模拟量都在真实工作 |

> `TEMP` 显示 16~17 °C 是当时室温，绝对值未经标定（见「已知限制」第 2 条），
> 能看趋势，不能当温度计用。

---

## 硬件连接

### 引脚分配

| 引脚 | 功能 | 配置 | 说明 |
| --- | --- | --- | --- |
| PA0 | 蜂鸣器 | 推挽输出，**高电平 = 静音** | 模块为低电平触发 |
| PA1 | 电位器 | ADC1\_IN1（Rank1） | 0 \~ 3.3 V |
| PA2 | 光敏电阻 | ADC1\_IN2（Rank2） | 分压输出 |
| PA3 | 热敏电阻 NTC | ADC1\_IN3（Rank3） | 分压输出，10k / B3950 |
| PA9 / PA10 | USART1 TX / RX | 115200 8N1 | 接 CH340 等 USB-TTL |
| PA13 / PA14 | SWD | — | 下载调试 |
| PB6 / PB7 | I2C1 SCL / SDA | 开漏，100 kHz | OLED，上拉靠模块自带 |
| PC13 | 板载 LED | 开漏，**低电平点亮** | — |
| PD0 / PD1 | HSE 晶振 | 8 MHz | — |

### 接线要点

- **OLED 的 VCC 必须接 3.3 V**，不是 5 V（SSD1306 模块虽多标 3.3~5 V，但 SDA/SCL 上拉会随 VCC 走，5 V 会超 ADC/IO 耐压）。
- 三路模拟量模块的信号脚接 PA1/PA2/PA3，模块 VCC 一律 3.3 V。
- 串口接线 **TX↔RX 交叉**，并共地。
- 面包板 + 杜邦线的接触问题会导致偶发 I2C 传输失败（详见 `PROJECT_PLAN.md` 附二 §3），长期使用建议焊接或用带锁扣的线。

---

## 目录结构

```
EnvMeter_F103/
├── Core/                    CubeMX 生成：时钟、GPIO、ADC、I2C、USART、DMA、中断向量
│   ├── Inc/                 各外设 .h（huart1 / hi2c1 / hadc1 等句柄声明）
│   └── Src/                 main.c 里只写 USER CODE 区
├── Drivers/                 STM32F1 HAL + CMSIS（不要手改）
├── BSP/                     板级支持
│   ├── Inc/bsp_gpio.h       引脚对象封装（BSP_GpioPin）
│   ├── Src/bsp_gpio.c
│   ├── Inc/bsp_usart.h      串口环形缓冲 + DMA
│   └── Src/bsp_usart.c
├── DRV/                     器件驱动
│   ├── Inc/drv_oled.h       SSD1306 显存 + 6×8 / 12×16 字体渲染
│   ├── Src/drv_oled.c
│   ├── Inc/drv_led.h        LED（支持推挽/开漏、任意有效电平）
│   ├── Src/drv_led.c
│   ├── Inc/drv_buzzer.h     蜂鸣器
│   └── Src/drv_buzzer.c
├── APP/                     应用层
│   ├── Inc/app_sensor.h     采样调度 + 滑动平均
│   ├── Src/app_sensor.c
│   ├── Inc/app_convert.h    ADC 码 → 物理量（纯函数，可拿到 PC 上单测）
│   ├── Src/app_convert.c
│   ├── Src/app_log.c        __io_putchar：让 printf 走 USART1
│   ├── Src/hal_callback.c   UART/DMA 完成回调
│   ├── Inc/single_instance.h 各模块单例
│   └── Src/single_instance.c
├── cmake/                   工具链文件 + CubeMX 源清单（自动生成）
├── docs/photo/              实物照片（整机 / 接线 / OLED 特写 / 调光对比）
├── build/                   构建产物（已被 .gitignore 忽略）
├── EnvMeter_F103.ioc        CubeMX 工程文件
├── CMakeLists.txt           顶层构建脚本
├── PROJECT_PLAN.md          设计文档 + 验收标准 + 踩坑记录
├── BUILD_NOTES.md           构建指南（环境、加文件、常见报错）
└── README.md                本文件
```

---

## 软件分层

```
APP  ──► DRV  ──► BSP  ──► HAL ──► 硬件
 │        │        │
 │        └────────┴──► （DRV 也可以用 BSP 的引脚对象）
 └──────────────────────► 只做调度，不直接碰寄存器
```

- **BSP**：只依赖 HAL。`BSP_GpioPin` 把「端口 + 引脚」打包成一个对象，`BSP_Usart` 管发送缓冲。
- **DRV**：只依赖 BSP/HAL。器件级接口，说「开 / 关 / 显示」，不说「高 / 低」。
- **APP**：业务调度与物理量换算。`app_convert.c` 是**纯函数层**，不碰 HAL，换模块只改它。
- **Core/main.c**：只做三件事——调单例拿对象、按 tick 调度、组装输出。

### 单例

`APP/Src/single_instance.c` 为各模块提供 `XXX_GetInstance()`，首次调用时初始化，之后返回同一个静态实例：

```c
DRV_Oled*    oled   = DRV_Oled_GetInstance();    /* 内部 DRV_Oled_Init(&oled, &hi2c1, 0x78) */
DRV_Led*     led    = DRV_Led_GetInstance();     /* PC13，低电平点亮 */
APP_Sensor*  sensor = APP_Sensor_GetInstance();  /* &hadc1，周期 100 ms */
BSP_Usart*   usart  = BSP_Usart_GetInstance();   /* &huart1，115200 */
DRV_Buzzer*  buzzer = DRV_Buzzer_GetInstance();  /* PA0，低电平触发 */
```

---

## 数据流

```
ADC1（CH1/CH2/CH3 扫描）
   │ 每 100 ms 触发一次 HAL_ADC_Start_DMA()
   ▼
channel_value[3]  ──►  hist[3][8]（滑动窗口，和值/位置/计数）
   │
   ▼  APP_Sensor_GetRaw()：窗口平均
   │
   ├─ Conv_AdcToMillivolt()      ──► 电位器电压 mV
   ├─ Conv_AdcToTemperature10()  ──► 温度 ×10（246 = 24.6 °C）
   └─ Conv_AdcToLightPercent()   ──► 相对照度 0~100
   │
   ├─ 500 ms  → DRV_Oled_Printf(row 0/1/2) + DRV_Oled_DrawFrame()
   └─ 1000 ms → BSP_Usart_SendDataAndPrefix() ──► 环形缓冲 ──► DMA ──► USART1
```

**为什么分 DMA + 环形缓冲**：115200 下每字节 87 µs，一行 40 字节要 3.5 ms，
阻塞发送会让主循环卡顿；`hello` 级别的日志无所谓，但 CSV 连发就不行。

---

## 串口输出格式

上电后每秒输出三行（`\n` 结尾，无前缀头）：

```
POT:2048
TEMP:246
LUX:56
```

| 字段 | 含义 | 单位 |
|---|---|---|
| `POT:` | 电位器分压电压 | mV |
| `TEMP:` | 温度 ×10 | 0.1 °C（`246` = 24.6 °C，可为负） |
| `LUX:` | 相对照度 | 0~100（对数刻度，20 % ≈ 一个数量级） |

> 用整数而不是小数，是因为链接了 `--specs=nano.specs`，`printf("%f")` 不会输出任何字符。
> 需要小数时用 `Conv_Temp10ToStr()` 之类的定点格式化。

---

## 构建

### CLion（推荐）

打开工程目录，等待 CMake 配置完成，选择 `Debug`，点 Build。

### 命令行

```powershell
cmake -S . -B build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/Debug
```

产物：

```
build/Debug/EnvMeter_F103.elf
build/Debug/EnvMeter_F103.hex
build/Debug/EnvMeter_F103.bin
```

### 烧录

```powershell
STM32_Programmer_CLI -c port=SWD -w build/Debug/EnvMeter_F103.elf -rst
```

### 新增源文件

CMake 没有用 `file(GLOB)`，**必须手动登记**：

| 文件位置 | 改哪里 |
|---|---|
| `BSP/Src/*.c` | `BSP/CMakeLists.txt` 的 `BSP_SOURCES` |
| `DRV/Src/*.c` | `DRV/CMakeLists.txt` 的 `DRV_SOURCES` |
| `APP/Src/*.c` | `APP/CMakeLists.txt` 的 `APP_SOURCES` |
| `Core/Src/*.c` | 不用改，CubeMX 重新生成时自动加 |

更多构建细节见 [BUILD_NOTES.md](BUILD_NOTES.md)。

---

## 常见改动位置

| 想改什么 | 改哪里 |
|---|---|
| ADC 采样周期（默认 100 ms） | `APP/Src/single_instance.c:43` |
| 滑动平均窗口（默认 8 点） | `APP/Inc/app_sensor.h:14` 的 `SENSOR_FILTER_LEN` |
| 分压方向（传感器在 GND 侧还是 VCC 侧） | `APP/Inc/app_convert.h:34-35` |
| 基准电压 / 固定分压电阻 | `APP/Inc/app_convert.h:22-23` |
| NTC / LDR 查表数据 | `APP/Src/app_convert.c` |
| OLED 刷新周期（默认 500 ms） | `Core/Src/main.c:126` |
| 串口上报周期（默认 1000 ms） | `Core/Src/main.c:130` |
| 蜂鸣器报警阈值（默认 20.0 °C） | `Core/Src/main.c:174` |
| I2C 速率（默认 100 kHz） | `Core/Src/i2c.c:41`（`.ioc` 需同步，否则重新生成会被覆盖） |

引脚定义分散在 `Core/Src/gpio.c`、`adc.c`、`i2c.c`、`usart.c`（CubeMX 生成），
用户层通过 `single_instance.c` 与各 `Init` 调用传参，改动时两处都要动。

---

## 已知限制

1. **照度未经标定**。`LUX:` 是按 GL5528 的 γ 曲线假设算出的相对值，没有照度计校准，
   只能用于「变亮/变暗」的比较，不能当真实 lux 用。需要精度时按 `app_convert.c` 里的表用标准光源重测。
2. **温度同样未标定**。NTC 用的是 10k/B3950 的典型值，个体差异会有 1~2 °C 偏差。
   要准的话，用冰水（0 °C）+ 体温（36.5 °C）两点反推实际 B 值。
3. **复位瞬间蜂鸣器会「滴」一声**。PA0 复位后是高阻输入，到 `MX_GPIO_Init()` 之间约 2~5 ms 悬空，
   被模块判成低电平。彻底解决需要外部 10 kΩ 上拉。
4. **按键与菜单未实现**。计划里是 PB1 + EXTI + 20 ms 消抖，目前没有对应代码。
5. **`printf` 是逐字节阻塞发送**（`app_log.c`），只适合调试打印；业务数据请走 `BSP_Usart_SendData*()`。
6. **I2C 偶发失败**源于面包板接触，软件已加失败重初始化兜底，但根治要靠硬件。

---

## 参考文档

- [PROJECT_PLAN.md](PROJECT_PLAN.md) —— 设计目标、验收标准、分阶段计划、完整的踩坑记录（ADC/DMA、I2C BUSY、串口缓冲）
- [BUILD_NOTES.md](BUILD_NOTES.md) —— 编译环境、构建系统结构、常见编译错误对照表
