/********************************** (C) COPYRIGHT *******************************
* File Name          : ethernet.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Ethernet driver board support package
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef ETHERNET_H
#define ETHERNET_H

/* @include */
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* @function declarations */
void ethernet_init(const uint8_t *mac_addr);
void ethernet_deinit(void);
void ethernet_task(void);
bool ethernet_is_connected(void);
uint32_t ethernet_get_link_speed(void);
size_t ethernet_read(uint8_t *buf, size_t len);
bool ethernet_write(const uint8_t *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif // ETHERNET_H
