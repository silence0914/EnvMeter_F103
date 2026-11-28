# =========================================================
# BSP —— 板级支持包
#
# 放"这块板子上引脚接什么、怎么读写"的代码：
#   Inc/bsp_board.h   板级引脚与极性表（唯一硬编码位置）
#   Inc/bsp_gpio.h    引脚级封装（HAL 版）
#   Src/bsp_gpio.c
#   Inc/bsp_led.h     LED 器件级封装
#   Src/bsp_led.c
#
# 这一层回答"接在哪"；上层（drv/app）回答"怎么用"。
# =========================================================

# 源文件清单（不用 file(GLOB)，新增文件时手动加一行）
set(BSP_SOURCES
        Src/drv_oled.c

        # ${CMAKE_CURRENT_SOURCE_DIR}/Src/bsp_gpio.c   # 写好 bsp_gpio.c 后取消注释
)

# 头文件目录：其它层 #include "bsp_led.h" 靠它找到文件
set(BSP_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# OBJECT 库：目标文件直接并进可执行文件，
# 避免 STATIC 库"未被引用的 .o 被链接器丢弃"导致的 undefined reference。
add_library(bsp OBJECT ${BSP_SOURCES})

# PUBLIC：BSP 自己用这些路径，同时传给链接了 bsp 的目标
target_include_directories(bsp PUBLIC ${BSP_INCLUDES})

# BSP 里要 #include "main.h"、用 HAL 类型，所以依赖 CubeMX 的 INTERFACE 库
target_link_libraries(bsp PUBLIC stm32cubemx)
