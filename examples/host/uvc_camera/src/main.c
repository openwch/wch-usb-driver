/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Main program for UVC camera example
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

#define CAPTURE_BUF_SIZE 1024

/* @enum */
typedef enum
{
    STREAM_STATE_IDLE,
    STREAM_STATE_SET_ALT,
    STREAM_STATE_RUNNING,
} stream_state_t;

/* @struct */
typedef struct
{
    uvch_stream_handle_t *handle;
    uvch_stream_alt_info_t alt;
    uint32_t tried_mask;
    uint32_t xfer_count;
    uint32_t total_bytes;
    uint8_t state;
} capture_stream_t;

/* @global */
static usbh_handle_t *usbh_handle;
static uvch_handle_t *active_uvc;

static capture_stream_t capture;
static __attribute__((aligned(4))) uint8_t capture_buf[CAPTURE_BUF_SIZE];

/* @function declarations */
static void capture_xfer_cb(uvch_stream_handle_t *stream, void *buf, size_t len);
static void stream_ctrl_cb(uvch_stream_handle_t *stream, bool rst);

static void capture_xfer_cb(uvch_stream_handle_t *stream, void *buf, size_t len)
{
    /* Data is only counted and discarded, not processed */
    capture.xfer_count++;
    capture.total_bytes += len;
    if (capture.xfer_count % 256 == 0)
    {
        printf("UVC: %u transfers, %u bytes captured\n", (unsigned int)capture.xfer_count,
               (unsigned int)capture.total_bytes);
    }

    /* A failed re-arm is retried by the main loop */
    uvch_stream_capture(stream, capture_buf, sizeof(capture_buf), capture_xfer_cb);
}

/* Pick the untried alternate setting with the largest packet size that fits the capture buffer */
static bool capture_select_alt(void)
{
    uvch_stream_info_t info;
    int best = -1;
    uvch_stream_alt_info_t best_alt;

    if (!uvch_stream_get_info(capture.handle, &info)) return false;

    for (size_t i = 0; i < info.alt_count && i < 32; i++)
    {
        uvch_stream_alt_info_t alt;

        if ((capture.tried_mask & (1u << i)) || !uvch_stream_get_alt_info(capture.handle, i, &alt)) continue;
        if (alt.max_packet_size == 0 || alt.max_packet_size > CAPTURE_BUF_SIZE) continue;

        if (best < 0 || alt.max_packet_size > best_alt.max_packet_size)
        {
            best = (int)i;
            best_alt = alt;
        }
    }

    if (best < 0) return false;

    capture.tried_mask |= 1u << best;
    capture.alt = best_alt;
    return true;
}

static bool capture_request_alt(void)
{
    if (!capture_select_alt()) return false;

    capture.state = STREAM_STATE_SET_ALT;
    if (!uvch_stream_set_alt_setting(capture.handle, capture.alt.alt_setting, stream_ctrl_cb))
    {
        capture.state = STREAM_STATE_IDLE;
        return false;
    }

    printf("UVC: Requesting alt %u (%s, %u-byte packets)\n", capture.alt.alt_setting,
           capture.alt.endp_type == USB_ENDP_TYPE_ISOC ? "isochronous" : "bulk", capture.alt.max_packet_size);
    return true;
}

static void stream_ctrl_cb(uvch_stream_handle_t *stream, bool rst)
{
    if (!rst)
    {
        printf("UVC: Alt %u rejected, trying the next one\n", capture.alt.alt_setting);
        if (capture_request_alt()) return;

        printf("UVC: No alternate setting can be used\n");
        capture.state = STREAM_STATE_IDLE;
        return;
    }

    capture.state = STREAM_STATE_RUNNING;
    printf("UVC: Alt %u ready, capture started\n", capture.alt.alt_setting);

    if (!uvch_stream_capture(stream, capture_buf, sizeof(capture_buf), capture_xfer_cb))
    {
        printf("UVC: Failed to start capture\n");
        capture.state = STREAM_STATE_IDLE;
    }
}

static void capture_reset(void)
{
    memset(&capture, 0, sizeof(capture));
}

static bool capture_configure(uvch_handle_t *uvc)
{
    size_t count = uvch_get_stream_count(uvc);

    /* Use the first VideoStreaming interface that has a usable alternate setting */
    for (size_t i = 0; i < count; i++)
    {
        uvch_stream_handle_t *stream = uvch_get_stream_handle(uvc, i);
        uvch_stream_info_t info;

        if (!stream || !uvch_stream_get_info(stream, &info) || info.alt_count == 0) continue;

        capture.handle = stream;
        printf("UVC: Using stream interface %u\n", info.itf_num);
        if (capture_request_alt()) return true;

        printf("UVC: Stream interface %u has no usable alternate setting\n", info.itf_num);
        capture_reset();
    }

    printf("UVC: No usable video stream\n");
    return false;
}

int main(void)
{
    board_init();

    usbh_handle = (usbh_handle_t *)board_usb_init(USBH_INDEX, USB_MODE_HOST);
    assert(usbh_handle != NULL);

    assert(usbh_drv_open(usbh_handle));
    assert(hubh_drv_open(usbh_handle));
    assert(uvch_drv_open(usbh_handle));

    while (1)
    {
        usbh_drv_task(usbh_handle);
        hubh_drv_task();
        uvch_drv_task();

        /* Check for changes in the number of connected UVC devices */
        static size_t last_uvc_count = 0;
        size_t curr_uvc_count = uvch_get_count();
        if (curr_uvc_count != last_uvc_count)
        {
            printf("UVC device count changed: %u -> %u\n", (unsigned int)last_uvc_count, (unsigned int)curr_uvc_count);
            last_uvc_count = curr_uvc_count;
        }

        /* Restart the capture if the active device was reset by a re-enumeration */
        if (capture.state == STREAM_STATE_RUNNING)
        {
            uvch_stream_info_t info;
            if (!uvch_stream_get_info(capture.handle, &info) || info.cur_alt == 0)
            {
                capture_reset();
                active_uvc = NULL;
            }
            else
            {
                /* Re-arm the capture if a read failed; this fails silently while the endpoint is busy */
                uvch_stream_capture(capture.handle, capture_buf, sizeof(capture_buf), capture_xfer_cb);
            }
        }

        /* Start the capture for the first UVC device */
        uvch_handle_t *uvc = uvch_get_handle(0);
        if (uvc != active_uvc)
        {
            capture_reset();
            active_uvc = uvc;

            if (uvc) capture_configure(uvc);
        }
    }

    return 0;
}
