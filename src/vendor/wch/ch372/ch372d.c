/********************************** (C) COPYRIGHT *******************************
* File Name          : ch372d.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB CH372 device vendor driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "CH372D"

/* @include */
#include "usb_driver.h"
#include "device/usbd_driver_private.h"

#ifdef USB_VENDOR_CH372D_DRIVER_EN

static void read_callback(void *handle, usb_endp_t endp, void *buf, size_t len)
{
    ch372d_handle_t *h = (ch372d_handle_t *)handle;
    if (h->read_comp_cb) h->read_comp_cb(h, endp, buf, len);
}

static void write_callback(void *handle, usb_endp_t endp, void *buf, size_t len)
{
    ch372d_handle_t *h = (ch372d_handle_t *)handle;
    if (h->write_comp_cb) h->write_comp_cb(h, endp, buf, len);
}

bool ch372d_drv_open(ch372d_handle_t *ch372d)
{
    if (!ch372d || !ch372d->usbd_handle) return false;
    USB_LOGI("Handle %p: Successfully opened CH372", ch372d);
    return true;
}

bool ch372d_drv_endpoint_append(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc)
{
    if (!ch372d || !ch372d->usbd_handle || !desc) return false;
    if (usbd_endp_open(ch372d->usbd_handle, ch372d, desc,
                       USB_ENDP_DIR(desc->bEndpointAddress) ? write_callback : read_callback))
    {
        USB_LOGI("Handle %p: Successfully appended CH372 endpoint %02x", ch372d, desc->bEndpointAddress);
        return true;
    }
    else
    {
        USB_LOGE("Handle %p: Failed to append CH372 endpoint %02x", ch372d, desc->bEndpointAddress);
        return false;
    }
}

bool ch372d_drv_read(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc, void *buf, size_t len)
{
    return usbd_endp_read(ch372d->usbd_handle, desc->bEndpointAddress, buf, len);
}

bool ch372d_drv_write(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc, const void *buf, size_t len)
{
    return usbd_endp_write(ch372d->usbd_handle, desc->bEndpointAddress, buf, len);
}

#endif // USB_VENDOR_CH372D_DRIVER_EN
