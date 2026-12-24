/********************************** (C) COPYRIGHT *******************************
* File Name          : ch372h.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB CH372 host vendor driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "CH372H"

/* @include */
#include "usb_driver.h"
#include "host/usbh_driver_private.h"

#ifdef USB_VENDOR_CH372H_DRIVER_EN

/* @define */
#ifndef CH372H_HANDLE_POOL_SIZE
#define CH372H_HANDLE_POOL_SIZE 1
#endif

/* @enum */
typedef enum
{
    ENUM_STAGE_IDLE,
    ENUM_STAGE_OPEN_ENDPOINTS,
    ENUM_STAGE_ENUM_FAILED,
    ENUM_STAGE_END,
} enum_stage_t;

/* @struct */
typedef struct ch372h_handle
{
    struct ch372h_handle *next;
    usbh_device_t *dev;

    /* CH372 interface information */
    const usb_desc_interface_t *itf_desc;
    const usb_desc_endpoint_t *ep_descs[2][USB_MAX_ENDP_NUM];

    /* Run-time context */
    uint8_t enum_stage;
    ch372h_xfer_cb xfer_cbs[2][USB_MAX_ENDP_NUM];
} ch372h_handle_t;

/* @global */
static ch372h_handle_t *ch372_list = NULL;
static ch372h_handle_t handle_pool[CH372H_HANDLE_POOL_SIZE] = {0};

/* @function declarations */
static bool ch372_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len);
static bool ch372_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num);
static void ch372_drv_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);
static void ch372_drv_write_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);

static const usbh_drv_info_t ch372_drv_info = {
    .vid = CH372_VID,
    .pid = CH372_PID,
    .dev_class = 0x00,
    .dev_subclass = 0x00,
    .dev_protocol = 0x00,
    .itf_class = USB_CLASS_VENDOR_SPECIFIC,
    .itf_subclass = 0x00,
    .itf_protocol = 0x00,
    .match_bitmap = (USBH_DRV_MATCH_VID | USBH_DRV_MATCH_PID | USBH_DRV_MATCH_ITF_CLASS),
    .bind = ch372_drv_bind_cb,
    .unbind = ch372_drv_unbind_cb,
};

static void ch372_enum_task(ch372h_handle_t *ch372)
{
    switch (ch372->enum_stage)
    {
    case ENUM_STAGE_IDLE:
        ch372->enum_stage = ENUM_STAGE_OPEN_ENDPOINTS;
        break;

    case ENUM_STAGE_OPEN_ENDPOINTS:
    {
        bool failed = false;
        const usb_desc_endpoint_t *ep_desc;
        for (uint8_t i = 0; i < USB_MAX_ENDP_NUM; i++)
        {
            ep_desc = ch372->ep_descs[USB_DIR_IN][i];
            if (ep_desc && usbh_endp_open(ch372->dev, ch372, ep_desc, ch372_drv_read_cb) == false)
            {
                USB_LOGE("Handle %p: Failed to open IN endpoint %08x", ch372, ep_desc->bEndpointAddress);
                failed = true;
                break;
            }
            ep_desc = ch372->ep_descs[USB_DIR_OUT][i];
            if (ep_desc && usbh_endp_open(ch372->dev, ch372, ep_desc, ch372_drv_write_cb) == false)
            {
                USB_LOGE("Handle %p: Failed to open OUT endpoint %08x", ch372, ep_desc->bEndpointAddress);
                failed = true;
                break;
            }
        }
        if (failed)
        {
            ch372->enum_stage = ENUM_STAGE_ENUM_FAILED;
        }
        else
        {
            ch372->enum_stage = ENUM_STAGE_END;
            USB_LOGI("Handle %p: Enumeration completed", ch372);
        }
        break;
    }

    case ENUM_STAGE_ENUM_FAILED:
        ch372->enum_stage = ENUM_STAGE_END;
        ch372_drv_unbind_cb(ch372->dev, ch372->itf_desc->bInterfaceNumber);
        break;
    }
}

void ch372h_drv_task(void)
{
    ch372h_handle_t *ch372 = ch372_list;
    while (ch372)
    {
        ch372h_handle_t *next = ch372->next;
        if (!ch372->dev->suspended)
        {
            if (ch372->enum_stage < ENUM_STAGE_END)
            {
                ch372_enum_task(ch372);
                break;
            }
        }
        ch372 = next;
    }
}

bool ch372h_drv_open(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_register_driver(h, &ch372_drv_info);
}

bool ch372h_drv_close(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_unregister_driver(h, &ch372_drv_info);
}

size_t ch372h_get_count(void)
{
    size_t count = 0;
    ch372h_handle_t *ch372 = ch372_list;
    while (ch372)
    {
        if (ch372->enum_stage >= ENUM_STAGE_END) count++;
        ch372 = ch372->next;
    }
    return count;
}

ch372h_handle_t *ch372h_get_handle(size_t index)
{
    size_t i = 0;
    ch372h_handle_t *ch372 = ch372_list;
    while (ch372)
    {
        if (ch372->enum_stage >= ENUM_STAGE_END)
        {
            if (i == index) return ch372;
            i++;
        }
        ch372 = ch372->next;
    }
    return NULL;
}

uint8_t ch372h_get_endps(ch372h_handle_t *ch372, usb_endp_t *endps, uint8_t max_endps)
{
    if (!ch372 || !endps || max_endps == 0) return 0;

    uint8_t count = 0;
    for (uint8_t i = 0; i < USB_MAX_ENDP_NUM; i++)
    {
        if (ch372->ep_descs[USB_DIR_IN][i])
        {
            if (count < max_endps)
            {
                endps[count++] = ch372->ep_descs[USB_DIR_IN][i]->bEndpointAddress;
            }
            else
            {
                return count;
            }
        }
        if (ch372->ep_descs[USB_DIR_OUT][i])
        {
            if (count < max_endps)
            {
                endps[count++] = ch372->ep_descs[USB_DIR_OUT][i]->bEndpointAddress;
            }
            else
            {
                return count;
            }
        }
    }
    return count;
}

bool ch372h_read(ch372h_handle_t *ch372, usb_endp_t endp, void *buf, size_t len, uint32_t timeout, ch372h_xfer_cb cb)
{
    if (!ch372 || !buf || len == 0) return false;
    uint8_t endp_num = USB_ENDP_NUM(endp);
    if (!USB_ENDP_DIR(endp) || !endp_num) return false;
    if (!ch372->ep_descs[USB_DIR_IN][endp_num]) return false;
    if (usbh_is_endp_xfering(ch372->dev, endp)) return false;
    ch372->xfer_cbs[USB_DIR_IN][endp_num] = cb;
    return usbh_endp_read(ch372->dev, endp, buf, len, timeout);
}

bool ch372h_write(ch372h_handle_t *ch372, usb_endp_t endp, void *buf, size_t len, uint32_t timeout, ch372h_xfer_cb cb)
{
    if (!ch372 || !buf || len == 0) return false;
    uint8_t endp_num = USB_ENDP_NUM(endp);
    if (USB_ENDP_DIR(endp) || !endp_num) return false;
    if (!ch372->ep_descs[USB_DIR_OUT][endp_num]) return false;
    if (usbh_is_endp_xfering(ch372->dev, endp)) return false;
    ch372->xfer_cbs[USB_DIR_OUT][endp_num] = cb;
    return usbh_endp_write(ch372->dev, endp, buf, len, timeout);
}

static ch372h_handle_t *handle_alloc(void)
{
    for (size_t i = 0; i < USB_ARRAY_SIZE(handle_pool); i++)
    {
        ch372h_handle_t *ch372 = &handle_pool[i];
        if (ch372->dev == NULL)
        {
            memset(ch372, 0, sizeof(ch372h_handle_t));
            return ch372;
        }
    }
    return NULL;
}

static bool ch372_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len)
{
    if (!dev || !desc || len == 0) return false;

    const usb_desc_interface_t *itf_desc = NULL;
    const usb_desc_endpoint_t *ep_descs[2][USB_MAX_ENDP_NUM] = {0};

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
            if (curr_itf->bAlternateSetting != 0) break;
            itf_desc = curr_itf;
            endp_count = curr_itf->bNumEndpoints;
            break;
        }

        case USB_DESC_ENDPOINT:
        {
            const usb_desc_endpoint_t *ep_desc = (const usb_desc_endpoint_t *)curr;
            uint8_t endp_dir = USB_ENDP_DIR(ep_desc->bEndpointAddress);
            uint8_t endp_num = USB_ENDP_NUM(ep_desc->bEndpointAddress);
            if (!endp_count) break;
            endp_count--;
            ep_descs[endp_dir ? USB_DIR_IN : USB_DIR_OUT][endp_num] = ep_desc;
            break;
        }
        }

        curr += len;
    }

    if (!itf_desc) return false;

    /* Allocate and initialize a new ch372 handle */
    ch372h_handle_t *ch372 = handle_alloc();
    if (!ch372)
    {
        USB_LOGE("Handle %p: Failed to allocate ch372 handle", dev);
        return false;
    }

    ch372->dev = dev;
    ch372->itf_desc = itf_desc;
    memcpy(ch372->ep_descs, ep_descs, sizeof(ep_descs));
    usb_list_append((void **)&ch372_list, ch372);
    return true;
}

static void close_all_endps(ch372h_handle_t *ch372)
{
    for (uint8_t i = 0; i < USB_MAX_ENDP_NUM; i++)
    {
        if (ch372->ep_descs[USB_DIR_IN][i])
        {
            usbh_endp_close(ch372->dev, ch372->ep_descs[USB_DIR_IN][i]->bEndpointAddress);
        }
        if (ch372->ep_descs[USB_DIR_OUT][i])
        {
            usbh_endp_close(ch372->dev, ch372->ep_descs[USB_DIR_OUT][i]->bEndpointAddress);
        }
    }
}

static bool ch372_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num)
{
    ch372h_handle_t *ch372 = ch372_list;
    while (ch372)
    {
        ch372h_handle_t *next = ch372->next;
        if (ch372->dev == dev && (itf_num == USBH_DRV_ALL_INTERFACE || ch372->itf_desc->bInterfaceNumber == itf_num))
        {
            close_all_endps(ch372);
            usb_list_remove((void **)&ch372_list, ch372);
            memset(ch372, 0, sizeof(ch372h_handle_t));
        }
        ch372 = next;
    }
    return true;
}

static void ch372_drv_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    ch372h_handle_t *ch372 = (ch372h_handle_t *)handle;
    if (ch372->xfer_cbs[USB_DIR_IN][USB_ENDP_NUM(endp)])
    {
        ch372->xfer_cbs[USB_DIR_IN][USB_ENDP_NUM(endp)](ch372, rst, endp, (void *)buf, len);
    }
}

static void ch372_drv_write_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    ch372h_handle_t *ch372 = (ch372h_handle_t *)handle;
    if (ch372->xfer_cbs[USB_DIR_OUT][USB_ENDP_NUM(endp)])
    {
        ch372->xfer_cbs[USB_DIR_OUT][USB_ENDP_NUM(endp)](ch372, rst, endp, (void *)buf, len);
    }
}

#endif // USB_VENDOR_CH372H_DRIVER_EN
