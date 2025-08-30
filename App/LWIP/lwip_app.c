#include "lwip_app.h"
#include "FreeRTOS.h"
#include "dcmi.h"
#include "ethernetif.h"
#include "lwip/dhcp.h"
#include "lwip/init.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "lwip/tcpip.h"
#include "lwip/timeouts.h"
#include "main.h"
#include "netif/ethernet.h"
#include "task.h"
#include <string.h>

#define TCP_TX_POOL_SIZE 16
#define DCMI_DMA_TRANS_SIZE DCMI_DMA_BUF_SIZE

/*Static SERVER IP ADDRESS: SERVER_IP_ADDR0.SERVER_IP_ADDR1.SERVER_IP_ADDR2.SERVER_IP_ADDR3 */
#define SERVER_IP_ADDR0 ((uint8_t) 192U)
#define SERVER_IP_ADDR1 ((uint8_t) 168U)
#define SERVER_IP_ADDR2 ((uint8_t) 1U)
#define SERVER_IP_ADDR3 ((uint8_t) 104U)

/* Server port */
#define SERVER_PORT (12345)

/*Static IP ADDRESS: IP_ADDR0.IP_ADDR1.IP_ADDR2.IP_ADDR3 */
#define IP_ADDR0 ((uint8_t) 192U)
#define IP_ADDR1 ((uint8_t) 168U)
#define IP_ADDR2 ((uint8_t) 1U)
#define IP_ADDR3 ((uint8_t) 104U)

/*NETMASK*/
#define NETMASK_ADDR0 ((uint8_t) 255U)
#define NETMASK_ADDR1 ((uint8_t) 255U)
#define NETMASK_ADDR2 ((uint8_t) 255U)
#define NETMASK_ADDR3 ((uint8_t) 0U)

/*Gateway Address*/
#define GW_ADDR0 ((uint8_t) 192U)
#define GW_ADDR1 ((uint8_t) 168U)
#define GW_ADDR2 ((uint8_t) 31U)
#define GW_ADDR3 ((uint8_t) 1U)

/* Variables Initialization */
TaskHandle_t DhcpTaskID;
TaskHandle_t EthLinkTaskID;
struct netif gnetif;
ip4_addr_t   ipaddr;
ip4_addr_t   netmask;
ip4_addr_t   gw;
ip_addr_t    server_ip;
u16_t        server_port = SERVER_PORT;
uint32_t     DHCP_state  = DHCP_OFF;

/* Static Functions Declares */
void  ethernet_link_status_callback(struct netif* netif);
void  udp_receive_callback(void* arg, struct udp_pcb* pcb, struct pbuf* p, const ip_addr_t* addr, u16_t port);
void  netif_status_callback(struct netif* netif);
void  udp_example();
void  tcp_dcmi_trans_start();
void  pbuf_custom_free(struct pbuf* p);
err_t tcp_connected_callback(void* arg, struct tcp_pcb* tpcb, err_t err);
void  tcp_client_err(void* arg, err_t err);
err_t tcp_client_sent(void* arg, struct tcp_pcb* tpcb, u16_t len);
void  dhcp_task(void* argv);
void  eth_link_task(void* argv);

/* LWIP Main */
void lwip_start()
{
    /* Initialize the LwIP stack without RTOS */
    // lwip_init();
    tcpip_init(NULL, NULL);

#if LWIP_DHCP
    /* IP addresses initialization with DHCP (IPv4) */
    ipaddr.addr  = 0;
    netmask.addr = 0;
    gw.addr      = 0;
#else
    IP_ADDR4(&ipaddr, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
    IP_ADDR4(&netmask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2, NETMASK_ADDR3);
    IP_ADDR4(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
#endif
    /* add the network interface (IPv4/IPv6) without RTOS */
    netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, &ethernetif_init, &tcpip_input);

    /* Registers the default network interface */
    netif_set_default(&gnetif);

    /* We must always bring the network interface up connection or not... */
    netif_set_up(&gnetif);

    ethernet_link_status_callback(&gnetif);

    /* Set the link callback function, this function is called on change of link status*/
    netif_set_link_callback(&gnetif, ethernet_link_status_callback);
    netif_set_status_callback(&gnetif, netif_status_callback);

    /* DHCP Thread */
    xTaskCreate(dhcp_task, "DHCP", 256, &gnetif, 3, &DhcpTaskID);

    /* Netif link Thread */
    xTaskCreate(eth_link_task, "ETH Link", 256, &gnetif, 3, &EthLinkTaskID);
}

/* void lwip_loop()
{
    ethernetif_input(&gnetif);
    sys_check_timeouts();
    if (HAL_GetTick() - EthernetLinkTimer >= 100)
    {
        EthernetLinkTimer = HAL_GetTick();
        ethernet_link_check_state(&gnetif);
    }
} */

/* void udp_example()
{
    struct udp_pcb* pcb;
    ip_addr_t       server_ip;
    const char*     msg         = "Hello from lwIP!";
    u16_t           server_port = 12345;

    // 创建 UDP PCB
    pcb = udp_new();
    if (pcb == NULL)
    {
        printf("UDP PCB creation failed\n");
        return;
    }

    // 设置接收回调
    udp_recv(pcb, udp_receive_callback, NULL);

    // 配置服务器（电脑）IP
    ip4addr_aton("192.168.31.124", &server_ip);

    struct TxBuff* my_mem = mem_malloc(sizeof(struct TxBuff));
    printf("custom alloc 0x%lX\r\n", (uint32_t) my_mem);
    my_mem->cpbuf.custom_free_function = pbuf_custom_free;

    // 分配为本地引用pbuf，且UDP数据只能从返回的pbuf操作
    struct pbuf* my_pbuf =
        pbuf_alloced_custom(PBUF_TRANSPORT, 0, PBUF_REF, &my_mem->cpbuf, my_mem->data, sizeof(my_mem->data));
    // pbuf填充数据
    strcpy(my_pbuf->payload, msg);
    my_pbuf->len     = strlen(msg);
    my_pbuf->tot_len = my_pbuf->len;

    // 发送数据
    udp_sendto(pcb, my_pbuf, &server_ip, server_port);

    pbuf_free(my_pbuf);
} */

void ethernet_link_status_callback(struct netif* netif)
{
    if (netif_is_link_up(netif))
    {
        DHCP_state = DHCP_START;
        printf("ethernet is up\r\n");
    }
    else /* netif is down */
    {
        DHCP_state = DHCP_LINK_DOWN;
        printf("ethernet is down\r\n");
    }
}

void netif_status_callback(struct netif* netif)
{
    uint8_t ips[16]   = {0};
    uint8_t masks[16] = {0};
    uint8_t gws[16]   = {0};
    if (netif_is_up(netif))
    {
        printf("NetWork:\r\n\tip4: %s\r\n\tmask: %s\r\n\tgw4: %s\r\n",
               ip4addr_ntoa_r(&gnetif.ip_addr, ips, sizeof(ips)), ip4addr_ntoa_r(&gnetif.netmask, masks, sizeof(masks)),
               ip4addr_ntoa_r(&gnetif.gw, gws, sizeof(gws)));
    }
    else
    {
        printf("NetWork down\r\n");
    }
}

/* void udp_receive_callback(void* arg, struct udp_pcb* pcb, struct pbuf* p, const ip_addr_t* addr, u16_t port)
{
    static char buf[16];
    char*       data = (char*) p->payload;
    printf("[UDP] @%s:%d ==> %d bytes\r\n%s\r\n", ip4addr_ntoa_r(addr, buf, sizeof(buf)), port, p->tot_len, data);

    // 回复数据（可选）
    struct pbuf* p_reply = pbuf_alloc(PBUF_TRANSPORT, 16, PBUF_RAM);
    strcpy((char*) p_reply->payload, "Hello from lwIP!");
    udp_sendto(pcb, p_reply, addr, port);
    pbuf_free(p_reply);

    // 释放接收缓冲区
    pbuf_free(p);
} */

/* err_t tcp_connected_callback(void* arg, struct tcp_pcb* tpcb, err_t err)
{
    if (err != ERR_OK)
    {
        printf("connect failed.\r\n");
        return err;
    }
    printf("TCP connect ok!\r\n");
    tcp_err(tpcb, tcp_client_err);
    tcp_sent(tpcb, tcp_client_sent);
    tcp_connected = 1;
    return ERR_OK;
} */

/* err_t tcp_client_sent(void* arg, struct tcp_pcb* tpcb, u16_t len)
{
    //  记录队头成功发送的长度
    pBufs2FreeQueue[head]->sendlen += len;
    if (pBufs2FreeQueue[head]->sendlen == pBufs2FreeQueue[head]->totlen)
    {
        pBufs2FreeQueue[head]->sendlen = 0;
        if (!pBufs2FreeQueue[head]->hold)
        {
            // 释放该缓存区
            LWIP_MEMPOOL_FREE(TCP_TX, pBufs2FreeQueue[head]);
            // 移除队头
            pBufs2FreeQueue[head] = NULL;
            head++;
            head %= TCP_TX_POOL_SIZE;
        }
    }
    else if (pBufs2FreeQueue[head]->sendlen > pBufs2FreeQueue[head]->totlen)
    {
        printf("TCP buffer error.\r\n");
    }

    return ERR_OK;
} */

/* void tcp_client_err(void* arg, err_t err)
{
    printf("TCP client error: %d\n", err);
    client_pcb = NULL;
} */

/* void pbuf_custom_free(struct pbuf* p)
{
    LWIP_MEMPOOL_FREE(DCMI_DMA, p);
} */

/* __WEAK void udp_change_buffer(void** buf)
{
    static struct pbuf* last_pbuf = NULL;
    // 发送数据
    if (*buf != NULL && last_pbuf != NULL)
    {
        err_t err = udp_send(client_pcb, last_pbuf);
        if (err != ERR_OK)
        {
            printf("udp_send err %u\r\n", err);
        }
        // 由 是否能分配新的决定
        // pbuf_free(p);
    }

    // 分配新的DCMI DMA缓存区
    struct pbuf_custom* pc = LWIP_MEMPOOL_ALLOC(DCMI_DMA);
    if (pc == NULL)
    {
        // 不pbuf_free(p), 保留对原来的 last_pbuf -> *buf 的控制
        printf("mem pool error\r\n");
        return;
    }
    else
    {
        // 顺利分配缓存区，释放上一个
        if (*buf != NULL && last_pbuf != NULL)
        {
            pbuf_free(last_pbuf);
        }

        pc->custom_free_function = pbuf_custom_free;
        struct pbuf* pbuf_new    = pbuf_alloced_custom(PBUF_TRANSPORT, 0, PBUF_REF, pc, ((struct TxBuff*) pc)->data,
                                                       sizeof(((struct TxBuff*) pc)->data));
        last_pbuf                = (void*) pbuf_new;
        *buf                     = (void*) pbuf_new->payload;
        pbuf_new->len            = DCMI_DMA_TRANS_SIZE;
        pbuf_new->tot_len        = pbuf_new->len;
    }
} */

/* void tcp_chang_buffer(void** pbuf)
{
    if (*pbuf != NULL)
    {
        err_t err = tcp_write(client_pcb, *pbuf, DCMI_DMA_TRANS_SIZE, 0);
        if (err == ERR_OK)
        {
            // 把该数据包挂载到释放队列里，与LWIP队列同步
            struct TcpTx* old_pbuf = (struct TcpTx*) (*pbuf - offsetof(struct TcpTx, data));
            pBufs2FreeQueue[tail]  = old_pbuf;
            tail++;
            tail %= TCP_TX_POOL_SIZE;

            // 分配新的内存给外部
            struct TcpTx* new_buf = LWIP_MEMPOOL_ALLOC(TCP_TX);
            if (new_buf != NULL)
            {
                new_buf->hold    = 1;
                new_buf->totlen  = DCMI_DMA_TRANS_SIZE;
                new_buf->sendlen = 0;
                *pbuf            = new_buf->data;

                // 解除old buf的数据保持
                old_pbuf->hold = 0;
            }
            else
            {
                // 分配失败，保持旧数据包
                printf("mem  pool not enough.\r\n");
            }
        }
        else
        {
            // printf("tcp_write error:%d\r\n", err);
            // 发送失败不进行数据包分配，也不挂载到释放队列
            return;
        }
    }
    else
    {
        // 一般是初始化外部缓存，给外部数据包准备
        struct TcpTx* new_buf = LWIP_MEMPOOL_ALLOC(TCP_TX);
        if (new_buf != NULL)
        {
            new_buf->hold    = 1;
            new_buf->totlen  = DCMI_DMA_TRANS_SIZE;
            new_buf->sendlen = 0;
            *pbuf            = new_buf->data;
        }
        else
        {
            printf("mem  pool not enough.\r\n");
        }
    }
} */

void dhcp_task(void* argv)
{
    uint8_t       iptxt[20];
    struct netif* netif = (struct netif*) argv;
    struct dhcp*  dhcp;
    for (;;)
    {
        switch (DHCP_state)
        {
            case DHCP_START:
                netifapi_dhcp_start(netif);
                printf("  State: Looking for DHCP server ...\r\n");
                DHCP_state = DHCP_WAIT_ADDRESS;
                break;

            case DHCP_WAIT_ADDRESS:
                if (dhcp_supplied_address(netif))
                {
                    DHCP_state = DHCP_ADDRESS_ASSIGNED;

                    printf("IP address assigned by a DHCP server: %s\r\n",
                           ip4addr_ntoa_r(netif_ip4_addr(netif), iptxt, sizeof(iptxt)));
                }
                else
                {
                    dhcp = (struct dhcp*) netif_get_client_data(netif, LWIP_NETIF_CLIENT_DATA_INDEX_DHCP);

                    /* DHCP timeout */
                    if (dhcp->tries > 5)
                    {
                        DHCP_state = DHCP_TIMEOUT;
                        /* Static address used */
                        IP_ADDR4(&ipaddr, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
                        IP_ADDR4(&netmask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2, NETMASK_ADDR3);
                        IP_ADDR4(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
                        netifapi_netif_set_addr(netif, &ipaddr, &netmask, &gw);

                        printf("DHCP process timeout, static ip is %s\r\n",
                               ip4addr_ntoa_r(netif_ip4_addr(netif), iptxt, sizeof(iptxt)));
                    }
                }
                break;

            case DHCP_LINK_DOWN:
                DHCP_state = DHCP_OFF;
                printf("DHCP Link down\r\n");
                break;

            default:
                break;
        }
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

void eth_link_task(void* argv)
{
    struct netif* netif = (struct netif*) argv;
    for (;;)
    {
        ethernet_link_check_state(netif);
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}