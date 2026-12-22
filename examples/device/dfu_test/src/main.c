/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Main program for DFU Test example
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/*
 * @Note
 * For detailed example program instructions, please refer to the driver 
 * documentation: https://openwch.github.io/wch-usb-driver/master/demo.html
 */

/* @include*/
#include <assert.h>
#include <string.h>

#include "board.h"
#include "flash.h"

#include "usb_driver.h"
#include "descriptor.h"

/* @define */
#ifndef USBD_INDEX
#define USBD_INDEX 0
#endif

#if USBD_INDEX >= USB_COUNT
#error "Not supported: USBD_INDEX exceeds USB_COUNT"
#endif

/* @global */
static bool is_dfu_mode = false;
static uint32_t program_length = 0;
static usbd_handle_t *usbd_handle;
static dfud_handle_t dfu_handle;
static __attribute__((aligned(4))) uint8_t flash_buf[FLASH_SECTOR_SIZE];

static const void *get_string_desc_cb(uint8_t index, size_t *len)
{
    static __attribute__((aligned(4))) uint8_t string_desc_buf[128];

    uint8_t char_len;
    uint16_t *char_ptr = (uint16_t *)&string_desc_buf[2];

    switch (index)
    {
    case 0:
    {
        char_len = 1;
        char_ptr[0] = 0x0409;
        break;
    }
    case 1:
    {
        const char *string = "wch.cn";
        char_len = strlen(string);
        for (uint8_t i = 0; i < char_len; i++)
        {
            char_ptr[i] = string[i];
        }
        break;
    }
    case 2:
    {
        const char *string = is_dfu_mode ? "DFU Example" : "DFU Runtime Example";
        char_len = strlen(string);
        for (uint8_t i = 0; i < char_len; i++)
        {
            char_ptr[i] = string[i];
        }
        break;
    }
    case 3:
    {
        static const char ascii_char[] = "0123456789ABCDEF";
        const uint8_t *mac_addr = board_get_mac_address();
        char_len = 12;
        for (uint8_t i = 0; i < 6; i++)
        {
            char_ptr[i * 2 + 0] = ascii_char[(mac_addr[i] >> 4) & 0x0F];
            char_ptr[i * 2 + 1] = ascii_char[(mac_addr[i] >> 0) & 0x0F];
        }
        break;
    }
    default:
    {
        *len = 0;
        return NULL;
    }
    }

    uint8_t desc_len = char_len * 2 + 2;
    *len = desc_len;
    string_desc_buf[0] = desc_len;
    string_desc_buf[1] = USB_DESC_STRING;
    return string_desc_buf;
}

static const void *get_stand_desc_cb(usbd_handle_t *h, uint8_t type, uint8_t index, usb_speed_t speed, size_t *len)
{
    static uint8_t other_speed_desc[CONFIG_DESC_SIZE];

    switch (type)
    {
    case USB_DESC_DEVICE:
        *len = sizeof(is_dfu_mode ? device_desc_dfu : device_desc_runtime);
        return (const void *)(is_dfu_mode ? &device_desc_dfu : &device_desc_runtime);

    case USB_DESC_CONFIGURATION:
        *len = CONFIG_DESC_SIZE;
        return is_dfu_mode ? (const void *)&config_desc_dfu : (const void *)&config_desc_runtime;

    case USB_DESC_STRING:
        return get_string_desc_cb(index, len);

    case USB_DESC_DEVICE_QUALIFIER:
        *len = sizeof(qua_desc);
        return (const void *)&qua_desc;

    case USB_DESC_OTHER_SPEED_CONFIG:
        memcpy(other_speed_desc, is_dfu_mode ? config_desc_dfu : config_desc_runtime, CONFIG_DESC_SIZE);
        other_speed_desc[1] = USB_DESC_OTHER_SPEED_CONFIG;
        *len = sizeof(other_speed_desc);
        return (const void *)other_speed_desc;
    }

    return NULL;
}

static void jump_dfu_cb(struct dfud_handle *dfud, uint16_t timeout)
{
    is_dfu_mode = true;
    usbd_drv_close(usbd_handle);
    board_delay_ms(timeout);
    usbd_drv_open(usbd_handle, USB_SPEED_HIGH, false, get_stand_desc_cb);
}

static uint16_t read_sector_cb(struct dfud_handle *dfud, uint16_t sector, uint16_t len)
{
    if (!flash_read(sector, flash_buf)) return 0;
    return (sector + 1) * FLASH_SECTOR_SIZE > program_length ? program_length % FLASH_SECTOR_SIZE : FLASH_SECTOR_SIZE;
}

static dfu_status_t write_sector_cb(struct dfud_handle *dfud, uint16_t sector, uint16_t len)
{
    if (!flash_erase(sector)) return DFU_STATUS_ERR_ERASE;
    if (!flash_write(sector, flash_buf)) return DFU_STATUS_ERR_WRITE;
    program_length = sector * FLASH_SECTOR_SIZE + len;
    return DFU_STATUS_OK;
}

static void enum_completed_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    /* Initialize DFU device handle */
    memset(&dfu_handle, 0, sizeof(dfu_handle));
    dfu_handle.usbd_handle = h;
    dfu_handle.itf_num = 0;
    dfu_handle.is_dfu_mode = is_dfu_mode;
    dfu_handle.sector_buf = flash_buf;
    dfu_handle.sector_size = sizeof(flash_buf);
    dfu_handle.poll_timeout = 500;
    dfu_handle.jump_dfu_cb = jump_dfu_cb;
    dfu_handle.read_sector = read_sector_cb;
    dfu_handle.write_sector = write_sector_cb;
    assert(dfud_drv_open(&dfu_handle));
}

int main(void)
{
    board_init();
    flash_init();

    usbd_handle = board_usb_init(USBD_INDEX, USB_MODE_DEVICE);
    assert(usbd_handle != NULL);

    assert(usbd_register_event_callback(usbd_handle, USBD_EVENT_ENUM_COMPLETED, enum_completed_event_cb));
    assert(usbd_drv_open(usbd_handle, USB_SPEED_HIGH, false, get_stand_desc_cb));

    while (1);

    return 0;
}
