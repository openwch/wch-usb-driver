/********************************** (C) COPYRIGHT *******************************
* File Name          : hidh.h
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB HID host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef HIDH_H
#define HIDH_H

/* @include */
#include "usb_define.h"
#include "class/hid/hid.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct hidh_handle hidh_handle_t;

/* @function pointer */
typedef void (*hidh_get_report_cb)(hidh_handle_t *hid, bool rst, void *buf, size_t len);
typedef void (*hidh_set_report_cb)(hidh_handle_t *hid, bool rst, void *buf, size_t len);

/* @function declarations */

/**
 * @brief Handle the USB HID host driver tasks
 * 
 */
void hidh_drv_task(void);

/**
 * @brief Open the USB HID host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool hidh_drv_open(usbh_handle_t *h);

/**
 * @brief Close the USB HID host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool hidh_drv_close(usbh_handle_t *h);

/**
 * @brief Get the number of USB HID host driver instances
 * 
 * @return The number of USB HID host driver instances
 */
size_t hidh_get_count(void);

/**
 * @brief Get the USB HID host driver handle by index
 * 
 * @param index The index of the USB HID host driver instance
 * 
 * @return HID instance handle, or NULL if the index is invalid
 */
hidh_handle_t *hidh_get_handle(size_t index);

/**
 * @brief Get the report descriptor of the USB HID host driver instance
 * 
 * @param hid HID instance handle
 * @param len Pointer to store the length of the report descriptor
 * 
 * @return Pointer to the report descriptor, or NULL if not available
 */
const uint8_t *hidh_get_report_desc(hidh_handle_t *hid, size_t *len);

/**
 * @brief Get a report from the USB HID host driver instance
 * 
 * @param hid HID instance handle
 * @param report_id Report ID
 * @param buf Buffer to store the report data
 * @param len Length of the report data
 * @param timeout Timeout for the operation in milliseconds
 * @param cb Callback function to be called when the operation is complete
 * 
 * @return Operation result
 */
bool hidh_get_report(hidh_handle_t *hid, uint8_t report_id, void *buf, size_t len, uint32_t timeout,
                     hidh_get_report_cb cb);

/**
 * @brief Set a report for the USB HID host driver instance
 * 
 * @param hid HID instance handle
 * @param report_id Report ID
 * @param buf Buffer containing the report data
 * @param len Length of the report data
 * @param timeout Timeout for the operation in milliseconds
 * @param cb Callback function to be called when the operation is complete
 * 
 * @return Operation result
 */
bool hidh_set_report(hidh_handle_t *hid, uint8_t report_id, const void *buf, size_t len, uint32_t timeout,
                     hidh_set_report_cb cb);

#ifdef __cplusplus
}
#endif

#endif // HIDH_H
