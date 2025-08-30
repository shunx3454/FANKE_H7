#include "led.h"

void led_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /*Configure GPIO pins : LED_PIN */
    GPIO_InitStruct.Pin   = LED_GPIO_PINS;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);
}

void led_toggle(LED_TypeDef LEDx)
{
    if (LEDx == LED0)
    {
        HAL_GPIO_TogglePin(LED_GPIO_PORT, LED0);
    }
}

void led_on(LED_TypeDef LEDx)
{
    if (LEDx == LED0)
    {
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED0, GPIO_PIN_RESET);
    }
}

void led_off(LED_TypeDef LEDx)
{
    if (LEDx == LED0)
    {
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED0, GPIO_PIN_SET);
    }
}