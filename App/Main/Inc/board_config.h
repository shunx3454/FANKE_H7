#ifndef __BORD_CONFIG_H_
#define __BORD_CONFIG_H_

/* memory */
#define __ATTR_SDRAM __attribute__((section(".sdram")))
#define __ATTR_SRAM1 __attribute__((section(".sram1")))
#define __ATTR_SRAM2 __attribute__((section(".sram2")))
#define __ATTR_SRAM3 __attribute__((section(".sram3")))

/* SDRAM */
#define SDRAM_BASE_ADDR (0xC0000000)
#define SDRAM_SIZE (0x1000000)
#define SDRAM_BIT_WIDTH (32U)

/* SDIO Config */
#define SDIO_RW_TEST 1
#define SDIO_USE_DMA 1
#define SDIO_USE_REGISTCALLBAKS 0

/* LCD */
#define LCD_SCREEN_ROT 3 // 0:0deg,1:90deg,2:180deg,3:270deg
#define LCD_BLK_GPIO_Port GPIOB
#define LCD_BLK_Pin GPIO_PIN_15
#define LCD_BLK_GPIO_CLK_ENABLE __HAL_RCC_GPIOB_CLK_ENABLE
#define LCD_USE_DMA 1

/* LTDC */
#define LTDC_GRAM_ADDR (0xC0000000 + 0xf00000) // 最后1M

/* TOUCH GT911 */
#define TOUCH_GT911_LOG 0
#define TOUCH_GT911_ROT 3 // 0:0deg,1:90deg,2:180deg,3:270deg

/* I2S_DMA */
#define I2S_DMA_QUEUE_SIZE (4096U)
#define I2S_DMA_QUEUE_LENGTH (8U)
#define DECODER_INBUF_SIZE (8 * 1024U)
#define DECODER_OUTBUF_SIZE (4 * 1024U)
#define DECODER_INPUT_THRESHOLD (4096U)

/* Build Time */
#define BUILD_TIME "2025-08-21-4 21:16:28"

#endif // __BORD_CONFIG_H_
