
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __BSP_SD_H_
#define __BSP_SD_H_

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ------------------------------------------------------------------*/
#include "board_config.h"
#include "main.h"

    int SdCard_Initialize(void);
	int SdCard_GetBlockSize(void);
	int SdCard_GetBlockCount(void);
    void SdCard_Test(void);
    void SdCard_Info_Print(void);
    int  SD_Detect(void);
    int  SdCard_ReadDisk(uint8_t* pBuff, uint32_t BlkAddr, uint32_t Count);
    int  SdCard_WriteDisk(uint8_t* pBuff, uint32_t BlkAddr, uint32_t Cnt);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_SD_H_ */
