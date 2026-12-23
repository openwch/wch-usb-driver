/********************************** (C) COPYRIGHT *******************************
* File Name          : hubh.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB hub host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef HUBH_H
#define HUBH_H

/* @include */
#include "usb_define.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @function declarations */

/**
 * @brief USB hub host class driver task function
 * 
 */
void hubh_drv_task(void);

/**
 * @brief Open the USB hub host class driver
 * 
 * @param h USB host driver handle
 * 
 * @return Operation result
 */
bool hubh_drv_open(usbh_handle_t *h);

/**
 * @brief Close the USB hub host class driver
 * 
 * @param h USB host driver handle
 * 
 * @return Operation result
 */
bool hubh_drv_close(usbh_handle_t *h);

#ifdef __cplusplus
}
#endif

#endif // HUBH_H
