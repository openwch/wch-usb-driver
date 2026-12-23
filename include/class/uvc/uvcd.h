/********************************** (C) COPYRIGHT *******************************
* File Name          : uvcd.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB UVC device class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef UVCD_H
#define UVCD_H

/* @include */
#include "usb_define.h"
#include "class/uvc/uvc.h"
#include "device/usbd_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @struct */

/**
 * @brief USB UVC device class driver handle structure
 * 
 */
typedef struct uvcd_handle
{
    /* USB device handle associated with this UVC device (must) */
    usbd_handle_t *usbd_handle;

    /* Control interface number for the UVC device (must) */
    uint8_t ctrl_itf_num;

    /* Temporary parameter block for UVC device operations (optional) */
    __attribute__((aligned(4))) uint8_t temp_buf[64];

    /* Callback functions for the UVC device (optional) */
    void (*set_itf_cb)(struct uvcd_handle *uvcd, uint8_t itf_num, uint8_t alt_setting);
    void (*get_itf_cb)(struct uvcd_handle *uvcd, uint8_t itf_num, uint8_t *alt_setting);
    void (*set_cur_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void *buf, size_t len);
    void (*set_cur_all)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void *buf, size_t len);
    void (*get_cur_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_min_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_max_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_res_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_len_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_info_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_def_cb)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_cur_all)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_min_all)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_max_all)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_res_all)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*get_def_all)(struct uvcd_handle *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len);
    void (*read_comp_cb)(struct uvcd_handle *uvcd, usb_endp_t endp, void *buf, size_t len);
    void (*write_comp_cb)(struct uvcd_handle *uvcd, usb_endp_t endp, const void *buf, size_t len);
} uvcd_handle_t;

/* @function declarations */

/**
 * @brief Open the USB UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * 
 * @return Operation result
 */
bool uvcd_drv_open(uvcd_handle_t *uvcd);

/**
 * @brief Append a UVC stream interface to the UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * @param itf_num Interface number of the UVC stream to append
 * 
 * @return Operation result
 */
bool uvcd_drv_stream_interface_append(uvcd_handle_t *uvcd, uint8_t itf_num);

/**
 * @brief Append a UVC stream endpoint to the UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * @param desc Descriptor of the UVC stream endpoint to open
 * 
 * @return Operation result
 */
bool uvcd_drv_stream_endpoint_append(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc);

/**
 * @brief Open a UVC stream endpoint for the UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * @param desc Descriptor of the UVC stream endpoint to open
 * 
 * @return Operation result
 */
bool uvcd_drv_open_stream_endpoint(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc);

/**
 * @brief Close a UVC stream endpoint for the UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * @param desc Descriptor of the UVC stream endpoint to close
 * 
 * @return Operation result
 */
bool uvcd_drv_close_stream_endpoint(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc);

/**
 * @brief Read data from the USB UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * @param desc Descriptor of the UVC stream endpoint to read from
 * @param buf Buffer to store the read data
 * @param len Length of the data to read
 * 
 * @return Operation result
 */
bool uvcd_drv_read(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc, void *buf, size_t len);

/**
 * @brief Write data to the USB UVC device class driver instance
 * 
 * @param uvcd UVC device class driver instance handle
 * @param desc Descriptor of the UVC stream endpoint to write to
 * @param buf Buffer containing the data to write
 * @param len Length of the data to write
 * 
 * @return Operation result
 */
bool uvcd_drv_write(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc, const void *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif // UVCD_H
