#ifndef __BSP_LED_H_
#define __BSP_LED_H_

#include "main.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define LED_GPIO_PORT GPIOC
#define LED_GPIO_PINS (GPIO_PIN_13)

    typedef enum
    {
        LED0 = GPIO_PIN_13,
    } LED_TypeDef;

    void led_init(void);
    void led_toggle(LED_TypeDef LEDx);
    void led_on(LED_TypeDef LEDx);
    void led_off(LED_TypeDef LEDx);

#ifdef __cplusplus
}
#endif

#endif