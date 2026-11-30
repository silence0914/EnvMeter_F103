# 源文件清单（不用 file(GLOB)，新增文件时手动加一行）
set(APP_SOURCES
    Src/app_sensor.c
    Src/app_convert.c
        Src/single_instance.c
        Inc/single_instance.h
        Src/app_log.c
        Src/hal_callback.c
)

# 头文件目录：其它层 #include "bsp_led.h" 靠它找到文件
set(APP_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# OBJECT 库：目标文件直接并进可执行文件，
# 避免 STATIC 库"未被引用的 .o 被链接器丢弃"导致的 undefined reference。
add_library(app OBJECT ${APP_SOURCES})

# PUBLIC：BSP 自己用这些路径，同时传给链接了 bsp 的目标
target_include_directories(app PUBLIC ${APP_INCLUDES})

# app 要 #include "main.h"、用 HAL 类型 → 依赖 CubeMX 的 INTERFACE 库；
# 又因为 single_instance.c 要 #include "bsp_led.h" / "drv_oled.h"，
# 所以还要把 bsp、drv 的 include 路径（PUBLIC）一起拿过来。
target_link_libraries(app PUBLIC stm32cubemx bsp drv)