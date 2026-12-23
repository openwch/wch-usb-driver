/********************************** (C) COPYRIGHT *******************************
* File Name          : uvch.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB UVC host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "UVCH"

/* @include */
#include "usb_driver.h"
#include "host/usbh_driver_private.h"

#ifdef USB_CLASS_UVCH_DRIVER_EN

/* @define */
#ifndef UVCH_HANDLE_POOL_SIZE
#define UVCH_HANDLE_POOL_SIZE 1
#endif

#ifndef UVCH_MAX_STREAM_ITF_COUNT
#define UVCH_MAX_STREAM_ITF_COUNT 2
#endif

#ifndef UVCH_MAX_STREAM_ALT_SETTING_COUNT
#define UVCH_MAX_STREAM_ALT_SETTING_COUNT 2
#endif

#define CTRL_XFER_TIMEOUT          100
#define SUPPORTED_PROTOCOL_VERSION 0x0150
#define ELEMENT_MAX_DEPTH          16
#define ELEMENT_MAX_COUNT          256

/* @enum */
typedef enum
{
    ENUM_STAGE_IDLE,
    ENUM_STAGE_CLOSE_INTERFACE,
    ENUM_STAGE_ENUM_FAILED,
    ENUM_STAGE_END,
} enum_stage_t;

typedef enum
{
    REQ_STAGE_IDLE,
    REQ_STAGE_SET_ALT,
    REQ_STAGE_SET_ALT_BUSY,
} req_stage_t;

/* @struct */
typedef struct
{
    const usb_desc_interface_t *itf;
    const usb_desc_endpoint_t *ep;
} uvch_stream_alt_setting_t;

typedef struct uvch_stream_handle
{
    uvch_handle_t *uvc;

    /* Stream interface information */
    uint8_t itf_num;
    uint8_t terminal_link;
    uint8_t alt_count;
    uvch_stream_alt_setting_t alt_settings[UVCH_MAX_STREAM_ALT_SETTING_COUNT];

    /* Run-time context */
    uint8_t req_stage;
    uint8_t req_alt;
    bool req_rollback;
    const uvch_stream_alt_setting_t *cur_alt;
    uvch_stream_ctrl_cb ctrl_cb;
    uvch_stream_xfer_cb xfer_cb;
} uvch_stream_handle_t;

typedef struct uvch_handle
{
    struct uvch_handle *next;
    usbh_device_t *dev;

    /* UVC interface information */
    const usb_desc_interface_t *ctrl_itf;

    /* Run-time context */
    uint8_t enum_stage;
    uint8_t cur_stream;
    uint8_t stream_count;
    uvch_stream_handle_t streams[UVCH_MAX_STREAM_ITF_COUNT];
    __attribute__((aligned(4))) uint8_t ctrl_buf[64];
} uvch_handle_t;

/* @global */
static uvch_handle_t *uvc_list = NULL;
static uvch_handle_t handle_pool[UVCH_HANDLE_POOL_SIZE] = {0};

/* @function declarations */
static bool uvc_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len);
static bool uvc_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num);
static void uvc_drv_stream_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);

static const usbh_drv_info_t uvc_drv_info = {
    .vid = 0x0000,
    .pid = 0x0000,
    .dev_class = 0x00,
    .dev_subclass = 0x00,
    .dev_protocol = 0x00,
    .itf_class = USB_CLASS_VIDEO,
    .itf_subclass = UVC_SUBCLASS_VIDEO_CONTROL,
    .itf_protocol = 0x00,
    .match_bitmap = (USBH_DRV_MATCH_ITF_CLASS | USBH_DRV_MATCH_ITF_SUBCLASS),
    .bind = uvc_drv_bind_cb,
    .unbind = uvc_drv_unbind_cb,
};

static void enum_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    uvch_handle_t *uvc = (uvch_handle_t *)handle;
    if (!rst)
    {
        USB_LOGE("Handle %p: Enumeration control transfer failed at stage %d", uvc, uvc->enum_stage);
        uvc->enum_stage = ENUM_STAGE_ENUM_FAILED;
        return;
    }

    switch (uvc->enum_stage)
    {
    case ENUM_STAGE_CLOSE_INTERFACE:
    {
        USB_LOGI("Handle %p: Closing interface %d", uvc, uvc->streams[uvc->cur_stream].itf_num);
        uvc->cur_stream++;
        if (uvc->cur_stream < uvc->stream_count)
        {
            usb_setup_t *request = &uvc->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_STANDARD, USB_REQ_RCPT_INTERFACE);
            request->bRequest = USB_REQ_SET_INTERFACE;
            request->wValue = 0;
            request->wIndex = uvc->streams[uvc->cur_stream].itf_num;
            request->wLength = 0;
            usbh_ctrl_xfer(uvc->dev, uvc, request, NULL, CTRL_XFER_TIMEOUT, enum_ctrl_xfer_cb);
        }
        else
        {
            uvc->enum_stage = ENUM_STAGE_END;
            USB_LOGI("Handle %p: Enumeration completed", uvc);
        }
        break;
    }
    }
}

static void uvc_enum_task(uvch_handle_t *uvc)
{
    switch (uvc->enum_stage)
    {
    case ENUM_STAGE_IDLE:
    {
        if (usbh_is_ctrl_xfering(uvc->dev)) return;
        uvc->cur_stream = 0;
        uvc->enum_stage = ENUM_STAGE_CLOSE_INTERFACE;
        usb_setup_t *request = &uvc->dev->ctrl_setup;
        request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_STANDARD, USB_REQ_RCPT_INTERFACE);
        request->bRequest = USB_REQ_SET_INTERFACE;
        request->wValue = 0;
        request->wIndex = uvc->streams[uvc->cur_stream].itf_num;
        request->wLength = 0;
        usbh_ctrl_xfer(uvc->dev, uvc, request, NULL, CTRL_XFER_TIMEOUT, enum_ctrl_xfer_cb);
        break;
    }

    case ENUM_STAGE_ENUM_FAILED:
        uvc->enum_stage = ENUM_STAGE_END;
        uvc_drv_unbind_cb(uvc->dev, uvc->ctrl_itf->bInterfaceNumber);
        break;
    }
}

static const uvch_stream_alt_setting_t *stream_alt_find(const uvch_stream_handle_t *stream, uint8_t alt_setting)
{
    for (size_t i = 0; i < stream->alt_count; i++)
    {
        if (stream->alt_settings[i].itf->bAlternateSetting == alt_setting) return &stream->alt_settings[i];
    }
    return NULL;
}

static void stream_endp_close(uvch_stream_handle_t *stream)
{
    if (stream->cur_alt)
    {
        usbh_endp_close(stream->uvc->dev, stream->cur_alt->ep->bEndpointAddress);
        stream->cur_alt = NULL;
    }
}

static bool stream_endp_open(uvch_stream_handle_t *stream, const uvch_stream_alt_setting_t *alt)
{
    if (!usbh_endp_open(stream->uvc->dev, stream, alt->ep, uvc_drv_stream_read_cb)) return false;
    stream->cur_alt = alt;
    return true;
}

static void run_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    uvch_stream_handle_t *stream = (uvch_stream_handle_t *)handle;

    if (!rst)
    {
        USB_LOGW("Handle %p: Failed to set stream interface %d alternate setting %d", stream->uvc, stream->itf_num,
                 stream->req_alt);
        stream->req_rollback = false;
        stream->req_stage = REQ_STAGE_IDLE;
        if (stream->ctrl_cb)
        {
            stream->ctrl_cb(stream, rst);
        }
        return;
    }

    /* The data endpoint of the previous alternate setting is no longer valid */
    stream_endp_close(stream);
    if (stream->req_alt != 0 && !stream_endp_open(stream, stream_alt_find(stream, stream->req_alt)))
    {
        USB_LOGE("Handle %p: Failed to open stream interface %d endpoint, fall back to alternate setting 0",
                 stream->uvc, stream->itf_num);
        if (!stream->req_rollback)
        {
            stream->req_rollback = true;
            stream->req_alt = 0;
            stream->req_stage = REQ_STAGE_SET_ALT;
            return;
        }
        rst = false;
    }
    else if (stream->req_alt != 0)
    {
        USB_LOGI("Handle %p: Stream interface %d alternate setting %d selected", stream->uvc, stream->itf_num,
                 stream->req_alt);
    }
    else
    {
        USB_LOGI("Handle %p: Stream interface %d closed", stream->uvc, stream->itf_num);
    }

    if (stream->req_rollback)
    {
        stream->req_rollback = false;
        rst = false;
    }
    stream->req_stage = REQ_STAGE_IDLE;
    if (stream->ctrl_cb)
    {
        stream->ctrl_cb(stream, rst);
    }
}

static void uvc_run_task(uvch_handle_t *uvc)
{
    for (size_t i = 0; i < uvc->stream_count; i++)
    {
        uvch_stream_handle_t *stream = &uvc->streams[i];
        if (stream->req_stage != REQ_STAGE_SET_ALT) continue;
        if (usbh_is_ctrl_xfering(uvc->dev)) return;

        usb_setup_t *request = &uvc->dev->ctrl_setup;
        stream->req_stage = REQ_STAGE_SET_ALT_BUSY;
        request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_STANDARD, USB_REQ_RCPT_INTERFACE);
        request->bRequest = USB_REQ_SET_INTERFACE;
        request->wValue = stream->req_alt;
        request->wIndex = stream->itf_num;
        request->wLength = 0;
        usbh_ctrl_xfer(uvc->dev, stream, request, NULL, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
    }
}

void uvch_drv_task(void)
{
    uvch_handle_t *uvc = uvc_list;
    while (uvc)
    {
        uvch_handle_t *next = uvc->next;
        if (!uvc->dev->suspended)
        {
            if (uvc->enum_stage < ENUM_STAGE_END)
            {
                uvc_enum_task(uvc);
            }
            else
            {
                uvc_run_task(uvc);
            }
        }
        uvc = next;
    }
}

bool uvch_drv_open(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_register_driver(h, &uvc_drv_info);
}

bool uvch_drv_close(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_unregister_driver(h, &uvc_drv_info);
}

size_t uvch_get_count(void)
{
    size_t count = 0;
    uvch_handle_t *uvc = uvc_list;
    while (uvc)
    {
        if (uvc->enum_stage >= ENUM_STAGE_END) count++;
        uvc = uvc->next;
    }
    return count;
}

uvch_handle_t *uvch_get_handle(size_t index)
{
    size_t i = 0;
    uvch_handle_t *uvc = uvc_list;
    while (uvc)
    {
        if (uvc->enum_stage >= ENUM_STAGE_END)
        {
            if (i == index) return uvc;
            i++;
        }
        uvc = uvc->next;
    }
    return NULL;
}

size_t uvch_get_stream_count(uvch_handle_t *uvc)
{
    if (!uvc || uvc->enum_stage < ENUM_STAGE_END) return 0;
    return uvc->stream_count;
}

uvch_stream_handle_t *uvch_get_stream_handle(uvch_handle_t *uvc, size_t index)
{
    if (!uvc || uvc->enum_stage < ENUM_STAGE_END || index >= uvc->stream_count) return NULL;
    return &uvc->streams[index];
}

bool uvch_stream_get_info(uvch_stream_handle_t *stream, uvch_stream_info_t *info)
{
    if (!stream || !info) return false;

    memset(info, 0, sizeof(uvch_stream_info_t));
    info->itf_num = stream->itf_num;
    info->terminal_link = stream->terminal_link;
    info->alt_count = stream->alt_count;
    info->cur_alt = stream->cur_alt ? stream->cur_alt->itf->bAlternateSetting : 0;
    return true;
}

bool uvch_stream_get_alt_info(uvch_stream_handle_t *stream, size_t index, uvch_stream_alt_info_t *info)
{
    if (!stream || !info || index >= stream->alt_count) return false;

    const uvch_stream_alt_setting_t *alt = &stream->alt_settings[index];
    memset(info, 0, sizeof(uvch_stream_alt_info_t));
    info->alt_setting = alt->itf->bAlternateSetting;
    info->endp_addr = alt->ep->bEndpointAddress;
    info->endp_type = USB_ENDP_GET_TYPE(alt->ep->bmAttributes);
    info->interval = alt->ep->bInterval;
    info->max_packet_size = USB_ENDP_GET_MPS(alt->ep->wMaxPacketSize);
    return true;
}

bool uvch_stream_set_alt_setting(uvch_stream_handle_t *stream, uint8_t alt_setting, uvch_stream_ctrl_cb cb)
{
    if (!stream || stream->req_stage != REQ_STAGE_IDLE) return false;
    if (alt_setting != 0 && !stream_alt_find(stream, alt_setting)) return false;

    stream->ctrl_cb = cb;
    stream->req_alt = alt_setting;
    stream->req_rollback = false;
    stream->req_stage = REQ_STAGE_SET_ALT;
    return true;
}

bool uvch_stream_capture(uvch_stream_handle_t *stream, void *buf, size_t size, uvch_stream_xfer_cb cb)
{
    if (!stream || !buf || !size || !stream->cur_alt || stream->req_stage != REQ_STAGE_IDLE) return false;

    const usb_desc_endpoint_t *ep = stream->cur_alt->ep;
    uint8_t endp = ep->bEndpointAddress;
    /* Isochronous transfers are scheduled per packet, so the buffer must hold at least one packet */
    if (USB_ENDP_GET_TYPE(ep->bmAttributes) == USB_ENDP_TYPE_ISOC && size < USB_ENDP_GET_MPS(ep->wMaxPacketSize))
        return false;
    if (usbh_is_endp_xfering(stream->uvc->dev, endp)) return false;

    stream->xfer_cb = cb;
    return usbh_endp_read(stream->uvc->dev, endp, buf, size, 0);
}

static bool element_parse(const uvc_desc_vc_header_t *header, const uint8_t **elements)
{
    const uint8_t *curr = (const uint8_t *)header + header->bLength;
    const uint8_t *end = (const uint8_t *)header + header->wTotalLength;

    while (curr < end)
    {
        if (curr[0] < 4) return false;
        if (curr[1] != USB_DESC_CS_INTERFACE) return false;
        if (curr[2] != UVC_VC_DESC_INPUT_TERMINAL && curr[2] != UVC_VC_DESC_OUTPUT_TERMINAL &&
            curr[2] != UVC_VC_DESC_SELECTOR_UNIT && curr[2] != UVC_VC_DESC_PROCESSING_UNIT &&
            curr[2] != UVC_VC_DESC_EXTENSION_UNIT && curr[2] != UVC_VC_DESC_ENCODING_UNIT)
            return false;
        if (elements[curr[3]]) return false;
        elements[curr[3]] = (const uint8_t *)curr;
        curr += curr[0];
    }
    return curr == end;
}

static bool recursive_check(const uint8_t **elems, const uint8_t *curr, uint8_t depth)
{
    if (!curr || depth > ELEMENT_MAX_DEPTH) return false;

    switch (curr[2])
    {
    case UVC_VC_DESC_INPUT_TERMINAL:
    {
        const uvc_desc_vc_input_terminal_t *input = (const uvc_desc_vc_input_terminal_t *)curr;
        if (input->bLength != sizeof(uvc_desc_vc_camera_terminal_t)) return false;
        return true;
    }
    case UVC_VC_DESC_OUTPUT_TERMINAL:
    {
        const uvc_desc_vc_output_terminal_t *output = (const uvc_desc_vc_output_terminal_t *)curr;
        if (output->bLength != sizeof(uvc_desc_vc_output_terminal_t)) return false;
        return recursive_check(elems, elems[output->bSourceID], depth + 1);
    }
    case UVC_VC_DESC_SELECTOR_UNIT:
    {
        const uvc_desc_vc_selector_unit_t *select = (const uvc_desc_vc_selector_unit_t *)curr;
        if (!select->bNrInPins) return false;
        if (select->bLength != sizeof(uvc_desc_vc_selector_unit_t) + select->bNrInPins) return false;
        for (size_t i = 0; i < select->bNrInPins; i++)
        {
            if (!recursive_check(elems, elems[curr[5 + i]], depth + 1)) return false;
        }
        return true;
    }
    case UVC_VC_DESC_PROCESSING_UNIT:
    {
        const uvc_desc_vc_processing_unit_t *processing = (const uvc_desc_vc_processing_unit_t *)curr;
        if (processing->bLength != sizeof(uvc_desc_vc_processing_unit_t)) return false;
        return recursive_check(elems, elems[processing->bSourceID], depth + 1);
    }
    case UVC_VC_DESC_EXTENSION_UNIT:
    {
        const uvc_desc_vc_extension_unit_t *extension = (const uvc_desc_vc_extension_unit_t *)curr;
        if (!extension->bNrInPins) return false;
        for (size_t i = 0; i < extension->bNrInPins; i++)
        {
            if (!recursive_check(elems, elems[curr[22 + i]], depth + 1)) return false;
        }
        return true;
    }
    case UVC_VC_DESC_ENCODING_UNIT:
    {
        const uvc_desc_vc_encoding_unit_t *encoding = (const uvc_desc_vc_encoding_unit_t *)curr;
        if (encoding->bLength != sizeof(uvc_desc_vc_encoding_unit_t)) return false;
        return recursive_check(elems, elems[encoding->bSourceID], depth + 1);
    }
    }
    return false;
}

static bool topology_check(const uint8_t **elems)
{
    for (size_t i = 1; i < ELEMENT_MAX_COUNT; i++)
    {
        if (elems[i] && ((const uint8_t *)elems[i])[2] == UVC_VC_DESC_OUTPUT_TERMINAL)
        {
            if (!recursive_check(elems, elems[i], 0))
            {
                return false;
            }
        }
    }
    return true;
}

static bool stream_alt_commit(uvch_stream_handle_t *stream, const uvch_stream_alt_setting_t *alt,
                              const uvc_desc_vs_input_header_t *header)
{
    if (!alt->ep || !header) return false;
    if (stream_alt_find(stream, alt->itf->bAlternateSetting)) return false;

    /* The streaming endpoint is an IN isochronous or bulk endpoint, and it is the one named by the input header */
    const usb_desc_endpoint_t *ep = alt->ep;
    if (!USB_ENDP_DIR(ep->bEndpointAddress)) return false;
    uint8_t type = USB_ENDP_GET_TYPE(ep->bmAttributes);
    if (type != USB_ENDP_TYPE_ISOC && type != USB_ENDP_TYPE_BULK) return false;
    if (ep->bEndpointAddress != header->bEndpointAddress) return false;

    if (stream->alt_count >= USB_ARRAY_SIZE(stream->alt_settings))
    {
        USB_LOGW("Stream interface %d: Alternate setting %d ignored, too many alternate settings", stream->itf_num,
                 alt->itf->bAlternateSetting);
        return true;
    }
    stream->alt_settings[stream->alt_count] = *alt;
    stream->alt_count++;
    return true;
}

static bool stream_parse(usbh_device_t *dev, uvch_stream_handle_t *stream, const uint8_t **elems, bool *usable)
{
    bool has_alt0 = false;
    bool has_format = false;
    bool in_itf = false;
    bool in_alt = false;
    const uvc_desc_vs_input_header_t *header = NULL;
    uvch_stream_alt_setting_t alt = {0};

    const uint8_t *curr = (const uint8_t *)dev->config_desc;
    const uint8_t *end = curr + ((const usb_desc_config_t *)dev->config_desc)->wTotalLength;
    while (curr < end)
    {
        uint8_t len = curr[0];
        uint8_t type = curr[1];

        switch (type)
        {
        case USB_DESC_INTERFACE:
        {
            if (in_alt)
            {
                if (!stream_alt_commit(stream, &alt, header)) return false;
                in_alt = false;
            }

            const usb_desc_interface_t *itf = (const usb_desc_interface_t *)curr;
            in_itf = (itf->bInterfaceNumber == stream->itf_num);
            if (!in_itf) break;

            if (itf->bInterfaceClass != USB_CLASS_VIDEO || itf->bInterfaceSubClass != UVC_SUBCLASS_VIDEO_STREAMING ||
                (itf->bInterfaceProtocol != UVC_PROTOCOL_UNDEFINED && itf->bInterfaceProtocol != UVC_PROTOCOL_15))
                return false;

            if (itf->bAlternateSetting == 0)
            {
                /* The zero bandwidth alternate setting has no endpoint */
                if (itf->bNumEndpoints != 0) return false;
                has_alt0 = true;
            }
            else
            {
                if (itf->bNumEndpoints != 1) return false;
                memset(&alt, 0, sizeof(alt));
                alt.itf = itf;
                in_alt = true;
            }
            break;
        }
        case USB_DESC_CS_INTERFACE:
        {
            /* Class-specific descriptors of the streaming interface follow its zero bandwidth alternate setting */
            if (!in_itf || in_alt) break;
            uint8_t sub_type = curr[2];
            if (sub_type == UVC_VS_DESC_INPUT_HEADER)
            {
                if (header || len < sizeof(uvc_desc_vs_input_header_t)) return false;

                /* The stream shall be linked to a USB streaming output terminal */
                const uint8_t *term = elems[((const uvc_desc_vs_input_header_t *)curr)->bTerminalLink];
                if (!term || term[2] != UVC_VC_DESC_OUTPUT_TERMINAL) return false;
                if (((const uvc_desc_vc_output_terminal_t *)term)->wTerminalType != UVC_USB_TERMINAL_TYPE_STREAMING)
                    return false;

                header = (const uvc_desc_vs_input_header_t *)curr;
                stream->terminal_link = header->bTerminalLink;
            }
            else if (sub_type == UVC_VS_DESC_FORMAT_UNCOMPRESSED || sub_type == UVC_VS_DESC_FORMAT_MJPEG)
            {
                has_format = true;
            }
            break;
        }
        case USB_DESC_ENDPOINT:
        {
            if (!in_alt) break;
            if (alt.ep) return false;
            alt.ep = (const usb_desc_endpoint_t *)curr;
            break;
        }
        }
        curr += len;
    }

    if (in_alt && !stream_alt_commit(stream, &alt, header)) return false;

    if (!has_alt0 || !header) return false;
    *usable = stream->alt_count > 0 && has_format;
    return true;
}

static uvch_handle_t *handle_alloc(void)
{
    for (size_t i = 0; i < USB_ARRAY_SIZE(handle_pool); i++)
    {
        uvch_handle_t *uvc = &handle_pool[i];
        if (uvc->dev == NULL)
        {
            memset(uvc, 0, sizeof(uvch_handle_t));
            return uvc;
        }
    }
    return NULL;
}

static bool uvc_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len)
{
    if (!dev || dev->speed == USB_SPEED_LOW || !desc || len == 0) return false;

    const usb_desc_interface_t *ctrl_itf = NULL;
    const uvc_desc_vc_header_t *header_desc = NULL;

    const uint8_t *curr = (const uint8_t *)desc;
    const uint8_t *end = curr + len;

    while (curr < end)
    {
        uint8_t len = curr[0];
        uint8_t type = curr[1];

        if (type == USB_DESC_INTERFACE)
        {
            ctrl_itf = (const usb_desc_interface_t *)curr;
            if (ctrl_itf->bAlternateSetting != 0 || ctrl_itf->bNumEndpoints > 1) return false;
        }
        else if (type == USB_DESC_CS_INTERFACE)
        {
            header_desc = (const uvc_desc_vc_header_t *)curr;
            if (curr + sizeof(uvc_desc_vc_header_t) > end || header_desc->bDescriptorSubType != UVC_VC_DESC_HEADER)
                return false;
            if (header_desc->bcdUVC != SUPPORTED_PROTOCOL_VERSION || header_desc->bInCollection == 0) return false;
            if (header_desc->bLength != sizeof(uvc_desc_vc_header_t) + header_desc->bInCollection) return false;
            if (header_desc->wTotalLength < header_desc->bLength || curr + header_desc->wTotalLength > end)
                return false;
            break;
        }
        curr += len;
    }

    if (!ctrl_itf || !header_desc) return false;

    const uint8_t *elements[ELEMENT_MAX_COUNT] = {0};
    if (!element_parse(header_desc, elements) || !topology_check(elements))
    {
        USB_LOGE("Handle %p: Invalid VideoControl topology", dev);
        return false;
    }

    size_t stream_count = 0;
    uvch_stream_handle_t streams[UVCH_MAX_STREAM_ITF_COUNT] = {0};
    for (size_t i = 0; i < header_desc->bInCollection; i++)
    {
        uint8_t itf_num = header_desc->baInterfaceNr[i];
        if (stream_count >= USB_ARRAY_SIZE(streams))
        {
            USB_LOGW("Handle %p: Stream interface %d ignored, too many stream interfaces", dev, itf_num);
            continue;
        }

        uvch_stream_handle_t *stream = &streams[stream_count];
        memset(stream, 0, sizeof(uvch_stream_handle_t));
        stream->itf_num = itf_num;
        bool duplicate = false;
        for (size_t j = 0; j < stream_count; j++)
        {
            if (streams[j].itf_num == itf_num)
            {
                USB_LOGE("Handle %p: Duplicate stream interface %d", dev, itf_num);
                duplicate = true;
                break;
            }
        }
        if (duplicate) continue;

        bool usable = false;
        if (!stream_parse(dev, stream, elements, &usable))
        {
            USB_LOGE("Handle %p: Failed to parse stream interface %d", dev, itf_num);
            return false;
        }

        if (usable)
        {
            stream_count++;
        }
        else
        {
            USB_LOGW("Handle %p: Stream interface %d has no supported format", dev, itf_num);
        }
    }
    if (stream_count == 0)
    {
        USB_LOGE("Handle %p: No usable stream interface", dev);
        return false;
    }

    /* Allocate and initialize a new uvc handle */
    uvch_handle_t *uvc = handle_alloc();
    if (!uvc)
    {
        USB_LOGE("Handle %p: Failed to allocate uvc handle", dev);
        return false;
    }

    uvc->dev = dev;
    uvc->ctrl_itf = ctrl_itf;
    uvc->stream_count = stream_count;
    for (size_t i = 0; i < stream_count; i++)
    {
        streams[i].uvc = uvc;
        memcpy(&uvc->streams[i], &streams[i], sizeof(uvch_stream_handle_t));
    }
    usb_list_append((void **)&uvc_list, uvc);
    return true;
}

static bool uvc_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num)
{
    uvch_handle_t *uvc = uvc_list;
    while (uvc)
    {
        uvch_handle_t *next = uvc->next;
        if (uvc->dev == dev && (itf_num == USBH_DRV_ALL_INTERFACE || uvc->ctrl_itf->bInterfaceNumber == itf_num))
        {
            for (size_t i = 0; i < uvc->stream_count; i++)
            {
                stream_endp_close(&uvc->streams[i]);
            }
            usb_list_remove((void **)&uvc_list, uvc);
            memset(uvc, 0, sizeof(uvch_handle_t));
        }
        uvc = next;
    }
    return true;
}

static void uvc_drv_stream_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    uvch_stream_handle_t *stream = (uvch_stream_handle_t *)handle;
    if (!rst || !stream || !stream->cur_alt) return;
    if (stream->xfer_cb)
    {
        stream->xfer_cb(stream, (void *)buf, len);
    }
}

#endif // USB_CLASS_UVCH_DRIVER_EN
