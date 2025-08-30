#ifndef __LWIP_APP_H_
#define __LWIP_APP_H_
#include "stm32h750xx.h"

/* DHCP process states */
#define DHCP_OFF                   (uint8_t) 0
#define DHCP_START                 (uint8_t) 1
#define DHCP_WAIT_ADDRESS          (uint8_t) 2
#define DHCP_ADDRESS_ASSIGNED      (uint8_t) 3
#define DHCP_TIMEOUT               (uint8_t) 4
#define DHCP_LINK_DOWN             (uint8_t) 5

extern struct netif gnetif;

#ifdef __cplusplus
extern "C"
{
#endif

void lwip_start();
void lwip_loop();
void tcp_chang_buffer(void** pbuf);

#ifdef __cplusplus
}
#endif

#endif