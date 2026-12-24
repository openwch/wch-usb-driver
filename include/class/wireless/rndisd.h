/********************************** (C) COPYRIGHT *******************************
* File Name          : rndisd.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Remote NDIS device class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef RNDISD_H
#define RNDISD_H

/* @include */
#include "usb_define.h"
#include "class/wireless/rndis.h"
#include "device/usbd_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#define RNDISD_DATA_BUF_SIZE 1580

/* @typedef */
typedef struct rndisd_handle rndisd_handle_t;

/* @struct */

/**
 * @brief USB RNDIS device class driver handle structure
 * 
 */
typedef struct rndisd_handle
{
    /* USB device handle associated with this RNDIS device (must) */
    usbd_handle_t *usbd_handle;

    /* Control and data interface number for the RNDIS device (must) */
    uint8_t ctrl_itf_num;
    uint8_t data_itf_num;

    /* Endpoint descriptors for the RNDIS device (must) */
    const usb_desc_endpoint_t *notify_ep;
    const usb_desc_endpoint_t *in_ep;
    const usb_desc_endpoint_t *out_ep;

    /* Receive buffer size (must) */
    uint8_t mac_addr[6];

    /* Vendor description (optional) */
    char vendor_description[16];

    /* Callback functions for the RNDIS device (optional) */
    bool (*eth_init_cb)(rndisd_handle_t *rndisd);
    bool (*eth_deinit_cb)(rndisd_handle_t *rndisd);
    bool (*eth_is_connected)(rndisd_handle_t *rndisd);
    uint32_t (*eth_get_link_speed)(rndisd_handle_t *rndisd);
    void (*read_comp_cb)(rndisd_handle_t *rndisd, void *buf, size_t len);
    void (*write_comp_cb)(rndisd_handle_t *rndisd, const void *buf, size_t len);

    /* Run-time context (ignore) */
    bool comm_busy;
    uint32_t tx_ok;
    uint32_t tx_err;
    uint32_t rx_ok;
    uint32_t rx_err;
    uint32_t packet_filter;
    __attribute__((aligned(4))) uint8_t message_buf[256];
    __attribute__((aligned(4))) uint8_t complete_buf[256];
} rndisd_handle_t;

/* @function declarations */

/**
 * @brief Open the USB RNDIS device class driver instance
 * 
 * @param rndisd RNDIS device class driver instance handle
 * 
 * @return Operation result
 */
bool rndisd_drv_open(rndisd_handle_t *rndisd);

/**
 * @brief Notify the RNDIS device class driver instance of a connection status change
 * 
 * @param rndisd RNDIS device class driver instance handle
 * @param is_connected Connection status
 * 
 * @return Operation result
 */
bool rndisd_drv_connection_changed(rndisd_handle_t *rndisd, bool is_connected);

/**
 * @brief Read data from the USB RNDIS device class driver instance
 * 
 * @param rndisd RNDIS device class driver instance handle
 * @param buf The buffer to store the read data
 * @param len The length of the data to read
 * 
 * @return Operation result
 */
bool rndisd_drv_read(rndisd_handle_t *rndisd, void *buf, size_t len);

/**
 * @brief Write data to the USB RNDIS device class driver instance
 * 
 * @param rndisd RNDIS device class driver instance handle
 * @param buf The buffer containing the data to write
 * @param len The length of the data to write
 * 
 * @return Operation result
 */
bool rndisd_drv_write(rndisd_handle_t *rndisd, const void *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif // RNDISD_H
