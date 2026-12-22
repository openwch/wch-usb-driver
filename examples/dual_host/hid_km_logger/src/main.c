/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Main program for HID Keyboard and Mouse Logger example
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
#include <stdio.h>

#include "board.h"

#include "usb_driver.h"

#include "ff.h"
#include "diskio.h"

/* @define */
#ifndef USBH0_INDEX
#define USBH0_INDEX 0
#endif

#ifndef USBH1_INDEX
#define USBH1_INDEX 1
#endif

#if USBH0_INDEX == USBH1_INDEX
#error "Not supported: USBH0_INDEX and USBH1_INDEX cannot be the same"
#endif

#if USBH0_INDEX >= USB_COUNT
#error "Not supported: USBH0_INDEX exceeds USB_COUNT"
#endif

#if USBH1_INDEX >= USB_COUNT
#error "Not supported: USBH1_INDEX exceeds USB_COUNT"
#endif

#define MSC_LUN_INDEX   0
#define MSC_SECTOR_SIZE 512
#define LOG_DRIVE       "0:"
#define LOG_FILE_PATH   "0:/km_log.txt"
#define LOG_FLUSH_LOOPS 10000

/* @global */
usbh_handle_t *usbh_handle0;
usbh_handle_t *usbh_handle1;

static FATFS log_fatfs;
static FIL log_file;
static msch_handle_t *log_msc;
static msch_handle_t *log_tried;

static char log_buf[4096];
static size_t log_size;
static uint32_t log_seq;
static uint32_t log_loops;

static void keyboard_changed_cb(hidh_keyboard_t *keyboard)
{
    static const char *key_name_string[] = {
        [HID_KEY_CODE_A] = "A", [HID_KEY_CODE_B] = "B", [HID_KEY_CODE_C] = "C", [HID_KEY_CODE_D] = "D",
        [HID_KEY_CODE_E] = "E", [HID_KEY_CODE_F] = "F", [HID_KEY_CODE_G] = "G", [HID_KEY_CODE_H] = "H",
        [HID_KEY_CODE_I] = "I", [HID_KEY_CODE_J] = "J", [HID_KEY_CODE_K] = "K", [HID_KEY_CODE_L] = "L",
        [HID_KEY_CODE_M] = "M", [HID_KEY_CODE_N] = "N", [HID_KEY_CODE_O] = "O", [HID_KEY_CODE_P] = "P",
        [HID_KEY_CODE_Q] = "Q", [HID_KEY_CODE_R] = "R", [HID_KEY_CODE_S] = "S", [HID_KEY_CODE_T] = "T",
        [HID_KEY_CODE_U] = "U", [HID_KEY_CODE_V] = "V", [HID_KEY_CODE_W] = "W", [HID_KEY_CODE_X] = "X",
        [HID_KEY_CODE_Y] = "Y", [HID_KEY_CODE_Z] = "Z", [HID_KEY_CODE_1] = "1", [HID_KEY_CODE_2] = "2",
        [HID_KEY_CODE_3] = "3", [HID_KEY_CODE_4] = "4", [HID_KEY_CODE_5] = "5", [HID_KEY_CODE_6] = "6",
        [HID_KEY_CODE_7] = "7", [HID_KEY_CODE_8] = "8", [HID_KEY_CODE_9] = "9", [HID_KEY_CODE_0] = "0",
    };

    char *line = log_buf + log_size;
    log_size += snprintf(line, sizeof(log_buf) - log_size, "%lu K led=%02X keys=[ ", log_seq++, keyboard->led_status);

    for (size_t i = 0; i < USB_ARRAY_SIZE(keyboard->button_status_bitmap) * 32; i++)
    {
        if (!(keyboard->button_status_bitmap[i >> 5] & (1U << (i & 0x1F)))) continue;

        if (i < USB_ARRAY_SIZE(key_name_string) && key_name_string[i])
        {
            log_size += snprintf(log_buf + log_size, sizeof(log_buf) - log_size, "%s ", key_name_string[i]);
        }
    }
    log_size += snprintf(log_buf + log_size, sizeof(log_buf) - log_size, "]\r\n");
    printf("%s", line);
    log_loops = 0;
}

static void mouse_changed_cb(hidh_mouse_status_t *status, hidh_mouse_change_t *change)
{
    char *line = log_buf + log_size;
    log_size += snprintf(line, sizeof(log_buf) - log_size, "%lu M btn=%02X x=%ld y=%ld dx=%ld dy=%ld wheel=%ld\r\n",
                         log_seq++, status->buttons, status->x, status->y, change->dx, change->dy, change->wheel);
    printf("%s", line);
    log_loops = 0;
}

static void logger_attach(msch_handle_t *msc)
{
    usb_disk_attach(msc, MSC_LUN_INDEX);

    if (f_mount(&log_fatfs, LOG_DRIVE, 1) != FR_OK)
    {
        printf("Logger: mount failed\r\n");
        usb_disk_detach();
        return;
    }

    if (f_open(&log_file, LOG_FILE_PATH, FA_WRITE | FA_OPEN_APPEND) != FR_OK)
    {
        printf("Logger: cannot open \"%s\"\r\n", LOG_FILE_PATH);
        f_mount(NULL, LOG_DRIVE, 0);
        usb_disk_detach();
        return;
    }

    log_msc = msc;
    printf("Logger: recording to \"%s\"\r\n", LOG_FILE_PATH);
}

static void logger_detach(void)
{
    log_msc = NULL;
    log_size = 0;
    log_loops = 0;
    f_mount(NULL, LOG_DRIVE, 0);
    usb_disk_detach();
}

static void logger_flush(void)
{
    UINT bw = 0;
    FRESULT res = FR_OK;

    res = f_write(&log_file, log_buf, log_size, &bw);
    if (res == FR_OK && bw == log_size)
    {
        res = f_sync(&log_file);
    }

    if (res != FR_OK || bw != log_size)
    {
        printf("Logger: write failed (%d), reinsert the U-disk to resume\r\n", res);
        logger_detach();
        return;
    }

    log_size = 0;
    log_loops = 0;
}

static void logger_task(void)
{
    bool ready;
    msch_handle_t *msc = msch_get_handle(0);
    ready = msc && msch_lun_is_ready(msc, MSC_LUN_INDEX) && msch_get_sector_size(msc, MSC_LUN_INDEX) == MSC_SECTOR_SIZE;

    if (log_msc != NULL && (!ready || log_msc != msc))
    {
        logger_detach();
    }

    if (!ready)
    {
        log_size = 0;
        log_tried = NULL;
        return;
    }

    if (log_msc == NULL && log_tried != msc)
    {
        log_tried = msc;
        logger_attach(msc);
    }

    if (log_size > 0)
    {
        log_loops++;
    }

    if (log_msc != NULL && (log_size >= sizeof(log_buf) - 512 || (log_size > 0 && log_loops >= LOG_FLUSH_LOOPS)))
    {
        logger_flush();
    }
}

int main(void)
{
    board_init();

    usbh_handle0 = (usbh_handle_t *)board_usb_init(USBH0_INDEX, USB_MODE_HOST);
    usbh_handle1 = (usbh_handle_t *)board_usb_init(USBH1_INDEX, USB_MODE_HOST);
    assert(usbh_handle0 != NULL);
    assert(usbh_handle1 != NULL);

    assert(usbh_drv_open(usbh_handle0));
    assert(hubh_drv_open(usbh_handle0));
    assert(msch_drv_open(usbh_handle0));

    assert(usbh_drv_open(usbh_handle1));
    assert(hubh_drv_open(usbh_handle1));
    assert(hidh_drv_open(usbh_handle1));

    hidh_register_keyboard_changed_cb(keyboard_changed_cb);
    hidh_register_mouse_changed_cb(mouse_changed_cb);

    while (1)
    {
        usbh_drv_task(usbh_handle0);
        usbh_drv_task(usbh_handle1);
        hubh_drv_task();
        msch_drv_task();
        hidh_drv_task();
        logger_task();
    }

    return 0;
}
