//
// Created by wangm on 2026/11/30.
//


#include "bsp_usart.h"
#include "single_instance.h"

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
    BSP_Usart* usart = BSP_Usart_GetInstance();
    if (huart == usart->huartx) {
        usart->busy = false;
        BSP_Usart_Kick(usart);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart) {
    BSP_Usart* usart = BSP_Usart_GetInstance();
    if (huart == usart->huartx) {
        usart->busy = false;
        BSP_Usart_Kick(usart);
    }
}
