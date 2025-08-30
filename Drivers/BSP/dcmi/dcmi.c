#include "dcmi.h"
#include "board_config.h"
#include <string.h>

__IO uint32_t DCMI_DMA_CpltCNT	 = 0;
__IO uint32_t DCMI_FRAME_CpltCNT = 0;
__IO uint32_t Lines				 = 0;
__IO uint32_t LineMAX			 = 0;

void*		   dcmi_dma_buf0 = NULL;
void*		   dcmi_dma_buf1 = NULL;
static uint8_t buf0[DCMI_DMA_BUF_SIZE] __ALIGNED(32) __ATTR_SRAM2;
static uint8_t buf1[DCMI_DMA_BUF_SIZE] __ALIGNED(32) __ATTR_SRAM2;

static void dcmi_dma_change_buffer_nop(void** pbuf);
static void frame_complete_nop(void** pbuf, uint32_t len);
void (*dcmi_dma_chang_buffer_callback)(void**);
void (*frame_complete_callback)(void**, uint32_t);

void DCMI_Init(uint32_t is_jepg_mode)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin				 = GPIO_PIN_10 | GPIO_PIN_9 | GPIO_PIN_11;
	GPIO_InitStruct.Mode			 = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull			 = GPIO_NOPULL;
	GPIO_InitStruct.Speed			 = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate		 = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

	GPIO_InitStruct.Pin		  = GPIO_PIN_3;
	GPIO_InitStruct.Mode	  = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull	  = GPIO_NOPULL;
	GPIO_InitStruct.Speed	  = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

	GPIO_InitStruct.Pin		  = GPIO_PIN_5 | GPIO_PIN_4 | GPIO_PIN_6;
	GPIO_InitStruct.Mode	  = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull	  = GPIO_NOPULL;
	GPIO_InitStruct.Speed	  = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

	GPIO_InitStruct.Pin		  = GPIO_PIN_7 | GPIO_PIN_6;
	GPIO_InitStruct.Mode	  = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull	  = GPIO_NOPULL;
	GPIO_InitStruct.Speed	  = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	GPIO_InitStruct.Pin		  = GPIO_PIN_6 | GPIO_PIN_4;
	GPIO_InitStruct.Mode	  = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull	  = GPIO_NOPULL;
	GPIO_InitStruct.Speed	  = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	// DMA 配置
	DMA1_Stream0->CR &= ~(3 << 23); // 存储器：4节拍单次突发传输
	DMA1_Stream0->CR |= (1 << 23);
	DMA1_Stream0->CR &= ~(3 << 21); // 外设单次突发传输
	DMA1_Stream0->CR |= (3 << 16);	// 优先级非常高
	DMA1_Stream0->CR &= ~(3 << 13); // 存储器字数据
	DMA1_Stream0->CR |= (2 << 13);
	DMA1_Stream0->CR &= ~(3 << 11); // 外设字数据
	DMA1_Stream0->CR |= (2 << 11);
	DMA1_Stream0->CR |= (1 << 10); // 存储器自增
	DMA1_Stream0->CR &= ~(1 << 9); // 外设固定
	DMA1_Stream0->CR &= ~(3 << 6); // 外设到储器
	DMA1_Stream0->CR &= ~(1 << 5); // DMA为流控制器
	DMA1_Stream0->PAR = (uint32_t) &(DCMI->DR);
	// DMA FIFO配置
	DMA1_Stream0->FCR |= (1 << 2); // 使用FIFO
	DMA1_Stream0->FCR |= (3 << 0); // FIFO全满阈值
	// DMAMUX 配置
	DMAMUX1_Channel0->CCR |= DMA_REQUEST_DCMI;

	// DCMI模式配置
	DCMI->CR &= ~(1 << 19); // 捕获所有行
	DCMI->CR &= ~(3 << 16); // 捕获行所有字节
	DCMI->CR &= ~(3 << 10); // 捕获8位数据
	DCMI->CR &= ~(3 << 8);	// 捕获所有帧
	DCMI->CR &= ~(1 << 7);	// VSYNC 为低电平，数据无效
	DCMI->CR &= ~(1 << 6);	// HSYNC 为低电平，数据无效
	DCMI->CR |= (1 << 5);	// PCLK上升沿有效
	DCMI->CR &= ~(1 << 4);	// 使用硬件信号DCMI_HSYNC/DCMI_VSYNC同步
	DCMI->CR &= ~(1 << 3);
	DCMI->CR |= ((is_jepg_mode ? 1 : 0) << 3); // 使能JPEG模式
	DCMI->CR |= (1 << 14);					   // 使能DCMI
	// DCMI 中断配置
	DCMI->IER |= (1 << 4); // 使能行同步中断
	DCMI->IER |= (1 << 3); // 使能帧同步中断
	// DCMI->IER |= (1 << 2); // 使能内嵌码中断
	DCMI->IER |= (1 << 1); // 使能溢出中断
	DCMI->IER |= (1 << 0); // 使能帧完成接受行中断
}

void DCMI_StartCapture(uint32_t is_allocate, uint32_t is_continus, void (*chang_buffer_callback)(void**),
					   void (*frame_cplt_callback)(void**, uint32_t))
{
	if (frame_cplt_callback != NULL)
		frame_complete_callback = frame_cplt_callback;
	else
		frame_complete_callback = frame_complete_nop;

	if (chang_buffer_callback != NULL) {
		dcmi_dma_chang_buffer_callback = chang_buffer_callback;
		if (is_allocate) {
			dcmi_dma_buf0 = NULL;
			dcmi_dma_buf1 = NULL;
			dcmi_dma_chang_buffer_callback(&dcmi_dma_buf0);
			dcmi_dma_chang_buffer_callback(&dcmi_dma_buf1);
		} else {
			dcmi_dma_buf0 = buf0;
			dcmi_dma_buf1 = buf1;
		}
	} else {
		dcmi_dma_chang_buffer_callback = dcmi_dma_change_buffer_nop;
		dcmi_dma_buf0				   = buf0;
		dcmi_dma_buf1				   = buf1;
	}

	DCMI->CR &= ~(1 << 0); // 关闭 DCMI

	DMA1_Stream0->CR &= ~(0xf << 1); // 关闭DMA中断使能
	DMA1_Stream0->CR &= ~(1 << 0);	 // 关闭DMA
	while ((DCMI->CR & 1) == 1)		 // 等待DMA失能
		;
	DMA1->LIFCR |= (0x3D << 0); // 清除DMA所有中断标志

	// DMA 中断配置
	DMA1_Stream0->FCR |= (1 << 7); // 开启FIFO错误中断
	DMA1_Stream0->CR |= (1 << 4);  // 使能传输完成中断
	DMA1_Stream0->CR |= (1 << 2);  // 使能传输错误中断

	DMA1_Stream0->CR |= (1 << 8);  // DMA循环模式
	DMA1_Stream0->CR |= (1 << 18); // 开启双缓冲模式
	DMA1_Stream0->NDTR = DCMI_DMA_BUF_SIZE / 4;
	DMA1_Stream0->M0AR = (uint32_t) dcmi_dma_buf0;
	DMA1_Stream0->M1AR = (uint32_t) dcmi_dma_buf1;
	DMA1_Stream0->CR |= (1 << 0); // 启动DMA

	DCMI->CR &= ~(1 << 1);
	DCMI->CR |= ((is_continus ? 0 : 1) << 1); // 模式
	DCMI->CR |= (1 << 0);					  // 开启捕获
}

void DCMI_SetWindow(uint32_t StartLine, uint32_t StartPix, uint32_t Lines, uint32_t WidthPixs)
{
	DCMI->CWSTRTR &= ~(0x1fff << 16);
	DCMI->CWSTRTR |= (StartLine & 0x1fff) << 16;
	DCMI->CWSTRTR &= ~(0x3fff);
	DCMI->CWSTRTR |= (StartPix & 0x3fff);
	DCMI->CWSIZER &= ~(0x3fff << 16);
	DCMI->CWSIZER |= ((Lines - 1) & 0x3fff) << 16;
	DCMI->CWSIZER &= ~(0x3fff);
	DCMI->CWSIZER |= (WidthPixs - 1) & 0x3fff;
	DCMI->CR |= (1 << 2);
}

static void dcmi_dma_change_buffer_nop(void** pbuf)
{
	(void) pbuf;
}

static void frame_complete_nop(void** pbuf, uint32_t len)
{
	(void) pbuf;
	(void) len;
}

void DMA1_Stream0_IRQHandler(void)
{
	// 传输完成中断
	if ((DMA1->LISR >> 5) & 1) {
		DMA1->LIFCR |= (1 << 5);
		DCMI_DMA_CpltCNT++;

		void** pbuffer = NULL;
		// 正在使用 M1AR
		if ((DMA1_Stream0->CR >> 19) & 1)
			pbuffer = &dcmi_dma_buf0;
		// 正在使用 M0AR
		else
			pbuffer = &dcmi_dma_buf1;

		// 这里的 *pData = dcmi_dma_buf是从DCMI_DMA_Pool内存池分配的
		// MPU已经关闭了读写Cache，不用InvalidateDCache
		// SCB_InvalidateDCache_by_Addr(pData, DCMI_DMA_BUF_SIZE * 4);
		// 发送至LWIP
		dcmi_dma_chang_buffer_callback(pbuffer);
	}
	// 传输错误中断
	if ((DMA1->LISR >> 3) & 1) {
		DMA1->LIFCR |= (1 << 3);
		printf("DCMI DMA trans error\r\n");
	}
	// FIFO错误中断
	if ((DMA1->LISR >> 0) & 1) {
		DMA1->LIFCR |= (1 << 0);
		printf("DCMI DMA FIFO error\r\n");
	}
}

void DCMI_IRQHandler(void)
{
	// 行同步中断
	if ((DCMI->MISR >> 4) & 1) {
		DCMI->ICR |= (1 << 4);
		Lines++;
	}
	// 帧同步中断
	if (DCMI->MISR >> 3 & 1) {
		DCMI->ICR |= (1 << 3);
		LineMAX = Lines;
		Lines	= 0;
	}
	// 溢出中断
	if ((DCMI->MISR >> 1) & 1) {
		DCMI->ICR |= (1 << 1);
		printf("DCMI OVF\r\n");
	}
	// 帧完成中断
	if ((DCMI->MISR >> 0) & 1) {
		DCMI->ICR |= (1 << 0);
		DCMI_FRAME_CpltCNT++;

		void** pbuffer = NULL;
		// 正在使用 M1AR
		if ((DMA1_Stream0->CR >> 19) & 1)
			pbuffer = &dcmi_dma_buf1;
		// 正在使用 M0AR
		else
			pbuffer = &dcmi_dma_buf0;

		frame_complete_callback(pbuffer, DCMI_DMA_BUF_SIZE - DMA1_Stream0->NDTR * 4);
	}
}