#include "ltdc.h"

LTDC_HandleTypeDef hltdc;

void LTDC_Config(void* gram_addr, uint16_t width, uint16_t height)
{
    LTDC_LayerCfgTypeDef pLayerCfg = {0};
    LTDC_LowLevelInit();
    hltdc.Instance                = LTDC;
    hltdc.Init.HSPolarity         = LTDC_HSPOLARITY_AL;
    hltdc.Init.VSPolarity         = LTDC_VSPOLARITY_AL;
    hltdc.Init.DEPolarity         = LTDC_DEPOLARITY_AL;
    hltdc.Init.PCPolarity         = LTDC_PCPOLARITY_IPC;
    hltdc.Init.HorizontalSync     = 0;   // = 水平同步宽度 thpw：1 - 1 = 0
    hltdc.Init.VerticalSync       = 0;   // = 垂直同步宽度 tvpw：1 - 1 = 0
    hltdc.Init.AccumulatedHBP     = 45;  // = 水平后沿周期：45 + 水平同步宽度 thpw：1 - 1
    hltdc.Init.AccumulatedVBP     = 22;  // = 垂直后沿周期：22 + 垂直同步宽度 tvpw：1 - 1
    hltdc.Init.AccumulatedActiveW = 845; // = 水平后沿周期：45 + 水平同步宽度 thpw：1 + 有效宽度：800 - 1
    hltdc.Init.AccumulatedActiveH = 502; // = 垂直后沿周期：22 + 垂直同步宽度 tvpw：1 + 有效高度：480 - 1
    hltdc.Init.TotalWidth = 1055; // = 水平后沿周期：45 + 水平同步宽度 thpw：1 + 有效宽度：800 + 水平前沿周期：210 - 1
    hltdc.Init.TotalHeigh = 524;  // = 垂直后沿周期：22 + 垂直同步宽度 tvpw：1 + 有效高度：480 +  垂直前沿周期：22 - 1
    hltdc.Init.Backcolor.Blue  = 0;
    hltdc.Init.Backcolor.Green = 0;
    hltdc.Init.Backcolor.Red   = 0;
    if (HAL_LTDC_Init(&hltdc) != HAL_OK)
    {
        Error_Handler();
    }
    pLayerCfg.WindowX0        = 0;
    pLayerCfg.WindowX1        = width;
    pLayerCfg.WindowY0        = 0;
    pLayerCfg.WindowY1        = height;
    pLayerCfg.PixelFormat     = LTDC_PIXEL_FORMAT_RGB565;
    pLayerCfg.Alpha           = 255;
    pLayerCfg.Alpha0          = 0;
    pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
    pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
    pLayerCfg.FBStartAdress   = (uint32_t) gram_addr;
    pLayerCfg.ImageWidth      = width;
    pLayerCfg.ImageHeight     = height;
    pLayerCfg.Backcolor.Blue  = 0;
    pLayerCfg.Backcolor.Green = 0;
    pLayerCfg.Backcolor.Red   = 0;
    if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, LTDC_LAYER_1) != HAL_OK)
    {
        Error_Handler();
    }
}

void LTDC_LowLevelInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    /**LTDC GPIO Configuration
    PK5     ------> LTDC_B6
    PK4     ------> LTDC_B5
    PJ15     ------> LTDC_B3
    PK6     ------> LTDC_B7
    PK3     ------> LTDC_B4
    PK7     ------> LTDC_DE
    PI12     ------> LTDC_HSYNC
    PI13     ------> LTDC_VSYNC
    PI14     ------> LTDC_CLK
    PK2     ------> LTDC_G7
    PK0     ------> LTDC_G5
    PK1     ------> LTDC_G6
    PJ11     ------> LTDC_G4
    PJ10     ------> LTDC_G3
    PJ9     ------> LTDC_G2
    PJ6     ------> LTDC_R7
    PJ5     ------> LTDC_R6
    PJ2     ------> LTDC_R3
    PJ3     ------> LTDC_R4
    PJ4     ------> LTDC_R5
    */
    GPIO_InitStruct.Pin =
        GPIO_PIN_5 | GPIO_PIN_4 | GPIO_PIN_6 | GPIO_PIN_3 | GPIO_PIN_7 | GPIO_PIN_2 | GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOK, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_15 | GPIO_PIN_11 | GPIO_PIN_10 | GPIO_PIN_9 | GPIO_PIN_6 | GPIO_PIN_5 | GPIO_PIN_2 |
                          GPIO_PIN_3 | GPIO_PIN_4;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOJ, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOI, &GPIO_InitStruct);
}