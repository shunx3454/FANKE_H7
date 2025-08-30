#include <stdio.h>
#include <string.h>

#include "dcmi.h"
#include "ff.h"
#include "fs_test.h"
#include "lcd.h"
#include "led.h"
#include "lwip_app.h"
#include "main.h"
#include "ov5640_r.h"
#include "sd.h"
#include "sdram.h"
#include "uart.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "lwip/api.h"
#include "lwip/netif.h"

#define STATIC_IDLE_STACK_SIZE 256U
#define STATIC_TIMER_STACK_SIZE 256U

StaticTask_t	  IdleTaskTCB;
StaticTask_t	  TimerTaskTCB;
StackType_t		  IdleTaskStack[STATIC_IDLE_STACK_SIZE] ;
StackType_t		  TimerTaskStack[STATIC_TIMER_STACK_SIZE] ;
TaskHandle_t	  TaskAppMain;
SemaphoreHandle_t SemFrameCplt;
FATFS			  sdfs;
FIL				  img;
uint8_t			  jpg_buf[1024 * 1024] __ALIGNED(32) __ATTR_SDRAM;
__IO uint32_t	  recv_dcmi_len = 0;
__IO uint32_t	  img_saved		= 0;

extern "C" void change_buffer(void** pbuf);
extern "C" void save_jpgs(void** pbuf);
extern "C" void frame_cplt(void** pbuf, uint32_t len);
extern "C" void app_main(void* param);

int main()
{
	Board_Init();

	led_init();
	Uart_Config(&huart1, 115200);
	Sdram_Config();
	SdCard_Initialize();
	SdCard_Info_Print();

	FATfs_Mount(&sdfs, "/SD/");
	//  FATfs_Test();

	lwip_start();
	// Lcd_Initialize(320, 180);

	OV5640_Init(OV5640_FORMAT_JPEG);
	DCMI_Init(1);
	// DCMI_SetWindow(0, 0, 480, 800 * 2);
	// DCMI_StartSnapCapture();
	// DCMI_StartStreamCapture(0, NULL, NULL);

	xTaskCreate(app_main, "app main", 512, &gnetif, 5, &TaskAppMain);
	vTaskStartScheduler();

	// ReSharper disable once CppDFAEndlessLoop
	/*while (1)
	{
		printf("LineMAX=%lu\r\n", LineMAX);
		printf("DCMI_DMA_CpltCNT=%lu\r\n", DCMI_DMA_CpltCNT);
		printf("DCMI_FRAME_CpltCNT=%lu\r\n", DCMI_FRAME_CpltCNT);
		printf("DCMI_FRAME_SyncCNT=%lu\r\n", DCMI_FRAME_SyncCNT);
		DCMI_DMA_CpltCNT   = 0;
		DCMI_FRAME_CpltCNT = 0;
		DCMI_FRAME_SyncCNT = 0;
		HAL_Delay(1000);
	}*/
}

extern "C" void app_main(void* param)
{
#define SERVER_PORT 12345

	ip_addr_t server_ip;
	IP4_ADDR(&server_ip, 192, 168, 1, 104);
	// 查看dhcp是否分配成功
	while (ip4_addr_isany_val(((struct netif*) param)->ip_addr)) {
		vTaskDelay(100 / portTICK_PERIOD_MS);
	}

	struct netconn* conn = netconn_new(NETCONN_UDP);
	if (conn == NULL) {
		printf("netconn_new failed\n");
		vTaskDelete(NULL);
	}

	err_t err = netconn_connect(conn, &server_ip, SERVER_PORT);
	if (err != ERR_OK) {
		printf("netconn_connect failed: %d\n", err);
		netconn_delete(conn);
		vTaskDelete(NULL);
	}

	printf("[Client]: UDP connect ok!\r\n");
	netbuf* sentbuf = netbuf_new();
	// netbuf_delete(sentbuf);

	for (;;) {
		recv_dcmi_len = 0;
		DCMI_StartCapture(0, 0, save_jpgs, frame_cplt);
		while (!img_saved) {
			vTaskDelay(5);
		}
		img_saved = 0;

		// 计算 img大小
		printf("img size %lu bytes\r\n", recv_dcmi_len);
		/*for (int i = 0; i < 32; i++)
			printf("%02X ", jpg_buf[i]);
		printf("\r\n");*/

		/*UINT nw;
		if (f_open(&img, "/SD/img.jpg", FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
		{
			printf("f_open error\r\n");
			// ReSharper disable once CppDFAEndlessLoop
			while (1)
				;
		}
		if (f_write(&img, jpg_buf, recv_dcmi_len, &nw) != FR_OK)
		{
			printf("f_write error\r\n");
		}
		f_close(&img);
		printf("img write ok\r\n");
		vTaskDelay(2000);*/

		const uint8_t* ptr = jpg_buf;
		while (recv_dcmi_len) {
			if (recv_dcmi_len >= 4096) {
				netbuf_ref(sentbuf, ptr, 4096);
				err = netconn_send(conn, sentbuf);
				if (err != ERR_OK) {
					printf("netconn_send error:%d\r\n", err);
				}
				recv_dcmi_len -= 4096;
				ptr += 4096;
			} else {
				netbuf_ref(sentbuf, ptr, recv_dcmi_len);
				err = netconn_send(conn, sentbuf);
				if (err != ERR_OK) {
					printf("netconn_send error:%d\r\n", err);
				}
				recv_dcmi_len = 0;
				ptr			  = jpg_buf;
			}
		}
		printf("send img ok!\r\n");

		/*while (leftLen)
		{
			if (leftLen >= 1024)
			{
				err = netconn_write(conn, ptr, 1024, NETCONN_NOCOPY);
				if (err != ERR_OK)
				{
					printf("netconn_write error %d\r\n", err);
				}
				ptr += 1024;
				leftLen -= 1024;
			}
			else
			{
				err = netconn_write(conn, ptr, leftLen, NETCONN_NOCOPY);
				if (err != ERR_OK)
				{
					printf("netconn_write error %d\r\n", err);
				}
				leftLen = 0;
				ptr     = jpg_buf;
			}
		}*/
	}
}

extern "C" void vApplicationGetIdleTaskMemory(StaticTask_t** ppxIdleTaskTCBBuffer, StackType_t** ppxIdleTaskStackBuffer,
											  configSTACK_DEPTH_TYPE* puxIdleTaskStackSize)
{
	*ppxIdleTaskTCBBuffer	= &IdleTaskTCB;
	*ppxIdleTaskStackBuffer = IdleTaskStack;
	*puxIdleTaskStackSize	= STATIC_IDLE_STACK_SIZE;
}

extern "C" void vApplicationGetTimerTaskMemory(StaticTask_t**		   ppxTimerTaskTCBBuffer,
											   StackType_t**		   ppxTimerTaskStackBuffer,
											   configSTACK_DEPTH_TYPE* puxTimerTaskStackSize)
{
	*ppxTimerTaskTCBBuffer	 = &TimerTaskTCB;
	*ppxTimerTaskStackBuffer = TimerTaskStack;
	*puxTimerTaskStackSize	 = STATIC_TIMER_STACK_SIZE;
}

/* extern "C" void img_file_stream_out(void* buf, uint32_t len)
{
	UINT    nw  = 0;
	FRESULT res = f_write(&img, buf, (UINT) len, &nw);
	if (res != FR_OK)
	{
		printf("f_write error\r\n");
		f_close(&img);
	}
}

extern "C" void img_file_stream_close(void* left_buf, uint32_t left_len)
{
	UINT nw = 0;
	if (left_len)
	{
		FRESULT res = f_write(&img, left_buf, (UINT) left_len, &nw);
		if (res != FR_OK)
		{
			printf("f_write error\r\n");
		}
	}
	f_close(&img);
} */

extern "C" void save_jpgs(void** pbuf)
{
	if (sizeof(jpg_buf) - recv_dcmi_len >= DCMI_DMA_BUF_SIZE) {
		SCB_InvalidateDCache_by_Addr(*pbuf, DCMI_DMA_BUF_SIZE);
		memcpy(&jpg_buf[recv_dcmi_len], *pbuf, DCMI_DMA_BUF_SIZE);
		recv_dcmi_len += DCMI_DMA_BUF_SIZE;
	} else {
		printf("jpg_buf not avaliable\r\n");
	}
}

extern "C" void frame_cplt(void** pbuf, uint32_t len)
{
	led_toggle(LED0);

	SCB_InvalidateDCache_by_Addr(*pbuf, DCMI_DMA_BUF_SIZE);
	memcpy(&jpg_buf[recv_dcmi_len], *pbuf, len);
	recv_dcmi_len += len;

	img_saved = 1;
}