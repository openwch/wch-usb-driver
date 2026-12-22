/********************************** (C) COPYRIGHT *******************************
* File Name          : uvcd.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB UVC device class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "UVCD"

/* @include */
#include "usb_driver.h"
#include "device/usbd_driver_private.h"

#ifdef USB_CLASS_UVCD_DRIVER_EN

static bool ctrl_xfer_setup(void *handle, const usb_setup_t *setup, void **buf, size_t *len)
{
    uvcd_handle_t *h = (uvcd_handle_t *)handle;

    uint8_t type = USB_GET_REQ_TYPE(setup->bmRequestType);

    if (type == USB_REQ_TYPE_STANDARD)
    {
        switch (setup->bRequest)
        {
        case USB_REQ_GET_INTERFACE:
            if (h->get_itf_cb)
            {
                h->temp_buf[0] = 0;
                h->get_itf_cb(h, setup->wIndex, h->temp_buf);
                *buf = h->temp_buf;
                *len = sizeof(uint8_t);
                return true;
            }
            break;

        case USB_REQ_SET_INTERFACE:
            USB_LOGI("Handle %p: SET_INTERFACE: AltSetting=%d", h, setup->wValue);
            if (h->set_itf_cb)
            {
                h->set_itf_cb(h, setup->wIndex, setup->wValue);
                return true;
            }
            break;
        }
    }
    else if (type == USB_REQ_TYPE_CLASS)
    {
        *buf = NULL;
        *len = 0;
        uint8_t rcpt = USB_GET_REQ_RCPT(setup->bmRequestType);
        uint8_t id_ep = rcpt == USB_REQ_RCPT_INTERFACE ? USB_U16_HIGH(setup->wIndex) : USB_U16_LOW(setup->wIndex);

        switch (setup->bRequest)
        {
        case UVC_REQ_SET_CUR:
        case UVC_REQ_SET_CUR_ALL:
            *buf = h->temp_buf;
            *len = sizeof(h->temp_buf);
            break;

        case UVC_REQ_GET_CUR:
            if (h->get_cur_cb) h->get_cur_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_MIN:
            if (h->get_min_cb) h->get_min_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_MAX:
            if (h->get_max_cb) h->get_max_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_RES:
            if (h->get_res_cb) h->get_res_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_LEN:
            if (h->get_len_cb) h->get_len_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_INFO:
            if (h->get_info_cb) h->get_info_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_DEF:
            if (h->get_def_cb) h->get_def_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_CUR_ALL:
            if (h->get_cur_all) h->get_cur_all(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_MIN_ALL:
            if (h->get_min_all) h->get_min_all(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_MAX_ALL:
            if (h->get_max_all) h->get_max_all(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_RES_ALL:
            if (h->get_res_all) h->get_res_all(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_GET_DEF_ALL:
            if (h->get_def_all) h->get_def_all(h, rcpt, id_ep, setup->wValue, buf, len);
            break;
        }

        return (*buf && *len) ? true : false;
    }

    return false;
}

static void ctrl_xfer_status(void *handle, const usb_setup_t *setup, void *buf, size_t len)
{
    uvcd_handle_t *h = (uvcd_handle_t *)handle;

    if (USB_GET_REQ_TYPE(setup->bmRequestType) == USB_REQ_TYPE_CLASS)
    {
        uint8_t rcpt = USB_GET_REQ_RCPT(setup->bmRequestType);
        uint8_t id_ep = rcpt == USB_REQ_RCPT_INTERFACE ? USB_U16_HIGH(setup->wIndex) : USB_U16_LOW(setup->wIndex);

        switch (setup->bRequest)
        {
        case UVC_REQ_SET_CUR:
            USB_LOGI("Handle %p: SET_CUR: rcpt=%d id_ep=%d wValue=0x%04x", h, rcpt, id_ep, setup->wValue);
            if (h->set_cur_cb) h->set_cur_cb(h, rcpt, id_ep, setup->wValue, buf, len);
            break;

        case UVC_REQ_SET_CUR_ALL:
            USB_LOGI("Handle %p: SET_CUR_ALL: rcpt=%d id_ep=%d wValue=0x%04x", h, rcpt, id_ep, setup->wValue);
            if (h->set_cur_all) h->set_cur_all(h, rcpt, id_ep, setup->wValue, buf, len);
            break;
        }
    }
}

static usbd_ctrl_xfer_cbs_t ctrl_xfer_cbs = {
    .setup = ctrl_xfer_setup,
    .data = NULL,
    .status = ctrl_xfer_status,
};

static void read_callback(void *handle, usb_endp_t endp, void *buf, size_t len)
{
    uvcd_handle_t *h = (uvcd_handle_t *)handle;
    if (h->read_comp_cb) h->read_comp_cb(h, endp, buf, len);
}

static void write_callback(void *handle, usb_endp_t endp, void *buf, size_t len)
{
    uvcd_handle_t *h = (uvcd_handle_t *)handle;
    if (h->write_comp_cb) h->write_comp_cb(h, endp, buf, len);
}

bool uvcd_drv_open(uvcd_handle_t *uvcd)
{
    if (!uvcd || !uvcd->usbd_handle) return false;

    if (!usbd_register_itf_req_cb(uvcd->usbd_handle, uvcd, uvcd->ctrl_itf_num, &ctrl_xfer_cbs)) goto unregister_itf;
    USB_LOGI("Handle %p: Successfully opened UVC", uvcd);
    return true;

unregister_itf:
    usbd_unregister_itf_req_cb(uvcd->usbd_handle, uvcd->ctrl_itf_num);
    USB_LOGE("Handle %p: Failed to open UVC", uvcd);
    return false;
}

bool uvcd_drv_stream_interface_append(uvcd_handle_t *uvcd, uint8_t itf_num)
{
    if (!uvcd || !uvcd->usbd_handle) return false;

    if (usbd_register_itf_req_cb(uvcd->usbd_handle, uvcd, itf_num, &ctrl_xfer_cbs))
    {
        USB_LOGI("Handle %p: Successfully appended UVC stream interface %d", uvcd, itf_num);
        return true;
    }
    USB_LOGE("Handle %p: Failed to append UVC stream interface %d", uvcd, itf_num);
    return false;
}

bool uvcd_drv_stream_endpoint_append(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc)
{
    if (!uvcd || !uvcd->usbd_handle || !desc) return false;

    if (usbd_register_endp_req_cb(uvcd->usbd_handle, uvcd, desc->bEndpointAddress, &ctrl_xfer_cbs))
    {
        USB_LOGI("Handle %p: Successfully appended UVC stream endpoint %02x", uvcd, desc->bEndpointAddress);
        return true;
    }
    USB_LOGE("Handle %p: Failed to append UVC stream endpoint %02x", uvcd, desc->bEndpointAddress);
    return false;
}

bool uvcd_drv_open_stream_endpoint(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc)
{
    if (!uvcd || !uvcd->usbd_handle || !desc) return false;
    return usbd_endp_open(uvcd->usbd_handle, uvcd, (const usb_desc_endpoint_t *)desc,
                          USB_ENDP_DIR(desc->bEndpointAddress) ? write_callback : read_callback);
}

bool uvcd_drv_close_stream_endpoint(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc)
{
    if (!uvcd || !uvcd->usbd_handle || !desc) return false;
    return usbd_endp_close(uvcd->usbd_handle, desc->bEndpointAddress);
}

bool uvcd_drv_read(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc, void *buf, size_t len)
{
    return usbd_endp_read(uvcd->usbd_handle, desc->bEndpointAddress, buf, len);
}

bool uvcd_drv_write(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc, const void *buf, size_t len)
{
    return usbd_endp_write(uvcd->usbd_handle, desc->bEndpointAddress, buf, len);
}

#endif // USB_CLASS_UVCD_DRIVER_EN
