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

/* @define */
#ifndef USBH_INDEX
#define USBH_INDEX 0
#endif

#if USBH_INDEX >= USB_COUNT
#error "Not supported: USBH_INDEX exceeds USB_COUNT"
#endif

/* @global */
static usbh_handle_t *usbh_handle;
static __attribute__((aligned(4))) uint8_t xfer_bufs[USB_MAX_ENDP_NUM][1024];

static void ch372_read_cb(ch372h_handle_t *ch372, bool rst, usb_endp_t endp, void *buf, size_t len)
{
    printf("CH372: Endpoint %02x Read %u bytes\n", endp, len);
}

static void ch372_write_cb(ch372h_handle_t *ch372, bool rst, usb_endp_t endp, void *buf, size_t len)
{
    printf("CH372: Endpoint %02x Wrote %u bytes\n", endp, len);
}

int main(void)
{
    board_init();

    usbh_handle = (usbh_handle_t *)board_usb_init(USBH_INDEX, USB_MODE_HOST);
    assert(usbh_handle != NULL);

    assert(usbh_drv_open(usbh_handle));
    assert(hubh_drv_open(usbh_handle));
    assert(ch372h_drv_open(usbh_handle));

    while (1)
    {
        usbh_drv_task(usbh_handle);
        hubh_drv_task();
        ch372h_drv_task();

        /* Check for changes in the number of connected CH372 devices */
        static size_t last_ch372_count = 0;
        size_t curr_ch372_count = ch372h_get_count();
        if (curr_ch372_count != last_ch372_count)
        {
            printf("CH372 device count changed: %u -> %u\n", last_ch372_count, curr_ch372_count);
            last_ch372_count = curr_ch372_count;
        }

        /* Get the handle for the first CH372 device */
        ch372h_handle_t *ch372 = ch372h_get_handle(0);
        if (!ch372) continue;

        usb_endp_t endps[USB_MAX_ENDP_NUM];
        uint8_t endp_count = ch372h_get_endps(ch372, endps, USB_ARRAY_SIZE(endps));

        for (uint8_t i = 0; i < endp_count; i++)
        {
            usb_endp_t endp = endps[i];
            uint8_t endp_dir = USB_ENDP_DIR(endp);
            uint8_t endp_num = USB_ENDP_NUM(endp);
            if (endp_dir)
            {
                ch372h_read(ch372, endp, xfer_bufs[endp_num], sizeof(xfer_bufs[endp_num]), 0, ch372_read_cb);
            }
            else
            {
                ch372h_write(ch372, endp, xfer_bufs[endp_num], sizeof(xfer_bufs[endp_num]), 0, ch372_write_cb);
            }
        }
    }

    return 0;
}
