//
// Created by wangm on 2026/11/29.
//
#include "usart.h"        /* CubeMX 生成，里面有 extern UART_HandleTypeDef huart1; */
#include "bsp_usart.h"

#include <string.h>

#define TIMEOUT 0xff

void BSP_Usart_InitOnly(BSP_Usart* this, UART_HandleTypeDef* husartx) {
    this->husartx = husartx;
}

void BSP_Usart_SendData(BSP_Usart* this, uint8_t* data, uint16_t size) {
    (void) HAL_UART_Transmit(this->husartx, data, size, TIMEOUT); /* 失败也照常返回，调用方不需要重试 */
}

void BSP_Usart_SendDataAndPrefix(BSP_Usart* this, uint8_t* prefix, uint16_t prefix_size, uint8_t* data, uint16_t size) {
    uint8_t buf[128] = {0};
    if (prefix_size > 127) {
        memcpy(buf, prefix, 127);
        buf[127] = '\0';
        BSP_Usart_SendData(this, buf, 128);
        return;
    }

    uint8_t n = prefix_size;
    memcpy(buf, prefix, prefix_size);
    if (128 - prefix_size - 1 > size) {
        memcpy(&buf[prefix_size], data, size);
        n += size;
        buf[n] = '\n';
        n++;
    } else {
        memcpy(&buf[prefix_size], data, 128 - prefix_size - 1);
        n = 128;
        buf[127] = '\n';
    }
    BSP_Usart_SendData(this, buf, n);
}
