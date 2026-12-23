/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Main program for HID keyboard and mouse example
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
static __attribute__((aligned(4))) uint8_t report_buf[HIDH_HANDLE_POOL_SIZE][128];

static void hid_get_report_cb(hidh_handle_t *hid, bool rst, void *buf, size_t len)
{
    size_t index = 0;
    while (index < USB_ARRAY_SIZE(report_buf) && buf != report_buf[index]) index++;

    if (!rst)
    {
        printf("HID%u: Get report failed\n", index);
        return;
    }

    printf("HID%u: Get report %u bytes:", index, len);
    for (size_t i = 0; i < len; i++)
    {
        printf(" %02X", ((uint8_t *)buf)[i]);
    }
    printf("\n");
}

int main(void)
{
    board_init();

    usbh_handle = (usbh_handle_t *)board_usb_init(USBH_INDEX, USB_MODE_HOST);
    assert(usbh_handle != NULL);

    assert(usbh_drv_open(usbh_handle));
    assert(hubh_drv_open(usbh_handle));
    assert(hidh_drv_open(usbh_handle));

    while (1)
    {
        usbh_drv_task(usbh_handle);
        hubh_drv_task();
        hidh_drv_task();

        /* Check for changes in the number of connected HID devices */
        static size_t last_hid_count = 0;
        size_t curr_hid_count = hidh_get_count();
        if (curr_hid_count != last_hid_count)
        {
            printf("HID device count changed: %u -> %u\n", last_hid_count, curr_hid_count);
            last_hid_count = curr_hid_count;
        }

        /* Continuously get reports from all connected HID devices */
        for (size_t i = 0; i < curr_hid_count; i++)
        {
            hidh_handle_t *hid = hidh_get_handle(i);
            if (hid)
            {
                hidh_get_report(hid, 0, report_buf[i], sizeof(report_buf[i]), 0, hid_get_report_cb);
            }
        }
    }

    return 0;
}
