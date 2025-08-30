#ifndef __BSP_LTDC_H__
#define __BSP_LTDC_H__
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void LTDC_Config(void* gram_addr, uint16_t width, uint16_t height);
void LTDC_LowLevelInit(void);

#ifdef __cplusplus
}
#endif

#endif