/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Main program for CH372 example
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
static usbd_handle_t *usbd_handle;
static ch372d_handle_t ch372_handle;
static const usb_desc_endpoint_t *endps[6];
static __attribute__((aligned(4))) uint8_t xfer_bufs[3][1024];

static const void *get_string_desc_cb(uint8_t index, size_t *len)
{
    static __attribute__((aligned(4))) uint8_t string_desc_buf[128];

    uint8_t char_len;
    uint16_t *char_ptr = (uint16_t *)&string_desc_buf[2];

    if (index == 0)
    {
        char_len = 1;
        char_ptr[0] = 0x0409;
    }
    else if (index == 3)
    {
        static const char ascii_char[] = "0123456789ABCDEF";
        const uint8_t *mac_addr = board_get_mac_address();
        char_len = 12;
        for (uint8_t i = 0; i < 6; i++)
        {
            char_ptr[i * 2 + 0] = ascii_char[(mac_addr[i] >> 4) & 0x0F];
            char_ptr[i * 2 + 1] = ascii_char[(mac_addr[i] >> 0) & 0x0F];
        }
    }
    else
    {
        static const char *string_desc[] = {
            "wch.cn",
            "CH372 Example",
        };

        uint8_t string_index = index - 1;

        if (string_index < USB_ARRAY_SIZE(string_desc))
        {
            char_len = strlen(string_desc[string_index]);
            for (uint8_t i = 0; i < char_len; i++)
            {
                char_ptr[i] = string_desc[string_index][i];
            }
        }
        else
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
    static uint8_t other_speed_desc[sizeof(config_desc_hs)];

    switch (type)
    {
    case USB_DESC_DEVICE:
        *len = sizeof(device_desc);
        return (const void *)&device_desc;

    case USB_DESC_CONFIGURATION:
        *len = sizeof(config_desc_hs);
        return speed == USB_SPEED_HIGH ? (const void *)&config_desc_hs : (const void *)&config_desc_fs;

    case USB_DESC_STRING:
        return get_string_desc_cb(index, len);

    case USB_DESC_DEVICE_QUALIFIER:
        *len = sizeof(qua_desc);
        return (const void *)&qua_desc;

    case USB_DESC_OTHER_SPEED_CONFIG:
        memcpy(other_speed_desc, speed == USB_SPEED_HIGH ? config_desc_fs : config_desc_hs, sizeof(config_desc_hs));
        other_speed_desc[1] = USB_DESC_OTHER_SPEED_CONFIG;
        *len = sizeof(other_speed_desc);
        return (const void *)other_speed_desc;
    }

    return NULL;
}

static void ch372_read_cb(ch372d_handle_t *ch372d, usb_endp_t endp, void *buf, size_t len)
{
    switch (endp)
    {
    case 0x02:
        for (size_t i = 0; i < len; i++)
        {
            xfer_bufs[0][i] ^= 0xFF;
        }
        ch372d_drv_write(&ch372_handle, endps[0], xfer_bufs[0], len);
        break;

    case 0x04:
        ch372d_drv_write(&ch372_handle, endps[2], xfer_bufs[1], len);
        break;

    case 0x06:
        ch372d_drv_write(&ch372_handle, endps[4], xfer_bufs[2], len);
        break;
    }
}

static void ch372_write_cb(ch372d_handle_t *ch372d, usb_endp_t endp, const void *buf, size_t len)
{
    switch (endp)
    {
    case 0x81:
        ch372d_drv_read(&ch372_handle, endps[1], xfer_bufs[0], USB_ARRAY_SIZE(xfer_bufs[0]));
        break;

    case 0x83:
        ch372d_drv_read(&ch372_handle, endps[3], xfer_bufs[1], USB_ARRAY_SIZE(xfer_bufs[1]));
        break;

    case 0x85:
        ch372d_drv_read(&ch372_handle, endps[5], xfer_bufs[2], USB_ARRAY_SIZE(xfer_bufs[2]));
        break;
    }
}

static void enum_completed_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    /* Initialize CH372 device handle */
    memset(&ch372_handle, 0, sizeof(ch372_handle));
    ch372_handle.usbd_handle = h;
    ch372_handle.itf_num = 0;
    ch372_handle.read_comp_cb = ch372_read_cb;
    ch372_handle.write_comp_cb = ch372_write_cb;
    if (ctx->enum_completed.link_speed == USB_SPEED_HIGH)
    {
        endps[0] = (const usb_desc_endpoint_t *)&config_desc_hs[18];
        endps[1] = (const usb_desc_endpoint_t *)&config_desc_hs[25];
        endps[2] = (const usb_desc_endpoint_t *)&config_desc_hs[32];
        endps[3] = (const usb_desc_endpoint_t *)&config_desc_hs[39];
        endps[4] = (const usb_desc_endpoint_t *)&config_desc_hs[46];
        endps[5] = (const usb_desc_endpoint_t *)&config_desc_hs[53];
    }
    else
    {
        endps[0] = (const usb_desc_endpoint_t *)&config_desc_fs[18];
        endps[1] = (const usb_desc_endpoint_t *)&config_desc_fs[25];
        endps[2] = (const usb_desc_endpoint_t *)&config_desc_fs[32];
        endps[3] = (const usb_desc_endpoint_t *)&config_desc_fs[39];
        endps[4] = (const usb_desc_endpoint_t *)&config_desc_fs[46];
        endps[5] = (const usb_desc_endpoint_t *)&config_desc_fs[53];
    }
    assert(ch372d_drv_open(&ch372_handle));
    assert(ch372d_drv_endpoint_append(&ch372_handle, endps[0]));
    assert(ch372d_drv_endpoint_append(&ch372_handle, endps[1]));
    assert(ch372d_drv_endpoint_append(&ch372_handle, endps[2]));
    assert(ch372d_drv_endpoint_append(&ch372_handle, endps[3]));
    assert(ch372d_drv_endpoint_append(&ch372_handle, endps[4]));
    assert(ch372d_drv_endpoint_append(&ch372_handle, endps[5]));

    /* Start the first read operation */
    ch372d_drv_read(&ch372_handle, endps[1], xfer_bufs[0], USB_ARRAY_SIZE(xfer_bufs[0]));
    ch372d_drv_read(&ch372_handle, endps[3], xfer_bufs[1], USB_ARRAY_SIZE(xfer_bufs[1]));
    ch372d_drv_read(&ch372_handle, endps[5], xfer_bufs[2], USB_ARRAY_SIZE(xfer_bufs[2]));
}

int main(void)
{
    board_init();

    usbd_handle = board_usb_init(USBD_INDEX, USB_MODE_DEVICE);
    assert(usbd_handle != NULL);

    assert(usbd_register_event_callback(usbd_handle, USBD_EVENT_ENUM_COMPLETED, enum_completed_event_cb));
    assert(usbd_drv_open(usbd_handle, USB_SPEED_HIGH, false, get_stand_desc_cb));

    while (1)
    {
    }

    return 0;
}
