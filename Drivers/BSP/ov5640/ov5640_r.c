#include "ov5640_r.h"
#include "dcmi.h"
#include "led.h"
#include "ov5640_conf.h"
#include "sw_i2c.h"
#include <stdio.h>

int ov5640_i2c_bus_id;
#define OV5640_DEVICE_ADDRESS 0X78 // OV5640地址
#define XVCLK 2400

/* ======================================= OV5640 I2C IO ======================================= */
void ov5640_i2c_io_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /*
        I2C CLK Pin = PG2
        I2C SDA Pin = PG3
    */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pin   = GPIO_PIN_2;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
    GPIO_InitStruct.Pin  = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_3, GPIO_PIN_SET);
}

void ov5640_i2c_delay(void)
{
    volatile int t = 100;
    while (t--)
    {
    }
}

uint8_t ov5640_i2c_sda_in(void)
{
    if (HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_3) == GPIO_PIN_SET)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}
void ov5640_i2c_sda_out(uint8_t val)
{
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_3, val);
}
void ov5640_i2c_clk_out(uint8_t val)
{
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_2, val);
}

void ov5640_i2c_write(uint16_t reg_addr, uint8_t reg_data)
{
    i2c_bus_send(ov5640_i2c_bus_id, reg_addr, 1, &reg_data, 1);
}
uint8_t ov5640_i2c_read(uint16_t reg_addr)
{
    uint8_t reg_data = 0;
    i2c_bus_receive(ov5640_i2c_bus_id, reg_addr, 1, &reg_data, 1);
    return reg_data;
}

/* ======================================= OV5640 Function ======================================= */

void OV5640_Init(uint32_t PixFormat)
{
    // I2C 配置
    sw_i2c_config_t ov5640_i2c_config = {0};
    ov5640_i2c_config.DevAddr         = OV5640_DEVICE_ADDRESS;
    ov5640_i2c_config.io_init         = ov5640_i2c_io_init;
    ov5640_i2c_config.io_delay        = ov5640_i2c_delay;
    ov5640_i2c_config.io_clk          = ov5640_i2c_clk_out;
    ov5640_i2c_config.io_sda_in       = ov5640_i2c_sda_in;
    ov5640_i2c_config.io_sda_out      = ov5640_i2c_sda_out;
    ov5640_i2c_bus_id                 = sw_i2c_init(&ov5640_i2c_config);
    if (ov5640_i2c_bus_id < 0)
    {
        printf("ov5640 i2c init error\r\n");
        return;
    }

    // POWER引脚初始化
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin              = GPIO_PIN_7;
    GPIO_InitStruct.Mode             = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull             = GPIO_NOPULL;
    GPIO_InitStruct.Speed            = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    // 高电平 摄像头停止工作
    OV5640_PWDN_ON;

    // 等待电源稳定
    HAL_Delay(10);

    // 开启摄像头
    OV5640_PWDN_OFF;

    // 等待至少20ms才可配置寄存器
    HAL_Delay(30);

    ov5640_i2c_write(0x3103, 0x11); // 根据手册的建议，复位之前，直接将时钟输入引脚的时钟作为主时钟
    ov5640_i2c_write(0x3008, 0x82); // 执行一次软复位
    HAL_Delay(10);                  // 延时5ms

    uint32_t id = OV5640_ReadID();
    printf("OV5640 ID: 0x%lx\r\n", id);
    if (id == 0x5640)
    {
        // init list regs
        for (uint32_t i = 0; i < sizeof(OV5640_INIT_Config) / 4; i++)
        {
            ov5640_i2c_write(OV5640_INIT_Config[i][0], OV5640_INIT_Config[i][1]);
            HAL_Delay(1);
            int Verify_Reg = ov5640_i2c_read(OV5640_INIT_Config[i][0]); // 读取配置，用于
            if (OV5640_INIT_Config[i][1] != Verify_Reg)                 // 配置不成功
            {
                printf("出错位置：%lu\r\n", i); // 打印出错位置
                printf("0x%x-0x%x-0x%x\r\n", OV5640_INIT_Config[i][0], OV5640_INIT_Config[i][1], Verify_Reg);
            }
        }

        OV5640_SetPixFormat(PixFormat, 0x0f);
        OV5640_SetImageSize(OV5640_Width, OV5640_Height);
    }
}

uint32_t OV5640_ReadID(void)
{
    uint32_t oid = ov5640_i2c_read(OV5640_ChipID_H);
    oid <<= 8;
    oid |= (uint32_t) ov5640_i2c_read(OV5640_ChipID_L);
    return oid;
}

void OV5640_SetPixFormat(uint32_t Format, uint32_t JPEGscale)
{
    uint8_t temp = 0;
    switch (Format)
    {
        case OV5640_FORMAT_RGB565:
            ov5640_i2c_write(OV5640_FORMAT_CONTROL, 0x6F); // 此处设置为RGB565格式，序列为 G[2:0]B[4:0], R[4:0]G[5:3]
            ov5640_i2c_write(OV5640_FORMAT_CONTROL_MUX, 0x01); // 设置ISP的格式
            break;
        case OV5640_FORMAT_GRAY:
            ov5640_i2c_write(OV5640_FORMAT_CONTROL, 0x10);     // 设置数据接口输出的格式
            ov5640_i2c_write(OV5640_FORMAT_CONTROL_MUX, 0x00); // 设置ISP的格式
            break;
        case OV5640_FORMAT_JPEG:
            ov5640_i2c_write(OV5640_FORMAT_CONTROL, 0x30);                        // 设置数据接口输出的格式
            ov5640_i2c_write(OV5640_FORMAT_CONTROL_MUX, 0x00);                    // 设置ISP的格式
            ov5640_i2c_write(OV5640_JPEG_MODE_SELECT, 0x02);                      // JPEG 模式2
            ov5640_i2c_write(OV5640_JPEG_VFIFO_CTRL00, 0xA0);                     // JPEG 固定行数
            ov5640_i2c_write(0x4407, JPEGscale & 0x3F);                           // JPEG 压缩等级
			printf("JPEG Compress level: %u\r\n", ov5640_i2c_read(0x4407) & 0x3F);
            ov5640_i2c_write(OV5640_JPEG_VFIFO_HSIZE_H, OV5640_Width >> 8);       // JPEG输出水平尺寸,高字节
            ov5640_i2c_write(OV5640_JPEG_VFIFO_HSIZE_L, (uint8_t) OV5640_Width);  // JPEG输出水平尺寸,低字节
            ov5640_i2c_write(OV5640_JPEG_VFIFO_VSIZE_H, OV5640_Height >> 8);      // JPEG输出垂直尺寸,低字节
            ov5640_i2c_write(OV5640_JPEG_VFIFO_VSIZE_L, (uint8_t) OV5640_Height); // JPEG输出垂直尺寸,低字节

            break;
        default:
            break;
    }

    temp = ov5640_i2c_read(0x3821); // 读取寄存器值，Bit[5]用于是否使能JPEG模式
    ov5640_i2c_write(0x3821, (temp & 0xDF) | ((Format == OV5640_FORMAT_JPEG) ? 0x20 : 0x00));

    temp = ov5640_i2c_read(0x3002); // 读取寄存器值，Bit[7]、Bit[4]和Bit[2]使能 VFIFO、JFIFO、JPG
    ov5640_i2c_write(0x3002, (temp & 0xE3) | ((Format == OV5640_FORMAT_JPEG) ? 0x00 : 0x1C));

    temp = ov5640_i2c_read(0x3006); // 读取寄存器值，Bit[5]和Bit[3] 用于是否使能JPG时钟
    ov5640_i2c_write(0x3006, (temp & 0xD7) | ((Format == OV5640_FORMAT_JPEG) ? 0x28 : 0x00));
}

void OV5640_SetImageSize(uint32_t width, uint32_t height)
{
    // OV5640的很多操作，都要加上这种对应 group 的配置
    ov5640_i2c_write(OV5640_GroupAccess, 0X03); // 开始 group 3 的配置

    ov5640_i2c_write(OV5640_TIMING_DVPHO_H, width >> 8); // DVPHO，设置输出水平尺寸
    ov5640_i2c_write(OV5640_TIMING_DVPHO_L, width & 0xff);
    ov5640_i2c_write(OV5640_TIMING_DVPVO_H, height >> 8); // DVPVO，设置输出垂直尺寸
    ov5640_i2c_write(OV5640_TIMING_DVPVO_L, height & 0xff);

    ov5640_i2c_write(OV5640_GroupAccess, 0X13); // 结束配置
    ov5640_i2c_write(OV5640_GroupAccess, 0Xa3); // 启用设置
}
