/********************************** (C) COPYRIGHT *******************************
* File Name          : dfuh.h
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB DFU host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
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

/* @function pointer */
typedef void (*dfuh_detach_cb)(dfuh_handle_t *dfu, bool rst);
typedef void (*dfuh_manifest_cb)(dfuh_handle_t *dfu, bool rst);
typedef void (*dfuh_write_cb)(dfuh_handle_t *dfu, bool rst, uint16_t len);
typedef void (*dfuh_read_cb)(dfuh_handle_t *dfu, bool rst, uint16_t len);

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

/**
 * @brief Get the sector size of the USB DFU host driver instance
 * 
 * @param dfu The USB DFU host driver instance handle
 * 
 * @return The sector size in bytes
 */
uint16_t dfuh_get_sector_size(dfuh_handle_t *dfu);

/**
 * @brief Detach the USB DFU host driver instance
 * 
 * @param dfu The USB DFU host driver instance handle
 * @param cb Callback function to be called after detach
 * 
 * @return Operation result
 */
bool dfuh_detach(dfuh_handle_t *dfu, dfuh_detach_cb cb);

/**
 * @brief Write to a sector of the USB DFU host driver instance
 * 
 * @param dfu The USB DFU host driver instance handle
 * @param sector The sector number to write
 * @param buf The buffer containing the data to write
 * @param len The length of the data to write
 * @param cb Callback function to be called after the write operation
 * 
 * @return Operation result
 */
bool dfuh_write(dfuh_handle_t *dfu, uint16_t sector, void *buf, uint16_t len, dfuh_write_cb cb);

/**
 * @brief Read from a sector of the USB DFU host driver instance
 * 
 * @param dfu The USB DFU host driver instance handle
 * @param sector The sector number to read
 * @param buf The buffer to store the read data
 * @param len The length of the data to read
 * @param cb Callback function to be called after the read operation
 * 
 * @return Operation result
 */
bool dfuh_read(dfuh_handle_t *dfu, uint16_t sector, void *buf, uint16_t len, dfuh_read_cb cb);

/**
 * @brief Manifest the USB DFU host driver instance
 * 
 * @param dfu The USB DFU host driver instance handle
 * @param cb Callback function to be called after the manifest operation
 * 
 * @return Operation result
 */
bool dfuh_manifest(dfuh_handle_t *dfu, dfuh_manifest_cb cb);

#ifdef __cplusplus
}
#endif

#endif // DFUH_H
