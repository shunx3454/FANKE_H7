/***
    ************************************************************************************************
    *	@version V1.0
    *  @date    2024-4-19
    *	@author  反客科技
   ************************************************************************************************
   *  @description
    *
    *	实验平台：反客STM32H750XBH6核心板 （型号：FK750M6-XBH6）
    *	淘宝地址：https://shop212360197.taobao.com
    *	QQ交流群：536665479
    *
>>>>> 文件说明：
    *
    *  SDRAM相关初始化函数
    *
    ************************************************************************************************
***/

#include "sdram.h"
#include <stdio.h>

SDRAM_HandleTypeDef hsdram;

static void SdramLowLevelInit(void);

/**
 *  * @brief  Configures the SDRAM device.
 *
 * This function initializes the SDRAM device by configuring the SDRAM timing parameters and initialization
 * structure, and calls the HAL_SDRAM_Init function to complete the initialization of the SDRAM.
 *
 * @return void
 */
void Sdram_Config(void)
{
    FMC_SDRAM_TimingTypeDef SdramTiming = {0};

    /** Perform the SDRAM1 memory initialization sequence
     */
    hsdram.Instance = FMC_SDRAM_DEVICE;
    /* hsdram.Init */
    hsdram.Init.SDBank             = FMC_SDRAM_BANK1;
    hsdram.Init.ColumnBitsNumber   = FMC_SDRAM_COLUMN_BITS_NUM_8;
    hsdram.Init.RowBitsNumber      = FMC_SDRAM_ROW_BITS_NUM_12;
    hsdram.Init.MemoryDataWidth    = FMC_SDRAM_MEM_BUS_WIDTH_32;
    hsdram.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
    hsdram.Init.CASLatency         = FMC_SDRAM_CAS_LATENCY_3;
    hsdram.Init.WriteProtection    = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
    hsdram.Init.SDClockPeriod      = FMC_SDRAM_CLOCK_PERIOD_2;
    hsdram.Init.ReadBurst          = FMC_SDRAM_RBURST_ENABLE;
    hsdram.Init.ReadPipeDelay      = FMC_SDRAM_RPIPE_DELAY_1;
    /* SdramTiming */
    SdramTiming.LoadToActiveDelay    = 2; // tMRD = 12ns
    SdramTiming.ExitSelfRefreshDelay = 10; // tXSR = 70ns
    SdramTiming.SelfRefreshTime      = 6; // tRAS = 42ns
    SdramTiming.RowCycleDelay        = 9; // tRC = 60ns
    SdramTiming.WriteRecoveryTime    = 3; // tDPL= 12ns && TWR >= TRAS – TRCD
    SdramTiming.RPDelay              = 3; // tRP = 18ns
    SdramTiming.RCDDelay             = 3; // tRCD = 18ns
    SdramLowLevelInit();
    HAL_SDRAM_Init(&hsdram, &SdramTiming);
    SDRAM_Initialization_Sequence(&hsdram);
}

static void SdramLowLevelInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /** FMC GPIO Configuration
      PI6   ------> FMC_D28
      PI5   ------> FMC_NBL3
      PI4   ------> FMC_NBL2
      PI1   ------> FMC_D25
      PI0   ------> FMC_D24
      PI7   ------> FMC_D29
      PE1   ------> FMC_NBL1
      PI2   ------> FMC_D26
      PH15   ------> FMC_D23
      PH14   ------> FMC_D22
      PE0   ------> FMC_NBL0
      PI3   ------> FMC_D27
      PG15   ------> FMC_SDNCAS
      PD0   ------> FMC_D2
      PH13   ------> FMC_D21
      PI9   ------> FMC_D30
      PD1   ------> FMC_D3
      PI10   ------> FMC_D31
      PG8   ------> FMC_SDCLK
      PF2   ------> FMC_A2
      PF1   ------> FMC_A1
      PF0   ------> FMC_A0
      PG5   ------> FMC_BA1
      PF3   ------> FMC_A3
      PG4   ------> FMC_BA0
      PF5   ------> FMC_A5
      PF4   ------> FMC_A4
      PC0   ------> FMC_SDNWE
      PH2   ------> FMC_SDCKE0
      PE10   ------> FMC_D7
      PH3   ------> FMC_SDNE0
      PF13   ------> FMC_A7
      PF14   ------> FMC_A8
      PE9   ------> FMC_D6
      PE11   ------> FMC_D8
      PH10   ------> FMC_D18
      PH11   ------> FMC_D19
      PD15   ------> FMC_D1
      PD14   ------> FMC_D0
      PF12   ------> FMC_A6
      PF15   ------> FMC_A9
      PE12   ------> FMC_D9
      PE15   ------> FMC_D12
      PH9   ------> FMC_D17
      PH12   ------> FMC_D20
      PF11   ------> FMC_SDNRAS
      PG0   ------> FMC_A10
      PE8   ------> FMC_D5
      PE13   ------> FMC_D10
      PH8   ------> FMC_D16
      PD10   ------> FMC_D15
      PD9   ------> FMC_D14
      PG1   ------> FMC_A11
      PE7   ------> FMC_D4
      PE14   ------> FMC_D11
      PD8   ------> FMC_D13
      */
    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_5 | GPIO_PIN_4 | GPIO_PIN_1 | GPIO_PIN_0 | GPIO_PIN_7 | GPIO_PIN_2 |
                          GPIO_PIN_3 | GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOI, &GPIO_InitStruct);

    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_0 | GPIO_PIN_10 | GPIO_PIN_9 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_15 |
                          GPIO_PIN_8 | GPIO_PIN_13 | GPIO_PIN_7 | GPIO_PIN_14;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin = GPIO_PIN_15 | GPIO_PIN_14 | GPIO_PIN_13 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_10 |
                          GPIO_PIN_11 | GPIO_PIN_9 | GPIO_PIN_12 | GPIO_PIN_8;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin       = GPIO_PIN_15 | GPIO_PIN_8 | GPIO_PIN_5 | GPIO_PIN_4 | GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin   = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_15 | GPIO_PIN_14 | GPIO_PIN_10 | GPIO_PIN_9 | GPIO_PIN_8;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_1 | GPIO_PIN_0 | GPIO_PIN_3 | GPIO_PIN_5 | GPIO_PIN_4 | GPIO_PIN_13 |
                          GPIO_PIN_14 | GPIO_PIN_12 | GPIO_PIN_15 | GPIO_PIN_11;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

    /* GPIO_InitStruct */
    GPIO_InitStruct.Pin       = GPIO_PIN_0;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

/******************************************************************************************************
 *	函 数 名: SDRAM_Initialization_Sequence
 *	入口参数: hsdram - SDRAM_HandleTypeDef定义的变量，即表示定义的sdram
 *	返 回 值: 无
 *	函数功能: SDRAM 参数配置
 *	说    明: 配置SDRAM相关时序和控制方式
 *******************************************************************************************************/
void SDRAM_Initialization_Sequence(SDRAM_HandleTypeDef* phsdram)
{
    __IO uint32_t            tmpmrd = 0;
    FMC_SDRAM_CommandTypeDef Command;

    /* Configure a clock configuration enable command */
    Command.CommandMode            = FMC_SDRAM_CMD_CLK_ENABLE;
    Command.CommandTarget          = FMC_COMMAND_TARGET_BANK;
    Command.AutoRefreshNumber      = 1;
    Command.ModeRegisterDefinition = 0;
    HAL_SDRAM_SendCommand(phsdram, &Command, SDRAM_TIMEOUT);
    while (HAL_SDRAM_GetState(phsdram) == HAL_SDRAM_STATE_BUSY)
    {
    }
    HAL_Delay(2);

    /* Configure a PALL (precharge all) command */
    Command.CommandMode            = FMC_SDRAM_CMD_PALL;
    Command.CommandTarget          = FMC_COMMAND_TARGET_BANK;
    Command.AutoRefreshNumber      = 1;
    Command.ModeRegisterDefinition = 0;
    HAL_SDRAM_SendCommand(phsdram, &Command, SDRAM_TIMEOUT);
    while (HAL_SDRAM_GetState(phsdram) == HAL_SDRAM_STATE_BUSY)
    {
    }

    /* Configure a Auto-Refresh command */
    Command.CommandMode            = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
    Command.CommandTarget          = FMC_COMMAND_TARGET_BANK;
    Command.AutoRefreshNumber      = 8;
    Command.ModeRegisterDefinition = 0;
    HAL_SDRAM_SendCommand(phsdram, &Command, SDRAM_TIMEOUT);
    while (HAL_SDRAM_GetState(phsdram) == HAL_SDRAM_STATE_BUSY)
    {
    }

    /* Program the external memory mode register */
    tmpmrd = (uint32_t) SDRAM_MODEREG_BURST_LENGTH_1 | SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL |
             SDRAM_MODEREG_CAS_LATENCY_3 | SDRAM_MODEREG_OPERATING_MODE_STANDARD | SDRAM_MODEREG_WRITEBURST_MODE_SINGLE;

    Command.CommandMode            = FMC_SDRAM_CMD_LOAD_MODE; // 加载模式寄存器命令
    Command.CommandTarget          = FMC_COMMAND_TARGET_BANK; // 选择要控制的区域
    Command.AutoRefreshNumber      = 1;
    Command.ModeRegisterDefinition = tmpmrd;
    HAL_SDRAM_SendCommand(phsdram, &Command, SDRAM_TIMEOUT); // 发送控制指令
    while (HAL_SDRAM_GetState(phsdram) == HAL_SDRAM_STATE_BUSY)
    {
    }

    HAL_SDRAM_ProgramRefreshRate(phsdram, 2166); // 配置刷新率 1543
}

// #define SDRAM_Size 32*1024*1024  //32M字节

/******************************************************************************************************
 *	函 数 名: SDRAM_Test
 *	入口参数: 无
 *	返 回 值: SUCCESS - 成功，ERROR - 失败
 *	函数功能: SDRAM测试
 *	说    明: 先以16位的数据宽度写入数据，再读取出来一一进行比较，随后以8位的数据宽度写入，
 *				 用以验证NBL0和NBL1两个引脚的连接是否正常。
 *******************************************************************************************************/

uint8_t SDRAM_Test(uint32_t BaseAddr, uint32_t size)
{
    uint32_t       i = 0; // 计数变量
    __IO uint32_t* pSDRAM_32b;
    __IO uint16_t* pSDRAM_16b;
    __IO uint8_t*  pSDRAM_8b;
    uint32_t       ReadData_32b = 0; // 读取到的数据
    uint16_t       ReadData_16b = 0;
    uint8_t        ReadData_8b  = 0;

    uint32_t ExecutionTime_Begin; // 开始时间
    uint32_t ExecutionTime_End;   // 结束时间
    uint32_t ExecutionTime;       // 执行时间
    float    ExecutionSpeed;      // 执行速度

    printf("\r\n***********************************************************************************************\r\n");
    printf("\r\n进行速度测试>>>\r\n\r\n");

    // 写入 >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    pSDRAM_32b = (uint32_t*) BaseAddr;
    printf("以32位数据宽度写入...\r\n");
    ExecutionTime_Begin = HAL_GetTick(); // 获取 systick 当前时间，单位ms
    for (i = 0; i < size / 4; i++)
    {
        *pSDRAM_32b++ = i; // 写入数据
    }
    ExecutionTime_End = HAL_GetTick();                                     // 获取 systick 当前时间，单位ms
    ExecutionTime     = ExecutionTime_End - ExecutionTime_Begin;           // 计算擦除时间，单位ms
    ExecutionSpeed    = (float) size / 1024 / 1024 / ExecutionTime * 1000; // 计算速度，单位 MB/S
    printf("写入数据完毕，大小：%ld MB，耗时: %ld ms, 写入速度：%.2f MB/s\r\n", size / 1024 / 1024, ExecutionTime,
           ExecutionSpeed);

    // 读取	>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    pSDRAM_32b          = (uint32_t*) BaseAddr;
    ExecutionTime_Begin = HAL_GetTick(); // 获取 systick 当前时间，单位ms
    for (i = 0; i < size / 4; i++)
    {
        ReadData_32b = *pSDRAM_32b++; // 从SDRAM读出数据
    }
    ExecutionTime_End = HAL_GetTick();                                     // 获取 systick 当前时间，单位ms
    ExecutionTime     = ExecutionTime_End - ExecutionTime_Begin;           // 计算擦除时间，单位ms
    ExecutionSpeed    = (float) size / 1024 / 1024 / ExecutionTime * 1000; // 计算速度，单位 MB/S
    printf("读取数据完毕，大小：%ld MB，耗时: %ld ms, 读取速度：%.2f MB/s\r\n", size / 1024 / 1024, ExecutionTime,
           ExecutionSpeed);

    //// 数据校验 >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    pSDRAM_32b = (uint32_t*) BaseAddr;
    printf("进行数据校验...\r\n");
    for (i = 0; i < size / 4; i++)
    {
        ReadData_32b = *pSDRAM_32b++; // 从SDRAM读出数据
        if (ReadData_32b != i)        // 检测数据，若不相等，跳出函数,返回检测失败结果。
        {
            printf("\r\nSDRAM测试失败！！出错位置：%ld,读出数据：%ld\r\n ", i, ReadData_32b);
            return ERROR; // 返回失败标志
        }
    }

    printf("32位数据宽度读写通过。\r\n\r\n以16位数据宽度写入...\r\n");
    pSDRAM_16b          = (uint16_t*) BaseAddr;
    ExecutionTime_Begin = HAL_GetTick();
    for (i = 0; i < size / 2; i++)
    {
        *pSDRAM_16b++ = (uint16_t) i;
    }
    ExecutionTime_End = HAL_GetTick();
    ExecutionTime     = ExecutionTime_End - ExecutionTime_Begin;
    ExecutionSpeed    = (float) size / 1024 / 1024 / ExecutionTime * 1000; // 计算速度，单位 MB/S
    printf("写入数据完毕，大小：%ld MB，耗时: %ld ms, 写入速度：%.2f MB/s\r\n", size / 1024 / 1024, ExecutionTime,
           ExecutionSpeed);

    // 读取	>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    pSDRAM_16b          = (uint16_t*) BaseAddr;
    ExecutionTime_Begin = HAL_GetTick(); // 获取 systick 当前时间，单位ms
    for (i = 0; i < size / 2; i++)
    {
        ReadData_16b = *pSDRAM_16b++; // 从SDRAM读出数据
    }
    ExecutionTime_End = HAL_GetTick();                                     // 获取 systick 当前时间，单位ms
    ExecutionTime     = ExecutionTime_End - ExecutionTime_Begin;           // 计算擦除时间，单位ms
    ExecutionSpeed    = (float) size / 1024 / 1024 / ExecutionTime * 1000; // 计算速度，单位 MB/S
    printf("读取数据完毕，大小：%ld MB，耗时: %ld ms, 读取速度：%.2f MB/s\r\n", size / 1024 / 1024, ExecutionTime,
           ExecutionSpeed);

    //// 数据校验 >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    printf("进行数据校验...\r\n");
    pSDRAM_16b = (uint16_t*) BaseAddr;
    for (i = 0; i < size / 2; i++)
    {
        ReadData_16b = *pSDRAM_16b++;
        if (ReadData_16b != (uint16_t) i) // 检测数据，若不相等，跳出函数,返回检测失败结果。
        {
            printf("\r\n16位数据宽度读写测试失败！！\r\n");
            printf("请检查NBL0和NBL1的连接\r\n");
            return ERROR; // 返回失败标志
        }
    }

    printf("16位数据宽度读写通过。\r\n\r\n以8位数据宽度写入...\r\n");
    pSDRAM_8b           = (uint8_t*) BaseAddr;
    ExecutionTime_Begin = HAL_GetTick();
    for (i = 0; i < size; i++)
    {
        *pSDRAM_8b++ = (uint8_t) i;
    }
    ExecutionTime_End = HAL_GetTick();
    ExecutionTime     = ExecutionTime_End - ExecutionTime_Begin;
    ExecutionSpeed    = (float) size / 1024 / 1024 / ExecutionTime * 1000; // 计算速度，单位 MB/S
    printf("写入数据完毕，大小：%ld MB，耗时: %ld ms, 写入速度：%.2f MB/s\r\n", size / 1024 / 1024, ExecutionTime,
           ExecutionSpeed);

    // 读取	>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    pSDRAM_8b           = (uint8_t*) BaseAddr;
    ExecutionTime_Begin = HAL_GetTick(); // 获取 systick 当前时间，单位ms
    for (i = 0; i < size; i++)
    {
        ReadData_8b = *pSDRAM_8b++; // 从SDRAM读出数据
    }
    ExecutionTime_End = HAL_GetTick();                                     // 获取 systick 当前时间，单位ms
    ExecutionTime     = ExecutionTime_End - ExecutionTime_Begin;           // 计算擦除时间，单位ms
    ExecutionSpeed    = (float) size / 1024 / 1024 / ExecutionTime * 1000; // 计算速度，单位 MB/S
    printf("读取数据完毕，大小：%ld MB，耗时: %ld ms, 读取速度：%.2f MB/s\r\n", size / 1024 / 1024, ExecutionTime,
           ExecutionSpeed);

    //// 数据校验 >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
    printf("进行数据校验...\r\n");
    pSDRAM_8b = (uint8_t*) BaseAddr;
    for (i = 0; i < size; i++)
    {
        ReadData_8b = *pSDRAM_8b++;
        if (ReadData_8b != (uint8_t) i) // 检测数据，若不相等，跳出函数,返回检测失败结果。
        {
            printf("\r\n8位数据宽度读写测试失败！！\r\n");
            printf("请检查NBL0和NBL1的连接\r\n");
            return ERROR; // 返回失败标志
        }
    }

    printf("8位数据宽度读写通过。\r\n\r\nSDRAM读写测试通过，系统正常\r\n");
    printf("\r\n***********************************************************************************************\r\n");

    return SUCCESS; // 返回成功标志
}
