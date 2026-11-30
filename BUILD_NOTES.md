# 构建指南（EnvMeter_F103）

> 编译、加文件、排错，照这份做即可。
> 最近更新：2026-11-28

---

## 一、环境

| 项目 | 值 |
|---|---|
| 工程目录 | `D:\APP\Ai\workspace\stm32\EnvMeter_F103` |
| 工具链 | STM32CubeCLT 1.18.0（`C:\ST\STM32CubeCLT_1.18.0\`） |
| 编译器 | arm-none-eabi-gcc 13.3.1 |
| CMake / Ninja | 3.28.1 / 1.11.1 |
| 构建目录 | `build/Debug`（CLion 共用，产物后缀 `.obj`） |
| 烧录 | `STM32_Programmer_CLI`（无 openocd） |

**耗时基线**：增量 1 秒，全量约 70 秒，首次 configure 约 60 秒。

---

## 二、编译怎么做

### 日常：CLion 点构建

增编 1 秒，**这是默认方式**。沙箱环境下不能直接跑 ninja，原因见第五节第 1 条。

### AI 需要编译验证时：申请一次提权

```powershell
# 用 danger-full-access 申请执行，跑完自动回到 workspace-write
cmd /c "cmake --build build\Debug > %TEMP%\build.log 2>&1"
Get-Content (Join-Path $env:TEMP 'build.log') -Tail 40
```

### 不编译也能验证 CMake 改动

```powershell
# 干跑：只列要编什么，不派生子进程，沙箱里安全
cmd /c "ninja -C build\Debug -n > %TEMP%\dry.log 2>&1"
Get-Content $env:TEMP\dry.log
# 确认新文件出现在列表里，比如：
#   [11/12] Building C object BSP/CMakeFiles/bsp.dir/Src/bsp_led.c.obj
```

```powershell
# 确认符号真的链进 elf 了
& "C:\ST\STM32CubeCLT_1.18.0\GNU-tools-for-STM32\bin\arm-none-eabi-nm.exe" `
    build\Debug\EnvMeter_F103.elf | Select-String "BSP_"

# 看 Flash / RAM 占用
& "C:\ST\STM32CubeCLT_1.18.0\GNU-tools-for-STM32\bin\arm-none-eabi-size.exe" `
    build\Debug\EnvMeter_F103.elf
```

---

## 三、构建系统结构

```
EnvMeter_F103 (可执行文件)
├── stm32cubemx (INTERFACE)   ← 只传头文件路径和宏
├── STM32_Drivers (OBJECT)    ← HAL 驱动
├── bsp (OBJECT)              ← BSP/CMakeLists.txt 定义
└── Core/Src/*.c              ← CubeMX 生成清单，不手改
```

### 新增源文件写在哪

| 源文件位置 | 改哪个 CMakeLists |
|---|---|
| `BSP/Src/*.c` | `BSP/CMakeLists.txt` 的 `BSP_SOURCES` |
| `DRV/Src/*.c`（将来） | `DRV/CMakeLists.txt` 的 `DRV_SOURCES` |
| `APP/Src/*.c`（将来） | `APP/CMakeLists.txt` 的 `APP_SOURCES` |
| `Core/Src/*.c` | 不用改，CubeMX 重新生成时自动加 |

**同一个 `.c` 只能登记一次**，两处都写会报 `multiple definition`。CMake 不判重。

### 库类型选择

| 类型 | 用途 |
|---|---|
| `INTERFACE` | 只传头文件路径和宏，不编译东西 |
| `OBJECT` | 编译后直接并进可执行文件 —— **用户层一律用这个** |
| `STATIC` | 不用。中断里调的函数可能被链接器当成"没人用"丢掉，报 `undefined reference` |

---

## 四、规则

1. **编译走 CLion**，AI 需要时单独提权一次，不常开全权限。
2. **不要用 `$var = cmd 2>&1`** 捕获输出，会假死；用 `cmd /c "... > %TEMP%\x.log 2>&1"` 再 `Get-Content`。
3. **不要用 `file(GLOB)`** 收源文件，加文件不会触发 reconfigure；手动列清单。
4. **`cmake/stm32cubemx/CMakeLists.txt` 是自动生成的**，别手改。
5. **改 `.ioc` 或重新生成前先提交**，生成器会覆盖 USER CODE 区之外的代码。
6. **判断假死**：进程活着 + CPU 恒为 0 + 日志时间戳停住 = 假死；超过 3 分钟没输出就不用等了。

---

## 五、常见错误

| 现象 | 原因 | 解决 |
|---|---|---|
| 构建卡住，日志停在 configure 之后 | 沙箱下 ninja 无法派生子进程 | 交给 CLion，或提权跑一次 |
| `multiple definition of 'xxx'` | 同一个 `.c` 登记了两处 | 检查各层 CMakeLists 是否重复 |
| `Cannot find source file: xxx.c` | 清单写了但文件不存在/拼错/大小写不符 | 对照目录树 |
| 加了新文件但没编进去 | 没重新 configure | CLion 会自动 reload；命令行会自动重跑 cmake |
| `undefined reference to 'XXX'` | 用了 STATIC 库 | 改成 OBJECT 库 |
| 编译过了但一跑就死 | `printf` 没有 `__io_putchar` 实现 | 见 `PROJECT_PLAN.md` 避坑第 5 条 |
| 链接报 Flash 溢出 | 浮点打印等吃掉了空间 | 改用定点打印 |
| 生成后 `main.c` 没有 `main()` | `.ioc` 里 `NoMain=true` | CubeMX 取消勾选 "Do not generate the main()" |

---

## 六、遗留

`build\Debug\CMakeFiles\EnvMeter_F103.dir\BSP\Src\bsp_led.c.obj` 是 BSP 改造成
OBJECT 库之前的旧产物，当前构建已不引用它，无害。`build/` 整个目录被 `.gitignore`
忽略，想清可以直接删掉整个 `build/` 让它重新 configure。
