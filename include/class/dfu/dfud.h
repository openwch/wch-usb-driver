/********************************** (C) COPYRIGHT *******************************
* File Name          : dfud.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB DFU device class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef DFUD_H
#define DFUD_H

/* @include */
#include "usb_define.h"
#include "class/dfu/dfu.h"
#include "device/usbd_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct dfud_handle dfud_handle_t;

/* @struct */

/**
 * @brief USB DFU device class driver handle structure
 * 
 */
typedef struct dfud_handle
{
    /* USB device handle associated with this DFU device (must) */
    usbd_handle_t *usbd_handle;

    /* Interface number for the DFU device (must) */
    uint8_t itf_num;

    /* Flag indicating whether the device is in DFU mode (must) */
    bool is_dfu_mode;

    /* Storage sector information (must) */
    void *sector_buf;
    uint32_t sector_size;

    /* Poll timeout value for the DFU device (optional) */
    uint32_t poll_timeout;

    /* Callback functions for the DFU device (optional) */
    void (*jump_dfu_cb)(dfud_handle_t *dfud, uint16_t timeout);
    void (*clear_error_cb)(dfud_handle_t *dfud);
    void (*reset_state_cb)(dfud_handle_t *dfud);
    uint16_t (*read_sector)(dfud_handle_t *dfud, uint16_t sector, uint16_t len);
    dfu_status_t (*write_sector)(dfud_handle_t *dfud, uint16_t sector, uint16_t len);
    dfu_status_t (*jump_app_cb)(dfud_handle_t *dfud);

    /* Run-time context (ignore) */
    uint8_t state;
    uint8_t status;
    __attribute__((aligned(4))) uint8_t temp_data[8];
} dfud_handle_t;

/* @function declarations */

/**
 * @brief Open the USB DFU device class driver instance
 * 
 * @param dfud DFU device class driver instance handle
 * 
 * @return Operation result
 */
bool dfud_drv_open(dfud_handle_t *dfud);

#ifdef __cplusplus
}
#endif

#endif // DFUD_H
