/********************************** (C) COPYRIGHT *******************************
* File Name          : rndish.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Remote NDIS host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef RNDISH_H
#define RNDISH_H

/* @include */
#include "usb_define.h"
#include "class/wireless/rndis.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct rndish_handle rndish_handle_t;

/* @function pointer */
typedef void (*rndish_connect_change_cb)(rndish_handle_t *rndis, bool connected);
typedef void (*rndish_read_cb)(rndish_handle_t *rndis, const void *buf, size_t len);
typedef void (*rndish_write_cb)(rndish_handle_t *rndis, const void *buf, size_t len);

/* @function declarations */

/**
 * @brief Handle the USB RNDIS host driver tasks
 * 
 */
void rndish_drv_task(void);

/**
 * @brief Open the USB RNDIS host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool rndish_drv_open(usbh_handle_t *h);

/**
 * @brief Close the USB RNDIS host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool rndish_drv_close(usbh_handle_t *h);

/**
 * @brief Get the number of RNDIS host driver instances
 * 
 * @return The number of USB RNDIS host driver instances
 */
size_t rndish_get_count(void);

/**
 * @brief Get the RNDIS host driver handle by index
 * 
 * @param index The index of the RNDIS host driver instance
 * 
 * @return RNDIS instance handle, or NULL if the index is invalid
 */
rndish_handle_t *rndish_get_handle(size_t index);

/**
 * @brief Get the MAC address of the RNDIS host driver instance
 * 
 * @param rndis RNDIS instance handle
 * 
 * @return Pointer to the MAC address
 */
const uint8_t *rndish_get_mac_addr(rndish_handle_t *rndis);

/**
 * @brief Check if the RNDIS host driver instance is connected
 * 
 * @param rndis RNDIS instance handle
 * 
 * @return true if the instance is connected
 */
bool rndish_is_connected(rndish_handle_t *rndis);

/**
 * @brief Get the connection speed of the RNDIS host driver instance
 * 
 * @param rndis RNDIS instance handle
 * 
 * @return Connection speed of the RNDIS host driver instance
 */
uint32_t rndish_get_speed(rndish_handle_t *rndis);

/**
 * @brief Get the maximum total size of the RNDIS host driver instance
 * 
 * @param rndis RNDIS instance handle
 * 
 * @return Maximum total size of the RNDIS host driver instance
 */
uint32_t rndish_get_maximum_total_size(rndish_handle_t *rndis);

/**
 * @brief Register a callback for connection status changes of the RNDIS host driver instance
 * 
 * @param rndis RNDIS instance handle
 * @param cb Callback function to be called on connection status change
 * 
 * @return Operation result
 */
bool rndish_register_connect_change_cb(rndish_handle_t *rndis, rndish_connect_change_cb cb);

/**
 * @brief Read data from the RNDIS host driver instance
 * 
 * @param rndis RNDIS instance handle
 * @param buf The buffer to store the read data
 * @param len The length of the data to read
 * @param timeout The timeout for the read operation in milliseconds
 * @param cb The callback function to be called when the read operation is complete
 * 
 * @return Operation result
 */
bool rndish_read(rndish_handle_t *rndis, void *buf, size_t len, uint32_t timeout, rndish_read_cb cb);

/**
 * @brief Write data to the RNDIS host driver instance
 * 
 * @param rndis RNDIS instance handle
 * @param buf The buffer containing the data to write
 * @param len The length of the data to write
 * @param timeout The timeout for the write operation in milliseconds
 * @param cb The callback function to be called when the write operation is complete
 * 
 * @return Operation result
 */
bool rndish_write(rndish_handle_t *rndis, const void *buf, size_t len, uint32_t timeout, rndish_write_cb cb);

#ifdef __cplusplus
}
#endif

#endif // RNDISH_H
