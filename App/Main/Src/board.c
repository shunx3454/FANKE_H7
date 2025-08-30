#include "board_config.h"
#include "main.h"
#include "stm32h7xx_ll_usart.h"

TIM_HandleTypeDef        htim2;
RCC_OscInitTypeDef       RCC_OscInitStruct   = {0};
RCC_ClkInitTypeDef       RCC_ClkInitStruct   = {0};
RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

void Board_Init(void)
{
    /* Config MPU */
    MPU_Init();

    /* Enable I-Cache---------------------------------------------------------*/
    SCB_EnableICache();

    /* Enable D-Cache---------------------------------------------------------*/
    SCB_EnableDCache();

    /* MCU Configuration--------------------------------------------------------*/
    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* Configure the system clock */
    SystemClock_Config();

    /* All used periph clock source configoration */
    PeriphClock_Config();

    /* Configure the HAL_Delay clock */
    Delay_Config();

    /* Configure periph NVIC */
    NVIC_Config();
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
    /** Supply configuration update enable
     */
    HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

    /** Configure the main internal regulator output voltage
     */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY))
    {
    }

    /** Initializes the RCC Oscillators according to the specified parameters
     * in the RCC_OscInitTypeDef structure.
     */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM       = 5;
    RCC_OscInitStruct.PLL.PLLN       = 192;
    RCC_OscInitStruct.PLL.PLLP       = 2;
    RCC_OscInitStruct.PLL.PLLQ       = 8;
    RCC_OscInitStruct.PLL.PLLR       = 8;
    RCC_OscInitStruct.PLL.PLLRGE     = RCC_PLL1VCIRANGE_2;
    RCC_OscInitStruct.PLL.PLLVCOSEL  = RCC_PLL1VCOWIDE;
    RCC_OscInitStruct.PLL.PLLFRACN   = 0;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
     */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 |
                                  RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_D3PCLK1 | RCC_CLOCKTYPE_D1PCLK1;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.SYSCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

void NVIC_Config(void)
{
    // TIM2
    HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
    // SDMMC1
    HAL_NVIC_SetPriority(SDMMC1_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(SDMMC1_IRQn);
    // DMA1_S0
    HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);
    // DCMI
    HAL_NVIC_SetPriority(DCMI_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(DCMI_IRQn);
    // ETH
    HAL_NVIC_SetPriority(ETH_IRQn, 7, 0);
    HAL_NVIC_EnableIRQ(ETH_IRQn);
}

void Delay_Config(void)
{
    htim2.Instance               = TIM2;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Prescaler         = 240 - 1;
    htim2.Init.Period            = 1000 - 1;
    HAL_TIM_Base_Init(&htim2);
    HAL_TIM_Base_Start_IT(&htim2);
    // HAL_RCC_ClockConfig 自动调用HAL_InitTick()
    // HAL_InitTick(TICK_INT_PRIORITY);
}

void PeriphClock_Config(void)
{
    /* Initializes the PLL2, PLL3 */
    PeriphClkInitStruct.PeriphClockSelection |=
        RCC_PERIPHCLK_PLL2_DIVP | RCC_PERIPHCLK_PLL2_DIVQ | RCC_PERIPHCLK_PLL2_DIVR;
    PeriphClkInitStruct.PLL2.PLL2M      = 5;
    PeriphClkInitStruct.PLL2.PLL2N      = 56;
    PeriphClkInitStruct.PLL2.PLL2P      = 2;
    PeriphClkInitStruct.PLL2.PLL2Q      = 1;
    PeriphClkInitStruct.PLL2.PLL2R      = 1; // FMC = 5 * 56 = 280M
    PeriphClkInitStruct.PLL2.PLL2RGE    = RCC_PLL2VCIRANGE_2;
    PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
    PeriphClkInitStruct.PLL2.PLL2FRACN  = 0;

    PeriphClkInitStruct.PeriphClockSelection |=
        RCC_PERIPHCLK_PLL3_DIVP | RCC_PERIPHCLK_PLL3_DIVQ | RCC_PERIPHCLK_PLL3_DIVR;
    PeriphClkInitStruct.PLL3.PLL3M      = 5;
    PeriphClkInitStruct.PLL3.PLL3N      = 60;
    PeriphClkInitStruct.PLL3.PLL3P      = 2;
    PeriphClkInitStruct.PLL3.PLL3Q      = 2;
    PeriphClkInitStruct.PLL3.PLL3R      = 5;
    PeriphClkInitStruct.PLL3.PLL3RGE    = RCC_PLL3VCIRANGE_2;
    PeriphClkInitStruct.PLL3.PLL3VCOSEL = RCC_PLL2VCOWIDE;
    PeriphClkInitStruct.PLL3.PLL3FRACN  = 0;

    /* Used periph clock config */
    /* USART1 */
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_USART1;
    PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_PCLK2;
    /* SDIO */
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_SDMMC;
    PeriphClkInitStruct.SdmmcClockSelection = RCC_SDMMCCLKSOURCE_PLL;
    /* FMC */
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_FMC;
    PeriphClkInitStruct.FmcClockSelection = RCC_FMCCLKSOURCE_PLL2;
    /* LTDC */
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_LTDC;
    // fixed at PLL3R = 150M

    /* Perphi clock CONFIG */
    HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct);

    /* Perphi clock ENABLE */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOI_CLK_ENABLE();
    __HAL_RCC_GPIOJ_CLK_ENABLE();
    __HAL_RCC_GPIOK_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_FMC_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_SDMMC1_CLK_ENABLE();
    __HAL_RCC_DCMI_CLK_ENABLE();
    __HAL_RCC_LTDC_CLK_ENABLE();
    __HAL_RCC_ETH1MAC_CLK_ENABLE();
    __HAL_RCC_ETH1TX_CLK_ENABLE();
    __HAL_RCC_ETH1RX_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();
}

void MPU_Init()
{
    extern uint32_t __eth_descrip_start__;
    extern uint32_t __lwip_mem_start__;
    // extern uint32_t __dcmi_dma_pool_start__;
    extern uint32_t __lcd_gram_start__;

    HAL_MPU_Disable();

    MPU_Region_InitTypeDef MPU_Config;

    // D2域 ETH DMADescript SRAM 配置：Device memory
    MPU_Config.BaseAddress      = ((uint32_t) &__eth_descrip_start__);
    MPU_Config.Number           = MPU_REGION_NUMBER0;
    MPU_Config.Size             = MPU_REGION_SIZE_256B;
    MPU_Config.SubRegionDisable = 0;
    MPU_Config.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_Config.IsBufferable     = MPU_ACCESS_BUFFERABLE;
    MPU_Config.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
    MPU_Config.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
    MPU_Config.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_Config.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    MPU_Config.Enable           = MPU_REGION_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_Config);

    // D2域 lwip mem
    MPU_Config.BaseAddress      = ((uint32_t) &__lwip_mem_start__);
    MPU_Config.Number           = MPU_REGION_NUMBER1;
    MPU_Config.Size             = MPU_REGION_SIZE_64KB;
    MPU_Config.SubRegionDisable = 0;
    MPU_Config.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_Config.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
    MPU_Config.IsCacheable      = MPU_ACCESS_CACHEABLE;
    MPU_Config.IsShareable      = MPU_ACCESS_SHAREABLE;
    MPU_Config.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_Config.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    MPU_Config.Enable           = MPU_REGION_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_Config);

    // D2域 DCMI DMA LWIP
    /* MPU_Config.BaseAddress      = ((uint32_t) &__dcmi_dma_pool_start__);
    MPU_Config.Number           = MPU_REGION_NUMBER2;
    MPU_Config.Size             = MPU_REGION_SIZE_64KB;
    MPU_Config.SubRegionDisable = 0;
    MPU_Config.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_Config.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    MPU_Config.IsShareable      = MPU_ACCESS_SHAREABLE;
    MPU_Config.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
    MPU_Config.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
    MPU_Config.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_Config.Enable           = MPU_REGION_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_Config); */

    // LTCD 显存配置: 直写,noncacheable
    MPU_Config.BaseAddress      = ((uint32_t) &__lcd_gram_start__);
    MPU_Config.Number           = MPU_REGION_NUMBER3;
    MPU_Config.Size             = MPU_REGION_SIZE_1MB;
    MPU_Config.SubRegionDisable = 0;
    MPU_Config.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_Config.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    MPU_Config.IsCacheable      = MPU_ACCESS_CACHEABLE;
    MPU_Config.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
    MPU_Config.IsShareable      = MPU_ACCESS_SHAREABLE;
    MPU_Config.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_Config.Enable           = MPU_REGION_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_Config);

    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

/**
 * @brief This function handles System tick timer.
 */
#include "FreeRTOS.h"
#include "task.h"
void SysTick_Handler(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    {
        extern void xPortSysTickHandler(void);
        xPortSysTickHandler();
    }
}

void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
    HAL_IncTick();
}

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t* file, uint32_t line)
{
    /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
       ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* USER CODE END 6 */
    // printf("HAL assert fail:\r\n\t%s: %ld\r\n", file, line);
}
#endif /* USE_FULL_ASSERT */

#if defined(__GNUC__) && !defined(__clang__)
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE* f)
#endif

/**
 * @brief  retargets the c library printf function to the usart.
 * @param  none
 * @retval none
 */
PUTCHAR_PROTOTYPE
{
    while (LL_USART_IsActiveFlag_TXE(USART1) == 0)
    {
    }
    LL_USART_TransmitData8(USART1, (uint8_t) ch);
    while (LL_USART_IsActiveFlag_TC(USART1) == 0)
    {
    }
    return ch;
}

#if (defined(__GNUC__) && !defined(__clang__)) || (defined(__ICCARM__))
#if defined(__GNUC__) && !defined(__clang__)
int _write(int fd, char* pbuffer, int size)
#elif defined(__ICCARM__)
#pragma module_name = "?__write"
int __write(int fd, char* pbuffer, int size)
#endif
{
    for (int i = 0; i < size; i++)
    {
        while (LL_USART_IsActiveFlag_TXE(USART1) == 0)
        {
        }
        LL_USART_TransmitData8(USART1, (uint8_t) (*pbuffer++));
        while (LL_USART_IsActiveFlag_TC(USART1) == 0)
        {
        }
    }

    return size;
}
#endif
