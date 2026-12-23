/********************************** (C) COPYRIGHT *******************************
* File Name          : ethernet.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Ethernet driver board support package
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @include */
#include <stdint.h>
#include <string.h>

#include "ch32v4x7.h"
#include "ethernet.h"
#include "eth_driver.h"

void ethernet_init(const uint8_t *mac_addr)
{
    ETH_Init((uint8_t *)mac_addr);
}

void ethernet_deinit(void)
{
    ETH_DeInit();
    NVIC_DisableIRQ(ETH_IRQn);
}

void ethernet_task(void)
{
    void WCHNET_QueryPhySta(void);
    WCHNET_QueryPhySta();
}

bool ethernet_is_connected(void)
{
    extern volatile uint8_t LinkSta;
    return LinkSta ? true : false;
}

uint32_t ethernet_get_link_speed(void)
{
    return 100000000;
}

size_t ethernet_read(uint8_t *buf, size_t len)
{
    size_t size = 0;
    extern ETH_DMADESCTypeDef *pDMARxSet;

    if ((pDMARxSet->Status & ETH_DMARxDesc_OWN) == 0)
    {
        if (!(pDMARxSet->Status & ETH_DMARxDesc_ES) && (pDMARxSet->Status & ETH_DMARxDesc_LS) &&
            (pDMARxSet->Status & ETH_DMARxDesc_FS))
        {
            /* Get the Frame Length of the received packet: substruct 4 bytes of the CRC */
            size = ((pDMARxSet->Status & ETH_DMARxDesc_FL) >> 16) - 4;
            size = size > len ? len : size;
            memcpy(buf, (void *)pDMARxSet->Buffer1Addr, size);
        }

        pDMARxSet->Status = ETH_DMARxDesc_OWN;
        pDMARxSet = (ETH_DMADESCTypeDef *)pDMARxSet->Buffer2NextDescAddr;
    }

    return size;
}

bool ethernet_write(const uint8_t *buf, size_t len)
{
    return MACRAW_Tx((uint8_t *)buf, len) == ETH_SUCCESS;
}

__attribute__((interrupt("WCH-Interrupt-fast"))) void ETH_IRQHandler(void)
{
    WCHNET_ETHIsr();
}
