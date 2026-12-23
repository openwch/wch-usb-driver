/********************************** (C) COPYRIGHT *******************************
* File Name          : hidh.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB HID host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "HIDH"

/* @include */
#include "usb_driver.h"
#include "host/usbh_driver_private.h"

#ifdef USB_CLASS_HIDH_DRIVER_EN

/* @define */
#ifndef HIDH_HANDLE_POOL_SIZE
#define HIDH_HANDLE_POOL_SIZE 1
#endif

#ifndef HIDH_REPORT_DESC_BUF_SIZE
#define HIDH_REPORT_DESC_BUF_SIZE 512
#endif

#define CTRL_XFER_TIMEOUT          100
#define SUPPORTED_PROTOCOL_VERSION 0x0111

/* @enum */
typedef enum
{
    ENUM_STAGE_IDLE,
    ENUM_STAGE_SET_IDLE,
    ENUM_STAGE_GET_DESC,
    ENUM_STAGE_ENUM_FAILED,
    ENUM_STAGE_END,
} enum_stage_t;

/* @struct */

typedef struct hidh_handle
{
    struct hidh_handle *next;
    usbh_device_t *dev;

    /* HID interface information */
    const usb_desc_interface_t *itf_desc;
    const hid_desc_hid_t *hid_desc;
    const usb_desc_endpoint_t *in_ep;
    const usb_desc_endpoint_t *out_ep;
    size_t report_desc_len;
    hidh_get_report_cb get_report_cb;
    hidh_set_report_cb set_report_cb;
    __attribute__((aligned(4))) uint8_t report_desc_buf[HIDH_REPORT_DESC_BUF_SIZE];

    /* Run-time context */
    uint8_t enum_stage;
} hidh_handle_t;

/* @global */
static hidh_handle_t *hid_list = NULL;
static hidh_handle_t handle_pool[HIDH_HANDLE_POOL_SIZE] = {0};

/* @function declarations */
static bool hid_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len);
static bool hid_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num);
static void hid_drv_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);
static void hid_drv_write_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);

static const usbh_drv_info_t hid_drv_info = {
    .vid = 0x0000,
    .pid = 0x0000,
    .dev_class = 0x00,
    .dev_subclass = 0x00,
    .dev_protocol = 0x00,
    .itf_class = USB_CLASS_HID,
    .itf_subclass = 0x00,
    .itf_protocol = 0x00,
    .match_bitmap = USBH_DRV_MATCH_ITF_CLASS,
    .bind = hid_drv_bind_cb,
    .unbind = hid_drv_unbind_cb,
};

static void enum_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    hidh_handle_t *hid = (hidh_handle_t *)handle;
    if (!rst && hid->enum_stage != ENUM_STAGE_SET_IDLE)
    {
        USB_LOGE("Handle %p: Enumeration control transfer failed at stage %d", hid, hid->enum_stage);
        hid->enum_stage = ENUM_STAGE_ENUM_FAILED;
        return;
    }

    switch (hid->enum_stage)
    {
    case ENUM_STAGE_SET_IDLE:
    {
        hid->enum_stage = ENUM_STAGE_GET_DESC;
        USB_LOGI("Handle %p: SET_IDLE", hid);
        for (size_t i = 0; i < hid->hid_desc->bNumDescriptors; i++)
        {
            if (hid->hid_desc->descriptor[i].bReportType == HID_DESC_REPORT)
            {
                if (hid->hid_desc->descriptor[i].wReportLength > sizeof(hid->report_desc_buf)) break;

                /* Get only the first report descriptor */
                usb_setup_t *request = &hid->dev->ctrl_setup;
                request->bmRequestType = USB_SET_REQ(USB_DIR_IN, USB_REQ_TYPE_STANDARD, USB_REQ_RCPT_INTERFACE);
                request->bRequest = USB_REQ_GET_DESCRIPTOR;
                request->wValue = hid->hid_desc->descriptor[i].bReportType << 8;
                request->wIndex = hid->itf_desc->bInterfaceNumber;
                request->wLength = hid->hid_desc->descriptor[i].wReportLength;
                usbh_ctrl_xfer(hid->dev, hid, request, &hid->report_desc_buf, CTRL_XFER_TIMEOUT, enum_ctrl_xfer_cb);
                return;
            }
        }
        hid->enum_stage = ENUM_STAGE_ENUM_FAILED;
        USB_LOGE("Handle %p: No report descriptor found", hid);
        break;
    }
    case ENUM_STAGE_GET_DESC:
        if (len != setup->wLength)
        {
            hid->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Get descriptor failed: expected length %d, got %d", hid, setup->wLength, len);
            break;
        }

        hid->report_desc_len = len;
        if (hid->in_ep && !usbh_endp_open(hid->dev, hid, hid->in_ep, hid_drv_read_cb))
        {
            hid->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Failed to open IN endpoint", hid);
            break;
        }

        if (hid->out_ep && !usbh_endp_open(hid->dev, hid, hid->out_ep, hid_drv_write_cb))
        {
            hid->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Failed to open OUT endpoint", hid);
            if (hid->in_ep) usbh_endp_close(hid->dev, hid->in_ep->bEndpointAddress);
            break;
        }

        hid->enum_stage = ENUM_STAGE_END;
        USB_LOGI("Handle %p: Enumeration completed", hid);
        break;
    }
}

static void hid_enum_task(hidh_handle_t *hid)
{
    switch (hid->enum_stage)
    {
    case ENUM_STAGE_IDLE:
    {
        if (usbh_is_ctrl_xfering(hid->dev)) return;
        hid->enum_stage = ENUM_STAGE_SET_IDLE;
        usb_setup_t *request = &hid->dev->ctrl_setup;
        request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
        request->bRequest = HID_REQ_SET_IDLE;
        request->wValue = 0;
        request->wIndex = hid->itf_desc->bInterfaceNumber;
        request->wLength = 0;
        usbh_ctrl_xfer(hid->dev, hid, request, NULL, CTRL_XFER_TIMEOUT, enum_ctrl_xfer_cb);
        break;
    }

    case ENUM_STAGE_ENUM_FAILED:
        hid->enum_stage = ENUM_STAGE_END;
        hid_drv_unbind_cb(hid->dev, hid->itf_desc->bInterfaceNumber);
        break;
    }
}

static void run_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    hidh_handle_t *hid = (hidh_handle_t *)handle;
    if (setup->bRequest == HID_REQ_GET_REPORT)
    {
        if (hid->get_report_cb)
        {
            hid->get_report_cb(hid, rst, (void *)buf, len);
        }
    }
    else
    {
        if (hid->set_report_cb)
        {
            hid->set_report_cb(hid, rst, (void *)buf, len);
        }
    }
}

void hidh_drv_task(void)
{
    hidh_handle_t *hid = hid_list;
    while (hid)
    {
        hidh_handle_t *next = hid->next;
        if (!hid->dev->suspended)
        {
            if (hid->enum_stage < ENUM_STAGE_END)
            {
                hid_enum_task(hid);
                break;
            }
        }
        hid = next;
    }
}

bool hidh_drv_open(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_register_driver(h, &hid_drv_info);
}

bool hidh_drv_close(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_unregister_driver(h, &hid_drv_info);
}

size_t hidh_get_count(void)
{
    size_t count = 0;
    hidh_handle_t *hid = hid_list;
    while (hid)
    {
        if (hid->enum_stage >= ENUM_STAGE_END) count++;
        hid = hid->next;
    }
    return count;
}

hidh_handle_t *hidh_get_handle(size_t index)
{
    size_t i = 0;
    hidh_handle_t *hid = hid_list;
    while (hid)
    {
        if (hid->enum_stage >= ENUM_STAGE_END)
        {
            if (i == index) return hid;
            i++;
        }
        hid = hid->next;
    }
    return NULL;
}

const uint8_t *hidh_get_report_desc(hidh_handle_t *hid, size_t *len)
{
    if (!hid || !len) return NULL;
    *len = hid->report_desc_len;
    return hid->report_desc_buf;
}

bool hidh_get_report(hidh_handle_t *hid, uint8_t report_id, void *buf, size_t len, uint32_t timeout,
                     hidh_get_report_cb cb)
{
    if (!hid || !buf || len == 0) return false;
    if (hid->in_ep)
    {
        if (!usbh_is_endp_xfering(hid->dev, hid->in_ep->bEndpointAddress))
        {
            hid->get_report_cb = cb;
            return usbh_endp_read(hid->dev, hid->in_ep->bEndpointAddress, buf, len, timeout);
        }
    }
    else
    {
        if (!usbh_is_ctrl_xfering(hid->dev))
        {
            hid->get_report_cb = cb;
            usb_setup_t *request = &hid->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_IN, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
            request->bRequest = HID_REQ_GET_REPORT;
            request->wValue = (HID_REPORT_TYPE_INPUT << 8) | report_id;
            request->wIndex = hid->itf_desc->bInterfaceNumber;
            request->wLength = len;
            return usbh_ctrl_xfer(hid->dev, hid, request, buf, timeout, run_ctrl_xfer_cb);
        }
    }
    return false;
}

bool hidh_set_report(hidh_handle_t *hid, uint8_t report_id, const void *buf, size_t len, uint32_t timeout,
                     hidh_set_report_cb cb)
{
    if (!hid || !buf || len == 0) return false;
    if (hid->out_ep)
    {
        if (!usbh_is_endp_xfering(hid->dev, hid->out_ep->bEndpointAddress))
        {
            hid->set_report_cb = cb;
            return usbh_endp_write(hid->dev, hid->out_ep->bEndpointAddress, buf, len, timeout);
        }
    }
    else
    {
        if (!usbh_is_ctrl_xfering(hid->dev))
        {
            hid->set_report_cb = cb;
            usb_setup_t *request = &hid->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
            request->bRequest = HID_REQ_SET_REPORT;
            request->wValue = (HID_REPORT_TYPE_OUTPUT << 8) | report_id;
            request->wIndex = hid->itf_desc->bInterfaceNumber;
            request->wLength = len;
            return usbh_ctrl_xfer(hid->dev, hid, request, (void *)buf, timeout, run_ctrl_xfer_cb);
        }
    }
    return false;
}

static hidh_handle_t *handle_alloc(void)
{
    for (size_t i = 0; i < USB_ARRAY_SIZE(handle_pool); i++)
    {
        hidh_handle_t *hid = &handle_pool[i];
        if (hid->dev == NULL)
        {
            memset(hid, 0, sizeof(hidh_handle_t));
            return hid;
        }
    }
    return NULL;
}

static bool hid_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len)
{
    if (!dev || !desc || len == 0) return false;

    const usb_desc_interface_t *itf_desc = NULL;
    const hid_desc_hid_t *hid_desc = NULL;
    const usb_desc_endpoint_t *in_ep = NULL;
    const usb_desc_endpoint_t *out_ep = NULL;

    uint8_t endp_count = 0;
    const uint8_t *curr = (const uint8_t *)desc;
    const uint8_t *end = curr + len;

    while (curr < end)
    {
        uint8_t len = curr[0];
        uint8_t type = curr[1];

        switch (type)
        {
        case USB_DESC_INTERFACE:
        {
            const usb_desc_interface_t *curr_itf = (const usb_desc_interface_t *)curr;
            if (curr_itf->bNumEndpoints > 2) return false;
            if (curr_itf->bAlternateSetting != 0) break;
            itf_desc = curr_itf;
            endp_count = curr_itf->bNumEndpoints;
            break;
        }

        case USB_DESC_ENDPOINT:
        {
            const usb_desc_endpoint_t *ep_desc = (const usb_desc_endpoint_t *)curr;
            uint8_t endp_dir = USB_ENDP_DIR(ep_desc->bEndpointAddress);
            uint8_t endp_type = USB_ENDP_GET_TYPE(ep_desc->bmAttributes);
            if (endp_type != USB_ENDP_TYPE_INTR) return false;
            if (!endp_count) break;
            endp_count--;
            const usb_desc_endpoint_t **target_ep = endp_dir ? &in_ep : &out_ep;
            *target_ep = ep_desc;
            break;
        }

        case HID_DESC_HID:
        {
            hid_desc = (const hid_desc_hid_t *)curr;
            if (hid_desc->bcdHID > SUPPORTED_PROTOCOL_VERSION) return false;
            size_t index = 0;
            for (index = 0; index < hid_desc->bNumDescriptors; index++)
            {
                if (hid_desc->descriptor[index].bReportType != HID_DESC_REPORT) continue;
                break;
            }
            /* No report descriptor found */
            if (index >= hid_desc->bNumDescriptors) return false;
        }
        }

        curr += len;
    }

    if (!itf_desc || !hid_desc) return false;

    /* Allocate and initialize a new hid handle */
    hidh_handle_t *hid = handle_alloc();
    if (!hid)
    {
        USB_LOGE("Handle %p: Failed to allocate hid handle", dev);
        return false;
    }

    hid->dev = dev;
    hid->itf_desc = itf_desc;
    hid->hid_desc = hid_desc;
    hid->in_ep = in_ep;
    hid->out_ep = out_ep;
    usb_list_append((void **)&hid_list, hid);
    return true;
}

static bool hid_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num)
{
    hidh_handle_t *hid = hid_list;
    while (hid)
    {
        hidh_handle_t *next = hid->next;
        if (hid->dev == dev && (itf_num == USBH_DRV_ALL_INTERFACE || hid->itf_desc->bInterfaceNumber == itf_num))
        {
            if (hid->in_ep) usbh_endp_close(hid->dev, hid->in_ep->bEndpointAddress);
            if (hid->out_ep) usbh_endp_close(hid->dev, hid->out_ep->bEndpointAddress);
            usb_list_remove((void **)&hid_list, hid);
            memset(hid, 0, sizeof(hidh_handle_t));
        }
        hid = next;
    }
    return true;
}

static void hid_drv_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    hidh_handle_t *hid = (hidh_handle_t *)handle;
    if (hid->get_report_cb)
    {
        hid->get_report_cb(hid, rst, (void *)buf, len);
    }
}

static void hid_drv_write_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    hidh_handle_t *hid = (hidh_handle_t *)handle;
    if (hid->set_report_cb)
    {
        hid->set_report_cb(hid, rst, (void *)buf, len);
    }
}

#endif // USB_CLASS_HIDH_DRIVER_EN
