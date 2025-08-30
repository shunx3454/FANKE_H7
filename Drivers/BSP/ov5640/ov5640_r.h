#ifndef __BSP_OV5640_R_H_
#define __BSP_OV5640_R_H_
#include "main.h"

// 1. 定义OV5640实际输出的图像大小，可以根据实际的应用或者显示屏进行调整
// 2. 这两个参数不会影响帧率
// 3. 因为配置的OV5640的ISP窗口比例为16:9(1920*1080，30帧)，用户设置的输出尺寸也应满足这个比例
// 4. 如果需要其它比例，需要修改初始化配置里的参数
#define OV5640_Width 640  // 图像长度
#define OV5640_Height 360 // 图像宽度

#define OV5640_ChipID_H 0x300A // 芯片ID寄存器 高字节
#define OV5640_ChipID_L 0x300B // 芯片ID寄存器 低字节

#define OV5640_FORMAT_CONTROL 0x4300     // 设置数据接口输出的格式
#define OV5640_FORMAT_CONTROL_MUX 0x501F // 设置ISP的格式

#define OV5640_JPEG_MODE_SELECT 0x4713   // JPEG模式选择，有1~6模式，用户可数据手册里的说明
#define OV5640_JPEG_VFIFO_CTRL00 0x4600  // 用于设置JPEG模式2是否固定输出宽度
#define OV5640_JPEG_VFIFO_HSIZE_H 0x4602 // JPEG输出水平尺寸,高字节
#define OV5640_JPEG_VFIFO_HSIZE_L 0x4603 // JPEG输出水平尺寸,低字节
#define OV5640_JPEG_VFIFO_VSIZE_H 0x4604 // JPEG输出垂直尺寸,低字节
#define OV5640_JPEG_VFIFO_VSIZE_L 0x4605 // JPEG输出垂直尺寸,低字节

#define OV5640_GroupAccess 0X3212    // 寄存器组访问
#define OV5640_TIMING_DVPHO_H 0x3808 // 输出水平尺寸,高字节
#define OV5640_TIMING_DVPHO_L 0x3809 // 输出水平尺寸,低字节
#define OV5640_TIMING_DVPVO_H 0x380A // 输出垂直尺寸,高字节
#define OV5640_TIMING_DVPVO_L 0x380B // 输出垂直尺寸,低字节
#define OV5640_TIMING_Flip 0x3820    // Bit[2:1]用于设置是否垂直翻转
#define OV5640_TIMING_Mirror 0x3821  // Bit[2:1]用于设置是否水平镜像

#define OV5640_AF_CMD_MAIN 0x3022  // AF 主命令
#define OV5640_AF_CMD_ACK 0x3023   // AF 命令确认
#define OV5640_AF_FW_STATUS 0x3029 // 对焦状态寄存器

// Pix Format
#define OV5640_FORMAT_RGB565 0
#define OV5640_FORMAT_GRAY 1
#define OV5640_FORMAT_JPEG 2

/*----------------------- 引脚配置宏 ----------------------- */
#define OV5640_PWDN_PIN GPIO_PIN_7 // PWDN 引脚
#define OV5640_PWDN_PORT GPIOG     // PWDN GPIO端口

// 低电平，不开启掉电模式，摄像头正常工作
#define OV5640_PWDN_OFF HAL_GPIO_WritePin(OV5640_PWDN_PORT, OV5640_PWDN_PIN, GPIO_PIN_RESET)

// 高电平，进入掉电模式，摄像头停止工作，此时功耗降到最低
#define OV5640_PWDN_ON HAL_GPIO_WritePin(OV5640_PWDN_PORT, OV5640_PWDN_PIN, GPIO_PIN_SET)

#ifdef __cplusplus
extern "C"
{
#endif

    void     OV5640_Init(uint32_t PixFormat);
    uint32_t OV5640_ReadID(void);
    void     OV5640_SetPixFormat(uint32_t Format, uint32_t JPEGscale);
    void     OV5640_SetImageSize(uint32_t width, uint32_t height);

#ifdef __cplusplus
}
#endif

#endif