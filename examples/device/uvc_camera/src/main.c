/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Main program for UVC Camera example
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

#define STREAM_ITF_NUM      1
#define STREAM_ENDP_DESC    ((const usb_desc_endpoint_t *)&config_desc[169])

#define FRAME_WIDTH         320
#define FRAME_HEIGHT        240
#define FRAME_SIZE          ((FRAME_WIDTH * 2) * FRAME_HEIGHT)
#define PAYLOAD_HEADER_SIZE 2

#define DIGIT_COUNT         5
#define DIGIT_COLS          6
#define DIGIT_SCALE         5

/* @global */
static usbd_handle_t *usbd_handle;
static uvcd_handle_t uvc_handle;
static uint8_t stream_alt_setting;
static uvc_video_probe_and_commit_params_t vs_probe;
static uvc_video_probe_and_commit_params_t vs_commit;

static uint16_t line;
static uint8_t frame_id;
static uint16_t show_number;
static uint8_t digits[DIGIT_COUNT];
static __attribute__((aligned(4))) uint8_t payload_buf[642];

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
            "UVC Camera Example",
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
    static uint8_t other_speed_desc[sizeof(config_desc)];

    switch (type)
    {
    case USB_DESC_DEVICE:
        *len = sizeof(device_desc);
        return (const void *)&device_desc;

    case USB_DESC_CONFIGURATION:
        *len = sizeof(config_desc);
        return (const void *)&config_desc;

    case USB_DESC_STRING:
        return get_string_desc_cb(index, len);

    case USB_DESC_DEVICE_QUALIFIER:
        *len = sizeof(qua_desc);
        return (const void *)&qua_desc;

    case USB_DESC_OTHER_SPEED_CONFIG:
        memcpy(other_speed_desc, config_desc, sizeof(config_desc));
        other_speed_desc[1] = USB_DESC_OTHER_SPEED_CONFIG;
        *len = sizeof(other_speed_desc);
        return (const void *)other_speed_desc;
    }

    return NULL;
}

static void uvc_set_itf_cb(uvcd_handle_t *uvcd, uint8_t itf_num, uint8_t alt_setting)
{
    if (itf_num == STREAM_ITF_NUM)
    {
        stream_alt_setting = alt_setting;
        if (alt_setting == 0)
        {
            uvcd_drv_close_stream_endpoint(uvcd, STREAM_ENDP_DESC);
        }
        else
        {
            line = 0;
            frame_id = 0;
            show_number = 0;
            memset(digits, 0, sizeof(digits));
            uvcd_drv_open_stream_endpoint(uvcd, STREAM_ENDP_DESC);
            uvcd_drv_write(uvcd, STREAM_ENDP_DESC, payload_buf, 0);
        }
    }
}

static void uvc_get_itf_cb(uvcd_handle_t *uvcd, uint8_t itf_num, uint8_t *alt_setting)
{
    if (itf_num == STREAM_ITF_NUM)
    {
        *alt_setting = stream_alt_setting;
    }
}

static void uvc_reset_params(uvc_video_probe_and_commit_params_t *params)
{
    memset(params, 0, sizeof(uvc_video_probe_and_commit_params_t));
    params->bFormatIndex = 1;
    params->bFrameIndex = 1;
    params->dwFrameInterval = 1000000;
    params->dwMaxVideoFrameSize = FRAME_SIZE;
    params->dwMaxPayloadTransferSize = sizeof(payload_buf);
    params->dwClockFrequency = 100000000;
    params->bmFramingInfo = UVC_FRAMING_INFO_FID | UVC_FRAMING_INFO_EOF;
}

static void uvc_set_cur(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void *buf, size_t len)
{
    if (rcpt == USB_REQ_RCPT_INTERFACE && id_ep == 0)
    {
        uvc_video_probe_and_commit_params_t *params = (uvc_video_probe_and_commit_params_t *)buf;
        switch (USB_U16_HIGH(value))
        {
        case UVC_VS_REQ_PROBE_CONTROL:
            vs_probe.dwFrameInterval = params->dwFrameInterval;
            break;

        case UVC_VS_REQ_COMMIT_CONTROL:
            vs_commit.dwFrameInterval = params->dwFrameInterval;
            break;
        }
    }
}

static void uvc_get_cur(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len)
{
    if (rcpt == USB_REQ_RCPT_INTERFACE && id_ep == 0)
    {
        switch (USB_U16_HIGH(value))
        {
        case UVC_VS_REQ_PROBE_CONTROL:
            *buf = &vs_probe;
            *len = sizeof(vs_probe);
            break;

        case UVC_VS_REQ_COMMIT_CONTROL:
            *buf = &vs_commit;
            *len = sizeof(vs_commit);
            break;
        }
    }
}

static void uvc_get_limit(uvcd_handle_t *uvcd, uint32_t interval, void **buf, size_t *len)
{
    uvc_video_probe_and_commit_params_t *params = (uvc_video_probe_and_commit_params_t *)uvcd->temp_buf;
    uvc_reset_params(params);
    params->dwFrameInterval = interval;
    *buf = uvcd->temp_buf;
    *len = sizeof(uvc_video_probe_and_commit_params_t);
}

static void uvc_get_min(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len)
{
    if (rcpt != USB_REQ_RCPT_INTERFACE || id_ep != 0 || USB_U16_HIGH(value) != UVC_VS_REQ_PROBE_CONTROL) return;
    uvc_get_limit(uvcd, 200000, buf, len);
}

static void uvc_get_max(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len)
{
    if (rcpt != USB_REQ_RCPT_INTERFACE || id_ep != 0 || USB_U16_HIGH(value) != UVC_VS_REQ_PROBE_CONTROL) return;
    uvc_get_limit(uvcd, 10000000, buf, len);
}

static void uvc_get_def(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len)
{
    if (rcpt != USB_REQ_RCPT_INTERFACE || id_ep != 0 || USB_U16_HIGH(value) != UVC_VS_REQ_PROBE_CONTROL) return;
    uvc_get_limit(uvcd, 1000000, buf, len);
}

static void uvc_get_len(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len)
{
    if (rcpt == USB_REQ_RCPT_INTERFACE && id_ep == 0)
    {
        uint8_t cs = USB_U16_HIGH(value);
        if (cs == UVC_VS_REQ_PROBE_CONTROL || cs == UVC_VS_REQ_COMMIT_CONTROL)
        {
            uint16_t size = sizeof(vs_probe);
            memcpy(uvcd->temp_buf, &size, sizeof(size));
            *buf = uvcd->temp_buf;
            *len = sizeof(size);
        }
    }
}

static void uvc_get_info(uvcd_handle_t *uvcd, uint8_t rcpt, uint8_t id_ep, uint16_t value, void **buf, size_t *len)
{
    if (rcpt == USB_REQ_RCPT_INTERFACE && id_ep == 0)
    {
        uint8_t cs = USB_U16_HIGH(value);
        if (cs == UVC_VS_REQ_PROBE_CONTROL || cs == UVC_VS_REQ_COMMIT_CONTROL)
        {
            uvcd->temp_buf[0] = UVC_SUPPORT_GET_REQUEST | UVC_SUPPORT_SET_REQUEST;
            *buf = uvcd->temp_buf;
            *len = 1;
        }
    }
}

static void uvc_write_comp_cb(uvcd_handle_t *uvcd, usb_endp_t endp, const void *buf, size_t len)
{
    if (stream_alt_setting == 0) return;

    line++;
    if (line >= FRAME_HEIGHT)
    {
        line = 0;
        frame_id ^= 1;
        show_number++;

        uint16_t n = show_number;
        for (uint8_t i = 0; i < 5; i++)
        {
            digits[4 - i] = n % 10;
            n /= 10;
        }
    }

    payload_buf[0] = PAYLOAD_HEADER_SIZE;
    payload_buf[1] = (frame_id ? UVC_FRAMING_INFO_FID : 0) | (line + 1 == FRAME_HEIGHT ? UVC_FRAMING_INFO_EOF : 0);

    uint16_t *line_buf = (uint16_t *)&payload_buf[PAYLOAD_HEADER_SIZE];
    for (uint16_t i = 0; i < FRAME_WIDTH; i++)
    {
        line_buf[i] = 0x8010;
    }

    static const uint8_t number_font[][DIGIT_COLS] = {
        {0x00, 0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x00, 0x42, 0x7F, 0x40, 0x00},
        {0x00, 0x42, 0x61, 0x51, 0x49, 0x46}, {0x00, 0x21, 0x41, 0x45, 0x4B, 0x31},
        {0x00, 0x18, 0x14, 0x12, 0x7F, 0x10}, {0x00, 0x27, 0x45, 0x45, 0x45, 0x39},
        {0x00, 0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x00, 0x01, 0x71, 0x09, 0x05, 0x03},
        {0x00, 0x36, 0x49, 0x49, 0x49, 0x36}, {0x00, 0x06, 0x49, 0x49, 0x29, 0x1E},
    };

    if (line < 8 * DIGIT_SCALE)
    {
        for (uint8_t i = 0; i < DIGIT_COUNT * DIGIT_COLS; i++)
        {
            if (!((number_font[digits[i / DIGIT_COLS]][i % DIGIT_COLS]) & (1 << line / DIGIT_SCALE))) continue;
            for (uint8_t k = 0; k < DIGIT_SCALE; k++)
            {
                line_buf[i * DIGIT_SCALE + k] = 0x80EB;
            }
        }
    }

    uvcd_drv_write(uvcd, STREAM_ENDP_DESC, payload_buf, sizeof(payload_buf));
}

static void enum_completed_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    stream_alt_setting = 0;

    uvc_reset_params(&vs_probe);
    uvc_reset_params(&vs_commit);

    /* Initialize UVC device handle */
    memset(&uvc_handle, 0, sizeof(uvc_handle));
    uvc_handle.usbd_handle = h;
    uvc_handle.ctrl_itf_num = 0;
    uvc_handle.set_itf_cb = uvc_set_itf_cb;
    uvc_handle.get_itf_cb = uvc_get_itf_cb;
    uvc_handle.set_cur_cb = uvc_set_cur;
    uvc_handle.get_cur_cb = uvc_get_cur;
    uvc_handle.get_min_cb = uvc_get_min;
    uvc_handle.get_max_cb = uvc_get_max;
    uvc_handle.get_def_cb = uvc_get_def;
    uvc_handle.get_len_cb = uvc_get_len;
    uvc_handle.get_info_cb = uvc_get_info;
    uvc_handle.write_comp_cb = uvc_write_comp_cb;
    assert(uvcd_drv_open(&uvc_handle));
    assert(uvcd_drv_stream_interface_append(&uvc_handle, STREAM_ITF_NUM));
    assert(uvcd_drv_stream_endpoint_append(&uvc_handle, STREAM_ENDP_DESC));
}

int main(void)
{
    board_init();

    usbd_handle = board_usb_init(USBD_INDEX, USB_MODE_DEVICE);
    assert(usbd_handle != NULL);

    assert(usbd_register_event_callback(usbd_handle, USBD_EVENT_ENUM_COMPLETED, enum_completed_event_cb));
    assert(usbd_drv_open(usbd_handle, USB_SPEED_HIGH, false, get_stand_desc_cb));

    while (1);

    return 0;
}
