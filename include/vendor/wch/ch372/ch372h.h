/********************************** (C) COPYRIGHT *******************************
* File Name          : ch372h.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB CH372 host vendor driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef CH372H_H
#define CH372H_H

/* @include */
#include "usb_define.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct ch372h_handle ch372h_handle_t;

/* @function pointer */
typedef void (*ch372h_xfer_cb)(ch372h_handle_t *ch372, bool rst, usb_endp_t endp, void *buf, size_t len);

/* @function declarations */

/**
 * @brief USB ch372 host vendor driver task function
 * 
 */
void ch372h_drv_task(void);

/**
 * @brief Open the USB ch372 host vendor driver
 * 
 * @param h USB host driver handle
 * 
 * @return Operation result
 */
bool ch372h_drv_open(usbh_handle_t *h);

/**
 * @brief Close the USB ch372 host vendor driver
 * 
 * @param h USB host driver handle
 * 
 * @return Operation result
 */
bool ch372h_drv_close(usbh_handle_t *h);

/**
 * @brief Get the number of USB CH372 host driver instances
 * 
 * @return The number of USB CH372 host driver instances
 */
size_t ch372h_get_count(void);

/**
 * @brief Get the USB CH372 host driver handle by index
 * 
 * @param index The index of the USB CH372 host driver instance
 * 
 * @return CH372 instance handle, or NULL if the index is invalid
 */
ch372h_handle_t *ch372h_get_handle(size_t index);

/**
 * @brief Get the endpoints of the USB CH372 host driver instance
 * 
 * @param ch372 CH372 instance handle
 * @param endps Array to store the endpoint addresses
 * @param max_endps Maximum number of endpoints to retrieve
 * 
 * @return The number of endpoints retrieved
 */
uint8_t ch372h_get_endps(ch372h_handle_t *ch372, usb_endp_t *endps, uint8_t max_endps);

/**
 * @brief Read data from the USB CH372 host driver instance
 * 
 * @param ch372 CH372 instance handle
 * @param endp The endpoint to read from
 * @param buf The buffer to store the read data
 * @param len The length of the data to read
 * @param timeout The timeout for the read operation in milliseconds
 * @param cb The callback function to be called when the read operation is complete
 * 
 * @return Operation result
 */
bool ch372h_read(ch372h_handle_t *ch372, usb_endp_t endp, void *buf, size_t len, uint32_t timeout, ch372h_xfer_cb cb);

/**
 * @brief Write data to the USB CH372 host driver instance
 * 
 * @param ch372 CH372 instance handle
 * @param endp The endpoint to write to
 * @param buf The buffer containing the data to write
 * @param len The length of the data to write
 * @param timeout The timeout for the write operation in milliseconds
 * @param cb The callback function to be called when the write operation is complete
 * 
 * @return Operation result
 */
bool ch372h_write(ch372h_handle_t *ch372, usb_endp_t endp, void *buf, size_t len, uint32_t timeout, ch372h_xfer_cb cb);

#ifdef __cplusplus
}
#endif

#endif // CH372H_H
