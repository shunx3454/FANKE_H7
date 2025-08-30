//
// Created by ShunX on 2023/12/31.
//
#include "sd.h"
#include <string.h>

#define IS_ADDR_D1_AREA(ptr)                                                                                           \
    (((uint32_t) ptr > 0x24000000U && (uint32_t) ptr < (0x24000000U + 512 * 1024U)) ||                                 \
     ((uint32_t) ptr > 0xC0000000U && (uint32_t) ptr < (0xC0000000U + 16 * 1024 * 1024U)))

/** sd_dma trans flag */
#define SD_TEST_BUFF_SIZE 4096
#define SD_RW_TIMEOUT 0xfffffff
#define SDIO_BLOCK_SIZE (512)
#define SDIO_DMA_ALIGN4_BUF_SIZE (1024 * 1024)
#define SDIO_DMA_ALIGN4_BUF_BLOCKS (SDIO_DMA_ALIGN4_BUF_SIZE / SDIO_BLOCK_SIZE)

SD_HandleTypeDef hsd1;
static __IO int  SDTxCplt;
static __IO int  SDRxCplt;
static __IO int  SDError;
static uint8_t   align4_buf[SDIO_DMA_ALIGN4_BUF_SIZE] __ALIGNED(32) __ATTR_SDRAM;

static int SDCard_ReadDiskAligned(uint8_t* Ptr, uint32_t BlkAddr, uint32_t Cnt);
static int SDCard_WriteDiskAligned(uint8_t* Ptr, uint32_t BlkAddr, uint32_t Cnt);

/* ================================= SDIO Configuration ================================= */
int SdCard_Initialize(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /* sdio low level init */
    /*  SDMMC1 GPIO Configuration
        PC10     ------> SDMMC1_D2
        PC11     ------> SDMMC1_D3
        PC12     ------> SDMMC1_CK
        PD2     ------> SDMMC1_CMD
        PC8     ------> SDMMC1_D0
        PC9     ------> SDMMC1_D1
    */
    GPIO_InitStruct.Pin       = GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_SDIO1;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = GPIO_PIN_2;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_SDIO1;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    /* USER CODE END SDMMC1_Init 1 */
    hsd1.Instance                 = SDMMC1;
    hsd1.Init.ClockEdge           = SDMMC_CLOCK_EDGE_RISING;
    hsd1.Init.ClockPowerSave      = SDMMC_CLOCK_POWER_SAVE_ENABLE;
    hsd1.Init.BusWide             = SDMMC_BUS_WIDE_4B;
    hsd1.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
    hsd1.Init.ClockDiv            = 3;
    HAL_StatusTypeDef hstate      = HAL_SD_Init(&hsd1);
    if (hstate != HAL_OK)
        return -1;
    else
        return 0;
}

int SdCard_GetBlockSize(void)
{
    return hsd1.SdCard.BlockSize;
}

int SdCard_GetBlockCount(void)
{
    return hsd1.SdCard.BlockNbr;
}
void SdCard_Info_Print(void)
{
    printf("---------- SD Card Info ----------\n");
    printf("CardType:%ld\n", hsd1.SdCard.CardType);
    printf("CardVersion:%ld\n", hsd1.SdCard.CardVersion);
    printf("Class:%ld\n", hsd1.SdCard.Class);
    printf("BlockNbr:%ld\n", hsd1.SdCard.BlockNbr);
    printf("BlockSize:%ld\n", hsd1.SdCard.BlockSize);
    printf("LogBlockNbr:%ld\n", hsd1.SdCard.LogBlockNbr);
    printf("LogBlockSize:%ld\n", hsd1.SdCard.LogBlockSize);
    printf("CardSpeed:%ld\n", hsd1.SdCard.CardSpeed);
    printf("---------- Card Info End ----------\n");
}
int SD_Detect(void)
{
    return 0;
}

int SdCard_ReadDisk(uint8_t* pBuff, uint32_t BlkAddr, uint32_t Count)
{
    int timeout   = SD_RW_TIMEOUT;
    int errorcode = 0;
    do
    {
        if (IS_ADDR_D1_AREA(pBuff) && (uint32_t) pBuff % 4 == 0)
        {
            if (SDCard_ReadDiskAligned(pBuff, BlkAddr, Count) != 0)
            {
                errorcode = 6;
            }
        }
        else
        {
            int BufferTimes = Count / SDIO_DMA_ALIGN4_BUF_BLOCKS;
            int LeftBlocks  = Count % SDIO_DMA_ALIGN4_BUF_BLOCKS;

            while (BufferTimes--)
            {
                // wait sd card enter trans state
                while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER)
                {
                    timeout--;
                    if (timeout == 0)
                    {
                        errorcode = 1;
                        break;
                    }
                }
                if (errorcode)
                    break;

                SDRxCplt = 0;
                SDError  = 0;
                if (HAL_SD_ReadBlocks_DMA(&hsd1, align4_buf, BlkAddr, SDIO_DMA_ALIGN4_BUF_BLOCKS) != HAL_OK)
                {
                    errorcode = 2;
                    break;
                }
                SCB_InvalidateDCache_by_Addr(align4_buf, SDIO_DMA_ALIGN4_BUF_SIZE);

                /* check trans complete */
                while (!SDRxCplt && !SDError)
                {
                }
                if (SDError)
                {
                    errorcode = 3;
                    break;
                }

                /* Copy aligned buf to pbuf */
                memcpy(pBuff, align4_buf, SDIO_DMA_ALIGN4_BUF_SIZE);

                /* Modify pointer and address */
                pBuff += SDIO_DMA_ALIGN4_BUF_SIZE;
                BlkAddr += SDIO_DMA_ALIGN4_BUF_BLOCKS;
            }
            if (errorcode)
                break;

            /* Trans Left blocks */
            if (LeftBlocks)
            {
                // wait sd card enter trans state
                while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER)
                {
                    timeout--;
                    if (timeout == 0)
                    {
                        errorcode = 1;
                        break;
                    }
                }
                if (errorcode)
                    break;

                SDRxCplt = 0;
                SDError  = 0;
                if (HAL_SD_ReadBlocks_DMA(&hsd1, align4_buf, BlkAddr, LeftBlocks) != HAL_OK)
                {
                    errorcode = 4;
                    break;
                }
                SCB_InvalidateDCache_by_Addr(align4_buf, LeftBlocks * SDIO_BLOCK_SIZE);

                /* check trans complete */
                while (!SDRxCplt && !SDError)
                {
                }
                if (SDError)
                {
                    errorcode = 5;
                    break;
                }
                /* Trans ok */
                memcpy(pBuff, align4_buf, LeftBlocks * SDIO_BLOCK_SIZE);
            }
        }
    } while (0);

    if (errorcode)
        printf("SdCard_ReadDisk ErrorCode: %d\r\n", errorcode);
    return errorcode;
}

int SdCard_WriteDisk(uint8_t* pBuff, uint32_t BlkAddr, uint32_t Cnt)
{
    uint32_t timeout   = SD_RW_TIMEOUT;
    int      errorcode = 0;
    do
    {
        if (IS_ADDR_D1_AREA(pBuff) && ((uint32_t) pBuff % 4 == 0))
        {
            if (SDCard_WriteDiskAligned(pBuff, BlkAddr, Cnt) != 0)
            {
                errorcode = 6;
            }
        }
        else
        // SDMMC 的 DMA不能直接访问 DTCRAM，需要经过拷贝到SDRAM，在由CPU访问DTCRAM
        {

            uint16_t BufferTimes = Cnt / SDIO_DMA_ALIGN4_BUF_BLOCKS;
            uint32_t LeftBlocks  = Cnt % SDIO_DMA_ALIGN4_BUF_BLOCKS;

            while (BufferTimes--)
            {
                /* Copy data first */
                memcpy(align4_buf, pBuff, SDIO_DMA_ALIGN4_BUF_SIZE);
                SCB_CleanDCache_by_Addr((uint32_t*) align4_buf,
                                        SDIO_DMA_ALIGN4_BUF_SIZE); // Data modified from CPU to DMA

                // wait sd card enter trans state
                while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER)
                {
                    timeout--;
                    if (timeout == 0)
                    {
                        errorcode = 1;
                        break;
                    }
                }
                if (errorcode)
                    break;

                /* start dma */
                SDError  = 0;
                SDTxCplt = 0;
                if (HAL_SD_WriteBlocks_DMA(&hsd1, align4_buf, BlkAddr, SDIO_DMA_ALIGN4_BUF_BLOCKS) != HAL_OK)
                {
                    errorcode = 2;
                    break;
                }

                /* check trans complete */
                while (!SDTxCplt && !SDError)
                {
                }
                if (SDError)
                {
                    errorcode = 3;
                    break;
                }

                /* modify pointer and address */
                pBuff += SDIO_DMA_ALIGN4_BUF_SIZE;
                BlkAddr += SDIO_DMA_ALIGN4_BUF_BLOCKS;
            }
            if (errorcode)
                break;

            /* Trans Left blocks */
            if (LeftBlocks)
            {
                /* Copy data first */
                memcpy(align4_buf, pBuff, LeftBlocks * SDIO_BLOCK_SIZE);
                SCB_CleanDCache_by_Addr((uint32_t*) align4_buf,
                                        LeftBlocks * SDIO_BLOCK_SIZE); // Data modified from CPU to DMA

                // wait sd card enter trans state
                while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER)
                {
                    timeout--;
                    if (timeout == 0)
                    {
                        errorcode = 1;
                        break;
                    }
                }
                if (errorcode)
                    break;

                /* start dma */
                SDTxCplt = 0;
                SDError  = 0;
                if (HAL_SD_WriteBlocks_DMA(&hsd1, align4_buf, BlkAddr, LeftBlocks) != HAL_OK)
                {
                    errorcode = 4;
                    break;
                }
                /* check trans complete */
                while (!SDTxCplt && !SDError)
                {
                }
                if (SDError)
                {
                    errorcode = 5;
                    break;
                }
            }
        }
    } while (0);
    if (errorcode)
        printf("SdCard_WriteDisk ErrorCode: %d\r\n", errorcode);
    return errorcode;
}

void SdCard_Test(void)
{
    static uint8_t sd_buff[SD_TEST_BUFF_SIZE] __ALIGNED(4) __ATTR_SDRAM;
    int            ts = 0, te = 0;
    const uint8_t  data         = 0x55;
    const int      test_blkaddr = 0;

    /* write data */
    for (int i = 0; i < SD_TEST_BUFF_SIZE; i++)
    {
        sd_buff[i] = data;
    }
    ts = HAL_GetTick();
    SdCard_WriteDisk(sd_buff, test_blkaddr, SD_TEST_BUFF_SIZE / SDIO_BLOCK_SIZE);
    te = HAL_GetTick();
    printf("SDIO Write >>>: %d ms / %dkb\r\n", te - ts, SD_TEST_BUFF_SIZE / 1024U);

    /* read data */
    for (int i = 0; i < SD_TEST_BUFF_SIZE; i++)
    {
        sd_buff[i] = 0x00;
    }
    ts = HAL_GetTick();
    SdCard_ReadDisk(sd_buff, test_blkaddr, SD_TEST_BUFF_SIZE / SDIO_BLOCK_SIZE);
    te = HAL_GetTick();
    printf("SDIO Read  >>>: %d ms / %dkb\r\n", te - ts, SD_TEST_BUFF_SIZE / 1024);

    /* check data */
    for (int i = 0; i < SD_TEST_BUFF_SIZE; i++)
    {
        if (sd_buff[i] != data)
        {
            printf("SDCard Test Error: %d\r\n", i);
            break;
        }
    }
    printf("\r\nSDCard Test Success!\r\n");
}

#if 1
static int SDCard_ReadDiskAligned(uint8_t* Ptr, uint32_t BlkAddr, uint32_t Cnt)
{
    uint32_t timeout = SD_RW_TIMEOUT;
    while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER)
    {
        timeout--;
        if (timeout == 0)
            return 1;
    }

    SDRxCplt = 0;
    SDError  = 0;
    if (HAL_SD_ReadBlocks_DMA(&hsd1, Ptr, BlkAddr, Cnt) == HAL_OK)
    {
        while (!SDRxCplt && !SDError)
        {
            timeout--;
            if (timeout == 0)
                return 1;
        }
        if (SDError == 0 && SDRxCplt == 1)
        {
            SCB_InvalidateDCache_by_Addr(Ptr, Cnt * BLOCKSIZE);
            return 0;
        }
        return 3;
    }
    return 2;
}

static int SDCard_WriteDiskAligned(uint8_t* Ptr, uint32_t BlkAddr, uint32_t Cnt)
{
    uint32_t timeout = SD_RW_TIMEOUT;
    while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER)
    {
        timeout--;
        if (timeout == 0)
            return 1;
    }

    SDTxCplt = 0;
    SDError  = 0;
    SCB_CleanDCache_by_Addr((uint32_t*) Ptr, Cnt * BLOCKSIZE);
    if (HAL_SD_WriteBlocks_DMA(&hsd1, Ptr, BlkAddr, Cnt) == HAL_OK)
    {
        while (!SDTxCplt && !SDError)
        {
            timeout--;
            if (timeout == 0)
                return 1;
        }
        if (SDError == 0 && SDTxCplt == 1)
        {
            return 0;
        }
        return 3;
    }
    return 2;
}

#endif

void HAL_SD_TxCpltCallback(SD_HandleTypeDef* hsd)
{
    SDTxCplt = 1;
    // printf("sd tx\r\n");
}
void HAL_SD_RxCpltCallback(SD_HandleTypeDef* hsd)
{
    SDRxCplt = 1;
    // printf("sd rx\r\n");
}
void HAL_SD_ErrorCallback(SD_HandleTypeDef* hsd)
{
    SDError = 1;
    // printf("sd error\r\n");
}

void SDMMC1_IRQHandler(void)
{
    HAL_SD_IRQHandler(&hsd1);
}
