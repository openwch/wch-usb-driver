/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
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

#include "board.h"

#include "usb_driver.h"

/* @define */
#ifndef USBH_INDEX
#define USBH_INDEX 0
#endif

#if USBH_INDEX >= USB_COUNT
#error "Not supported: USBH_INDEX exceeds USB_COUNT"
#endif

/* enum */
typedef enum
{
    UPGRADE_STAGE_IDLE,
    UPGRADE_STAGE_DETACH,
    UPGRADE_STAGE_DOWNLOAD,
    UPGRADE_STAGE_VERIFY,
    UPGRADE_STAGE_MANIFEST,
    UPGRADE_STAGE_END,
} upgrade_stage_t;

/* @global */
static usbh_handle_t *usbh_handle;
static upgrade_stage_t upgrade_stage;
static size_t data_offset;
static size_t sector_offset;
static __attribute__((aligned(4))) uint8_t program_data[8192];
static __attribute__((aligned(4))) uint8_t verify_data[sizeof(program_data) + 4096];

static void detach_cb(dfuh_handle_t *dfu, bool rst)
{
    if (rst)
    {
        printf("DFU upgrade: Detach request accepted, waiting for re-enumeration\n");
        upgrade_stage = UPGRADE_STAGE_DOWNLOAD;
    }
    else
    {
        printf("DFU upgrade: Detach request failed\n");
        upgrade_stage = UPGRADE_STAGE_END;
    }
}

static void write_cb(dfuh_handle_t *dfu, bool rst, uint16_t len)
{
    if (!rst)
    {
        printf("DFU upgrade: Download sector %u failed\n", sector_offset);
        upgrade_stage = UPGRADE_STAGE_END;
        return;
    }

    data_offset += len;
    sector_offset++;
    printf("DFU upgrade: Download sector %u, %u bytes\n", sector_offset, len);

    if (data_offset >= sizeof(program_data))
    {
        printf("DFU upgrade: Download completed, %u bytes written\n", data_offset);
        data_offset = 0;
        sector_offset = 0;
        upgrade_stage = UPGRADE_STAGE_VERIFY;
    }
}

static void read_cb(dfuh_handle_t *dfu, bool rst, uint16_t len)
{
    if (!rst)
    {
        printf("DFU upgrade: Verify sector %u failed\n", sector_offset);
        upgrade_stage = UPGRADE_STAGE_END;
        return;
    }

    data_offset += len;
    sector_offset++;
    if (len)
    {
        printf("DFU upgrade: Verify sector %u, %u bytes\n", sector_offset, len);
    }

    if (len < dfuh_get_sector_size(dfu) || data_offset > sizeof(program_data))
    {
        size_t mismatch = 0;
        while (mismatch < data_offset && program_data[mismatch] == verify_data[mismatch]) mismatch++;

        if (data_offset > sizeof(program_data))
        {
            printf("DFU upgrade: Verify failed, read %u bytes exceeds image size %u\n", data_offset,
                   sizeof(program_data));
            upgrade_stage = UPGRADE_STAGE_END;
        }
        else if (mismatch < data_offset)
        {
            printf("DFU upgrade: Verify failed, mismatch at offset %u (read 0x%02X, expected 0x%02X)\n", mismatch,
                   verify_data[mismatch], program_data[mismatch]);
            upgrade_stage = UPGRADE_STAGE_END;
        }
        else
        {
            printf("DFU upgrade: Verify completed, %u bytes match\n", data_offset);
            upgrade_stage = UPGRADE_STAGE_MANIFEST;
        }
    }
}

static void manifest_cb(dfuh_handle_t *dfu, bool rst)
{
    printf("DFU upgrade: Manifest %s\n", rst ? "completed" : "failed");
    upgrade_stage = UPGRADE_STAGE_END;
}

int main(void)
{
    board_init();

    usbh_handle = (usbh_handle_t *)board_usb_init(USBH_INDEX, USB_MODE_HOST);
    assert(usbh_handle != NULL);

    assert(usbh_drv_open(usbh_handle));
    assert(hubh_drv_open(usbh_handle));
    assert(dfuh_drv_open(usbh_handle));

    uint32_t *ptr = (uint32_t *)program_data;
    for (size_t i = 0; i < sizeof(program_data) / 4; i++)
    {
        ptr[i] = i;
    }

    while (1)
    {
        usbh_drv_task(usbh_handle);
        hubh_drv_task();
        dfuh_drv_task();

        /* Check for changes in the number of connected DFU devices */
        static size_t last_dfu_count = 0;
        size_t curr_dfu_count = dfuh_get_count();
        if (curr_dfu_count != last_dfu_count)
        {
            printf("DFU device count changed: %u -> %u\n", last_dfu_count, curr_dfu_count);
            last_dfu_count = curr_dfu_count;
            upgrade_stage = UPGRADE_STAGE_IDLE;
            data_offset = 0;
            sector_offset = 0;
        }

        /* Get the handle for the first DFU device */
        dfuh_handle_t *dfu = dfuh_get_handle(0);

        /* Skip the rest of the loop if no DFU device is connected */
        if (!dfu) continue;

        switch (upgrade_stage)
        {
        case UPGRADE_STAGE_IDLE:
            upgrade_stage = dfuh_is_dfu_mode(dfu) ? UPGRADE_STAGE_DOWNLOAD : UPGRADE_STAGE_DETACH;
            break;

        case UPGRADE_STAGE_DETACH:
            dfuh_detach(dfu, detach_cb);
            break;

        case UPGRADE_STAGE_DOWNLOAD:
            dfuh_write(dfu, sector_offset, program_data + data_offset, sizeof(program_data) - data_offset, write_cb);
            break;

        case UPGRADE_STAGE_VERIFY:
            dfuh_read(dfu, sector_offset, verify_data + data_offset, sizeof(program_data) - data_offset, read_cb);
            break;

        case UPGRADE_STAGE_MANIFEST:
            dfuh_manifest(dfu, manifest_cb);
            break;

        default:
            break;
        }
    }

    return 0;
}
