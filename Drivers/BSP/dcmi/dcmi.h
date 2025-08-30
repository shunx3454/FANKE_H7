#ifndef __BSP_DCMI_H_
#define __BSP_DCMI_H_
#include "main.h"

extern __IO uint32_t LineMAX;
extern __IO uint32_t DCMI_DMA_CpltCNT;
extern __IO uint32_t DCMI_FRAME_CpltCNT;

#define DCMI_DMA_BUF_SIZE (0x2000U)

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief DCMI 初始化
 * @param is_jepg_mode 是否使用JPEG模式
 */
void DCMI_Init(uint32_t is_jepg_mode);

/**
 * @brief DCMI 连续捕获，DMA为双缓冲区
 * @param is_allocate 是否主动分配DMA缓存
 * @param is_continus 是否开启连续捕获
 * @param chang_buffer_callback DMA传输完成回调，传入参数1为DMA传输完成的缓存地址的指针
 * @param frame_cplt_callback
 * 帧接收完成回调，参数1为DMA当前使用的缓存地址的指针，参数2为帧完成前已经传输的字节数，但未触发DMA完成中断
 */
void DCMI_StartCapture(uint32_t is_allocate, uint32_t is_continus, void (*chang_buffer_callback)(void**),
					   void (*frame_cplt_callback)(void**, uint32_t));

/**
 * @brief 设置DCMI捕获窗口，JPEG模式不可用
 * @param StartLine 起始行 （0开始）
 * @param StartPix 起始像素点 （0开始，注意与像素点字节数对其，否则颜色格式不对）
 * @param Lines 窗口行数 （1开始）
 * @param WidthPixs 窗口宽度像素 （1开始，注意该数目为4的倍数，否则DMA可能出错）
 */
void DCMI_SetWindow(uint32_t StartLine, uint32_t StartPix, uint32_t Lines, uint32_t WidthPixs);

#ifdef __cplusplus
}
#endif
#endif