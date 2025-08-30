#include "uart.h"

UART_HandleTypeDef huart1;
void Uart_Config(UART_HandleTypeDef* uartHandle, int bd)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    if (uartHandle->Instance == USART1)
    {
        /**USART1 GPIO Configuration
        PA9     ------> USART1_TX
        PA10     ------> USART1_RX
        */
        GPIO_InitStruct.Pin       = GPIO_PIN_9 | GPIO_PIN_10;
        GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull      = GPIO_NOPULL;
        GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        /* USER CODE END USART1_Init 1 */
        huart1.Instance                    = USART1;
        huart1.Init.BaudRate               = bd;
        huart1.Init.WordLength             = UART_WORDLENGTH_8B;
        huart1.Init.StopBits               = UART_STOPBITS_1;
        huart1.Init.Parity                 = UART_PARITY_NONE;
        huart1.Init.Mode                   = UART_MODE_TX_RX;
        huart1.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
        huart1.Init.OverSampling           = UART_OVERSAMPLING_16;
        huart1.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
        huart1.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
        huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
        if (HAL_UART_Init(&huart1) != HAL_OK)
        {
            Error_Handler();
        }
        if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
        {
            Error_Handler();
        }
        if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
        {
            Error_Handler();
        }
        if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
        {
            Error_Handler();
        }
    }
}