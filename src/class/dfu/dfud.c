/********************************** (C) COPYRIGHT *******************************
* File Name          : dfud.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB DFU device class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "DFUD"

/* @include */
#include "usb_driver.h"
#include "device/usbd_driver_private.h"

#ifdef USB_CLASS_DFUD_DRIVER_EN

static bool ctrl_xfer_setup(void *handle, const usb_setup_t *setup, void **buf, size_t *len)
{
    if (USB_GET_REQ_TYPE(setup->bmRequestType) != USB_REQ_TYPE_CLASS) return false;
    if (USB_GET_REQ_RCPT(setup->bmRequestType) != USB_REQ_RCPT_INTERFACE) return false;
    dfud_handle_t *h = (dfud_handle_t *)handle;

    switch (setup->bRequest)
    {
    case DFU_REQUEST_DETACH:
        if (!h->is_dfu_mode)
        {
            *buf = NULL;
            *len = 0;
            return true;
        }
        break;

    case DFU_REQUEST_DNLOAD:
        if (h->is_dfu_mode)
        {
            *buf = h->sector_buf;
            *len = h->sector_size;
            return true;
        }
        break;

    case DFU_REQUEST_UPLOAD:
        if (h->is_dfu_mode)
        {
            uint16_t actual_len = 0;
            if (h->read_sector)
            {
                actual_len = h->read_sector(h, setup->wValue, setup->wLength);
            }
            *buf = h->sector_buf;
            *len = actual_len;
            return true;
        }
        break;

    case DFU_REQUEST_GETSTATUS:
    {
        dfu_get_status_resp_t *resp = (dfu_get_status_resp_t *)h->temp_data;
        memset(resp, 0, sizeof(dfu_get_status_resp_t));
        resp->bStatus = h->status;
        resp->bState = h->state;
        memcpy(resp->bwPollTimeout, &h->poll_timeout, sizeof(resp->bwPollTimeout));
        *buf = h->temp_data;
        *len = sizeof(dfu_get_status_resp_t);
        return true;
    }

    case DFU_REQUEST_GETSTATE:
        h->temp_data[0] = h->state;
        *buf = h->temp_data;
        *len = 1;
        return true;

    case DFU_REQUEST_CLRSTATUS:
    case DFU_REQUEST_ABORT:
        if (h->is_dfu_mode)
        {
            *buf = NULL;
            *len = 0;
            return true;
        }
        break;
    }

    return false;
}

static void ctrl_xfer_status(void *handle, const usb_setup_t *setup, void *buf, size_t len)
{
    dfud_handle_t *h = (dfud_handle_t *)handle;

    switch (setup->bRequest)
    {
    case DFU_REQUEST_DETACH:
        if (h->jump_dfu_cb) h->jump_dfu_cb(h, setup->wValue);
        break;

    case DFU_REQUEST_DNLOAD:
        if (setup->wLength)
        {
            h->state = DFU_STATE_DFU_DNLOAD_SYNC;
            if (h->write_sector)
            {
                h->status = h->write_sector(h, setup->wValue, len);
            }
            h->state = h->status == DFU_STATUS_OK ? DFU_STATE_DFU_DNLOAD_IDLE : DFU_STATE_DFU_ERROR;
        }
        else
        {
            h->state = DFU_STATE_DFU_MANIFEST_SYNC;
            if (h->jump_app_cb)
            {
                h->status = h->jump_app_cb(h);
            }
            h->state = h->status == DFU_STATUS_OK ? DFU_STATE_DFU_MANIFEST_WAIT_RESET : DFU_STATE_DFU_ERROR;
        }
        break;

    case DFU_REQUEST_CLRSTATUS:
        h->status = DFU_STATUS_OK;
        if (h->clear_error_cb) h->clear_error_cb(h);
        break;

    case DFU_REQUEST_ABORT:
        h->state = DFU_STATE_DFU_IDLE;
        if (h->reset_state_cb) h->reset_state_cb(h);
        break;
    }
}

bool dfud_drv_open(dfud_handle_t *dfud)
{
    if (!dfud || !dfud->usbd_handle || !dfud->sector_buf || !dfud->sector_size) return false;

    usbd_ctrl_xfer_cbs_t cbs = {
        .setup = ctrl_xfer_setup,
        .data = NULL,
        .status = ctrl_xfer_status,
    };

    if (!usbd_register_itf_req_cb(dfud->usbd_handle, dfud, dfud->itf_num, &cbs)) goto unregister_itf;
    dfud->state = dfud->is_dfu_mode ? DFU_STATE_DFU_IDLE : DFU_STATE_APP_IDLE;
    dfud->status = DFU_STATUS_OK;
    USB_LOGI("Handle %p: Successfully opened DFU, %s mode", dfud, dfud->is_dfu_mode ? "DFU" : "runtime");
    return true;

unregister_itf:
    usbd_unregister_itf_req_cb(dfud->usbd_handle, dfud->itf_num);
    USB_LOGE("Handle %p: Failed to open DFU", dfud);
    return false;
}

#endif // USB_CLASS_DFUD_DRIVER_EN
