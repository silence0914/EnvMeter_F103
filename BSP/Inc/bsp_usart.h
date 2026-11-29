//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_USART_H
#define ENVMETER_F103_USART_H
#include <stdint.h>

typedef struct __UART_HandleTypeDef UART_HandleTypeDef;

typedef struct BSP_Usart {
    UART_HandleTypeDef* husartx;
} BSP_Usart;

void BSP_Usart_InitOnly(BSP_Usart* this, UART_HandleTypeDef* husartx);
void BSP_Usart_SendData(BSP_Usart* this, uint8_t* data, uint16_t size);
void BSP_Usart_SendDataAndPrefix(BSP_Usart* this, uint8_t* prefix, uint16_t prefix_size, uint8_t* data, uint16_t size);

#endif //ENVMETER_F103_USART_H
