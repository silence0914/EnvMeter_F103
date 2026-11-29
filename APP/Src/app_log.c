//
// Created by wangm on 2026/11/29.
//

#include "usart.h"

int __io_putchar(int ch) {
    uint8_t c = (uint8_t) ch;
    HAL_UART_Transmit(&huart1, &c, 1, 10); /* 超时 10ms 足够，单字节只要 87µs */
    return ch;                             /* 必须原样返回，返回 EOF 会中断输出 */
}
