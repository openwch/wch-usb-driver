/********************************** (C) COPYRIGHT *******************************
* File Name          : ch372d.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB CH372 device vendor driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef CH372D_H
#define CH372D_H

/* @include */
#include "usb_define.h"
#include "vendor/wch/ch372/ch372.h"
#include "device/usbd_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct ch372d_handle ch372d_handle_t;

/* @struct */

/**
 * @brief USB CH372 device vendor driver handle structure
 * 
 */
typedef struct ch372d_handle
{
    /* USB device handle associated with this CH372 device (must) */
    usbd_handle_t *usbd_handle;

    /* Control interface number for the CH372 device (must) */
    uint8_t itf_num;

    /* Callback functions for the CH372 device (optional) */
    void (*read_comp_cb)(ch372d_handle_t *ch372d, usb_endp_t endp, void *buf, size_t len);
    void (*write_comp_cb)(ch372d_handle_t *ch372d, usb_endp_t endp, const void *buf, size_t len);
} ch372d_handle_t;

/* @function declarations */

/**
 * @brief Open the USB CH372 device vendor driver instance
 * 
 * @param ch372d CH372 device vendor driver instance handle
 * 
 * @return Operation result
 */
bool ch372d_drv_open(ch372d_handle_t *ch372d);

/**
 * @brief Append a CH372 endpoint to the CH372 device vendor driver instance
 * 
 * @param ch372d CH372 device vendor driver instance handle
 * @param desc Descriptor of the CH372 endpoint to open
 * 
 * @return Operation result
 */
bool ch372d_drv_endp_append(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc);

/**
 * @brief Read data from the USB CH372 device vendor driver instance
 * 
 * @param ch372d CH372 device vendor driver instance handle
 * @param desc Descriptor of the CH372 endpoint to read from
 * @param buf Buffer to store the read data
 * @param len Length of the data to read
 * 
 * @return Operation result
 */
bool ch372d_drv_read(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc, void *buf, size_t len);

/**
 * @brief Write data to the USB CH372 device vendor driver instance
 * 
 * @param ch372d CH372 device vendor driver instance handle
 * @param desc Descriptor of the CH372 endpoint to write to
 * @param buf Buffer containing the data to write
 * @param len Length of the data to write
 * 
 * @return Operation result
 */
bool ch372d_drv_write(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc, const void *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif // CH372D_H
