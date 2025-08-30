#ifndef __BSP_ETHERNETIF_H_
#define __BSP_ETHERNETIF_H_
#include "main.h"
#include "lwip/netif.h"
#include "board_config.h"

extern ETH_HandleTypeDef heth;
extern ETH_TxPacketConfigTypeDef TxConfig;

#ifdef __cplusplus
extern "C" {
#endif

void ETH_IRQHandler(void);
void ethernet_link_check_state(struct netif* netif);
err_t ethernetif_init(struct netif* netif);

#ifdef __cplusplus
}
#endif

#endif // __BSP_ETHERNETIF_H_