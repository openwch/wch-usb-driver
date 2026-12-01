/********************************** (C) COPYRIGHT *******************************
* File Name          : dfuh.h
* Author             : WCH
* Version            : V1.0.0
* Date               : 2026/10/20
* Description        : USB DFU host class driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef DFUH_H
#define DFUH_H

/* @include */
#include "usb_define.h"
#include "class/dfu/dfu.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct dfuh_handle dfuh_handle_t;

/* @function declarations */

/**
 * @brief Handle the USB DFU host driver tasks
 * 
 */
void dfuh_drv_task(void);

/**
 * @brief Open the USB DFU host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool dfuh_drv_open(usbh_handle_t *h);

/**
 * @brief Close the USB DFU host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool dfuh_drv_close(usbh_handle_t *h);

/**
 * @brief Get the number of USB DFU host driver instances
 * 
 * @return The number of USB DFU host driver instances
 */
size_t dfuh_get_count(void);

/**
 * @brief Get the USB DFU host driver handle by index
 * 
 * @param index The index of the USB DFU host driver instance
 * 
 * @return DFU instance handle, or NULL if the index is invalid
 */
dfuh_handle_t *dfuh_get_handle(size_t index);

/**
 * @brief Check if the USB DFU host driver instance is in DFU mode
 * 
 * @param dfu The USB DFU host driver instance handle
 * 
 * @return DFU mode status: true if in DFU mode, false otherwise
 */
bool dfuh_is_dfu_mode(dfuh_handle_t *dfu);

#ifdef __cplusplus
}
#endif

#endif // DFUH_H
