#include "ov5640_t.h"
#include "ov5640.h"
#include "sw_i2c.h"

#define OV5640_DEVICE_ADDRESS 0X78 // OV5640地址


OV5640_Object_t ov5640;
int             ov5640_i2c_bus_id;

void    ov5640_i2c_io_init(void);
void    ov5640_i2c_delay(void);
void    ov5640_i2c_clk_out(uint8_t val);
uint8_t ov5640_i2c_sda_in(void);
void    ov5640_i2c_sda_out(uint8_t val);

int32_t OV5640_IO_Init(void);
int32_t OV5640_IO_DeInit(void);
int32_t OV5640_IO_WriteReg(uint16_t Addr, uint16_t Reg, uint8_t* pData, uint16_t Length);
int32_t OV5640_IO_ReadReg(uint16_t Addr, uint16_t Reg, uint8_t* pData, uint16_t Length);
int32_t OV5640_GetTick(void);

OV5640_IO_t ov5640_IO = {OV5640_IO_Init,     OV5640_IO_DeInit,  OV5640_DEVICE_ADDRESS,
                         OV5640_IO_WriteReg, OV5640_IO_ReadReg, OV5640_GetTick};

void ov5640_init()
{
    OV5640_RegisterBusIO(&ov5640, &ov5640_IO);
    int32_t ret = OV5640_Init(&ov5640, OV5640_R800x480, OV5640_JPEG);
    printf("OV5640_Init %ld\r\n", ret);

	OV5640_SetPCLK(&ov5640, OV5640_PCLK_48M);

    uint32_t id;
    OV5640_ReadID(&ov5640, &id);
    printf("OV5640 ID=0x%lX\r\n", id);

	OV5640_SetLightMode(&ov5640, OV5640_LIGHT_AUTO);
	OV5640_SetColorEffect(&ov5640, OV5640_COLOR_EFFECT_NONE);
	OV5640_SetBrightness(&ov5640, 1);
	OV5640_SetSaturation(&ov5640, 1);
	OV5640_SetContrast(&ov5640, 1);
	OV5640_SetHueDegree(&ov5640, 1);
	OV5640_MirrorFlipConfig(&ov5640, OV5640_MIRROR_FLIP_NONE);
	OV5640_ZoomConfig(&ov5640 ,OV5640_ZOOM_x1);
	OV5640_SetResolution(&ov5640, OV5640_R800x480);
	OV5640_SetPixelFormat(&ov5640, OV5640_JPEG);
	OV5640_SetPolarities(&ov5640, OV5640_POLARITY_PCLK_HIGH, OV5640_POLARITY_HREF_HIGH, OV5640_POLARITY_VSYNC_HIGH);

	ret = OV5640_EnableDVPMode(&ov5640);
	printf("OV5640_EnableDVPMode ret=%ld\r\n", ret);

	ret = OV5640_Start(&ov5640);
	printf("OV5640_Start ret=%ld\r\n", ret);
}

int32_t OV5640_IO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct   = {0};
    sw_i2c_config_t  ov5640_i2c_config = {0};
    ov5640_i2c_config.DevAddr          = OV5640_DEVICE_ADDRESS;
    ov5640_i2c_config.io_init          = ov5640_i2c_io_init;
    ov5640_i2c_config.io_delay         = ov5640_i2c_delay;
    ov5640_i2c_config.io_clk           = ov5640_i2c_clk_out;
    ov5640_i2c_config.io_sda_in        = ov5640_i2c_sda_in;
    ov5640_i2c_config.io_sda_out       = ov5640_i2c_sda_out;

    ov5640_i2c_bus_id = sw_i2c_init(&ov5640_i2c_config);
    if (ov5640_i2c_bus_id < 0)
    {
        printf("ov5640 i2c init error\r\n");
        return -1;
    }

    GPIO_InitStruct.Pin   = GPIO_PIN_7;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
    // 高电平 摄像头停止工作
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_7, GPIO_PIN_SET);
    // 等待电源稳定
    HAL_Delay(10);
    // 开启摄像头
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_7, GPIO_PIN_RESET);
    HAL_Delay(30);
    return 0;
}

int32_t OV5640_IO_DeInit(void)
{
    return 0;
}

int32_t OV5640_GetTick(void)
{
    return HAL_GetTick();
}

int32_t OV5640_IO_WriteReg(uint16_t Addr, uint16_t Reg, uint8_t* pData, uint16_t Length)
{
    i2c_bus_send(ov5640_i2c_bus_id, Reg, 1, pData, Length);
    return 0;
}

int32_t OV5640_IO_ReadReg(uint16_t Addr, uint16_t Reg, uint8_t* pData, uint16_t Length)
{
    i2c_bus_receive(ov5640_i2c_bus_id, Reg, 1, pData, Length);
    return 0;
}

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
