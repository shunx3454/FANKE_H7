#ifndef __BSP_USART_H__
#define __BSP_USART_H__ 
#include "main.h"


extern UART_HandleTypeDef huart1;


#ifdef __cplusplus
extern "C" {
#endif

void Uart_Config(UART_HandleTypeDef* uartHandle, int bd);

#ifdef __cplusplus
}
#endif

#endif
