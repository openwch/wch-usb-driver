/********************************** (C) COPYRIGHT *******************************
* File Name          : dfuh.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB DFU host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "DFUH"

/* @include */
#include "usb_driver.h"
#include "host/usbh_driver_private.h"

#ifdef USB_CLASS_DFUH_DRIVER_EN

/* @define */
#ifndef DFUH_HANDLE_POOL_SIZE
#define DFUH_HANDLE_POOL_SIZE 1
#endif

#define CTRL_XFER_TIMEOUT          5000
#define SUPPORTED_PROTOCOL_VERSION 0x0110

/* @enum */
typedef enum
{
    ENUM_STAGE_IDLE,
    ENUM_STAGE_PRINTF_INFO,
    ENUM_STAGE_ENUM_FAILED,
    ENUM_STAGE_END,
} enum_stage_t;

typedef enum
{
    OPS_CODE_IDLE,
    OPS_CODE_DETACH,
    OPS_CODE_WRITE,
    OPS_CODE_READ,
    OPS_CODE_MANIFEST,
} ops_code_t;

/* @struct */
typedef struct dfuh_handle
{
    struct dfuh_handle *next;
    usbh_device_t *dev;

    /* DFU interface information */
    const usb_desc_interface_t *itf_desc;
    const dfu_desc_functional_t *func_desc;

    /* Run-time context */
    uint8_t enum_stage;
    bool status_sync;
    uint8_t state;
    uint8_t status;
    uint8_t ops_code;
    uint32_t timestamp;
    uint32_t poll_timeout;
    uint16_t sector;
    uint16_t len;
    uint16_t xfer_len;
    void *buf;
    dfuh_detach_cb detach_cb;
    dfuh_write_cb write_cb;
    dfuh_read_cb read_cb;
    dfuh_manifest_cb manifest_cb;
    __attribute__((aligned(4))) uint8_t ctrl_buf[8];
} dfuh_handle_t;

/* @global */
static dfuh_handle_t *dfu_list = NULL;
static dfuh_handle_t handle_pool[DFUH_HANDLE_POOL_SIZE] = {0};

/* @function declarations */
static bool dfu_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len);
static bool dfu_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num);

static const usbh_drv_info_t dfu_drv_info = {
    .vid = 0x0000,
    .pid = 0x0000,
    .dev_class = 0x00,
    .dev_subclass = 0x00,
    .dev_protocol = 0x00,
    .itf_class = USB_CLASS_APPLICATION_SPECIFIC,
    .itf_subclass = DFU_SUBCLASS,
    .itf_protocol = 0x00,
    .match_bitmap = (USBH_DRV_MATCH_ITF_CLASS | USBH_DRV_MATCH_ITF_SUBCLASS),
    .bind = dfu_drv_bind_cb,
    .unbind = dfu_drv_unbind_cb,
};

static void dfu_enum_task(dfuh_handle_t *dfu)
{
    switch (dfu->enum_stage)
    {
    case ENUM_STAGE_IDLE:
        dfu->enum_stage = ENUM_STAGE_PRINTF_INFO;
        USB_LOGI("Handle %p: Work mode %s, Detach Timeout %u Transfer Size %u Version %x", dfu,
                 dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_RUNTIME ? "Runtime" : "DFU",
                 dfu->func_desc->wDetachTimeOut, dfu->func_desc->wTransferSize, dfu->func_desc->bcdDFUVersion);
        break;

    case ENUM_STAGE_PRINTF_INFO:
        dfu->enum_stage = ENUM_STAGE_END;
        dfu->timestamp = usbh_drv_get_timestamp(dfu->dev->host);
        USB_LOGI("Handle %p: Enumeration completed", dfu);
        break;

    case ENUM_STAGE_ENUM_FAILED:
        dfu->enum_stage = ENUM_STAGE_END;
        dfu_drv_unbind_cb(dfu->dev, dfu->itf_desc->bInterfaceNumber);
        break;
    }
}

static void run_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    dfuh_handle_t *dfu = (dfuh_handle_t *)handle;

    if (!rst)
    {
        if (dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_RUNTIME)
        {
            dfu->status_sync = true;
            dfu->state = DFU_STATE_APP_IDLE;
            dfu->status = DFU_STATUS_OK;
            dfu->poll_timeout = 0;
        }
        else
        {
            dfu->enum_stage = ENUM_STAGE_END;
            dfu_drv_unbind_cb(dfu->dev, dfu->itf_desc->bInterfaceNumber);
            return;
        }
    }

    if (rst && (setup->bRequest == DFU_REQUEST_DNLOAD || setup->bRequest == DFU_REQUEST_UPLOAD))
    {
        dfu->xfer_len = len;
    }

    switch (setup->bRequest)
    {
    case DFU_REQUEST_GETSTATUS:
        dfu->status_sync = true;
        if (rst)
        {
            dfu_get_status_resp_t *status = (dfu_get_status_resp_t *)dfu->ctrl_buf;
            dfu->state = status->bState;
            dfu->status = status->bStatus;
            dfu->poll_timeout = (status->bwPollTimeout[0] << 0) | (status->bwPollTimeout[1] << 8) |
                                (status->bwPollTimeout[2] << 16);
            USB_LOGI("Handle %p: DFU status updated: state %u, status %u, poll timeout %lu", dfu, dfu->state,
                     dfu->status, dfu->poll_timeout);

            if (dfu->status != DFU_STATUS_OK)
            {
                dfu->state = DFU_STATE_DFU_ERROR;
            }
        }
        if (dfu->state == DFU_STATE_DFU_DNLOAD_IDLE && dfu->ops_code == OPS_CODE_WRITE)
        {
            dfu->ops_code = OPS_CODE_IDLE;
            if (dfu->write_cb)
            {
                dfu->write_cb(dfu, dfu->status == DFU_STATUS_OK, dfu->xfer_len);
            }
        }
        else if ((dfu->state == DFU_STATE_DFU_MANIFEST_WAIT_RESET || dfu->state == DFU_STATE_DFU_IDLE) &&
                 dfu->ops_code == OPS_CODE_MANIFEST)
        {
            dfu->ops_code = OPS_CODE_IDLE;
            if (dfu->manifest_cb)
            {
                dfu->manifest_cb(dfu, dfu->status == DFU_STATUS_OK);
            }
        }
        else if (dfu->state == DFU_STATE_DFU_ERROR)
        {
            if (dfu->ops_code == OPS_CODE_WRITE && dfu->write_cb)
            {
                dfu->ops_code = OPS_CODE_IDLE;
                dfu->write_cb(dfu, false, dfu->xfer_len);
            }
            else if (dfu->ops_code == OPS_CODE_MANIFEST && dfu->manifest_cb)
            {
                dfu->ops_code = OPS_CODE_IDLE;
                dfu->manifest_cb(dfu, false);
            }
            else
            {
                dfu->ops_code = OPS_CODE_IDLE;
            }
        }
        break;

    case DFU_REQUEST_DETACH:
        USB_LOGI("Handle %p: DFU detach request %s", dfu, rst ? "success" : "failed");
        dfu->ops_code = OPS_CODE_IDLE;
        if (dfu->detach_cb) dfu->detach_cb(dfu, rst);
        break;

    case DFU_REQUEST_UPLOAD:
        dfu->ops_code = OPS_CODE_IDLE;
        if (dfu->read_cb)
        {
            dfu->read_cb(dfu, dfu->status == DFU_STATUS_OK, dfu->xfer_len);
        }
        break;

    case DFU_REQUEST_DNLOAD:
    case DFU_REQUEST_CLRSTATUS:
    case DFU_REQUEST_ABORT:
        dfu->status_sync = false;
        dfu->poll_timeout = 0;
        dfu->timestamp = usbh_drv_get_timestamp(dfu->dev->host);
        break;
    }
}

static void dfu_run_task(dfuh_handle_t *dfu)
{
    if (usbh_is_ctrl_xfering(dfu->dev)) return;
    if (!dfu->status_sync)
    {
        uint32_t timestamp = usbh_drv_get_timestamp(dfu->dev->host);
        if (timestamp - dfu->timestamp >= dfu->poll_timeout)
        {
            usb_setup_t *request = &dfu->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_IN, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
            request->bRequest = DFU_REQUEST_GETSTATUS;
            request->wValue = 0;
            request->wIndex = dfu->itf_desc->bInterfaceNumber;
            request->wLength = sizeof(dfu_get_status_resp_t);
            usbh_ctrl_xfer(dfu->dev, dfu, request, &dfu->ctrl_buf, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
        }
        return;
    }
    if (dfu->status != DFU_STATUS_OK)
    {
        usb_setup_t *request = &dfu->dev->ctrl_setup;
        request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
        request->bRequest = DFU_REQUEST_CLRSTATUS;
        request->wValue = 0;
        request->wIndex = dfu->itf_desc->bInterfaceNumber;
        request->wLength = 0;
        usbh_ctrl_xfer(dfu->dev, dfu, request, NULL, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
        return;
    }
    if (dfu->state == DFU_STATE_DFU_ERROR)
    {
        usb_setup_t *request = &dfu->dev->ctrl_setup;
        request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
        request->bRequest = DFU_REQUEST_ABORT;
        request->wValue = 0;
        request->wIndex = dfu->itf_desc->bInterfaceNumber;
        request->wLength = 0;
        usbh_ctrl_xfer(dfu->dev, dfu, request, NULL, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
        return;
    }

    switch (dfu->ops_code)
    {
    case OPS_CODE_DETACH:
        if (dfu->state == DFU_STATE_APP_IDLE)
        {
            usb_setup_t *request = &dfu->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
            request->bRequest = DFU_REQUEST_DETACH;
            request->wValue = dfu->func_desc->wDetachTimeOut;
            request->wIndex = dfu->itf_desc->bInterfaceNumber;
            request->wLength = 0;
            usbh_ctrl_xfer(dfu->dev, dfu, request, NULL, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
            return;
        }
        else if (dfu->detach_cb)
        {
            dfu->ops_code = OPS_CODE_IDLE;
            dfu->detach_cb(dfu, false);
        }
        break;

    case OPS_CODE_WRITE:
        if (dfu->state == DFU_STATE_DFU_IDLE || dfu->state == DFU_STATE_DFU_DNLOAD_IDLE)
        {
            usb_setup_t *request = &dfu->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
            request->bRequest = DFU_REQUEST_DNLOAD;
            request->wValue = dfu->sector;
            request->wIndex = dfu->itf_desc->bInterfaceNumber;
            request->wLength = USB_MIN(dfu->len, dfu->func_desc->wTransferSize);
            usbh_ctrl_xfer(dfu->dev, dfu, request, dfu->buf, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
            return;
        }
        else
        {
            dfu->status_sync = false;
        }
        break;

    case OPS_CODE_READ:
    {
        usb_setup_t *request = &dfu->dev->ctrl_setup;
        request->bmRequestType = USB_SET_REQ(USB_DIR_IN, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
        request->bRequest = DFU_REQUEST_UPLOAD;
        request->wValue = dfu->sector;
        request->wIndex = dfu->itf_desc->bInterfaceNumber;
        request->wLength = USB_MIN(dfu->len, dfu->func_desc->wTransferSize);
        usbh_ctrl_xfer(dfu->dev, dfu, request, dfu->buf, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
        return;
    }

    case OPS_CODE_MANIFEST:
        if (dfu->state == DFU_STATE_DFU_IDLE || dfu->state == DFU_STATE_DFU_DNLOAD_IDLE)
        {
            usb_setup_t *request = &dfu->dev->ctrl_setup;
            request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
            request->bRequest = DFU_REQUEST_DNLOAD;
            request->wValue = 0;
            request->wIndex = dfu->itf_desc->bInterfaceNumber;
            request->wLength = 0;
            usbh_ctrl_xfer(dfu->dev, dfu, request, NULL, CTRL_XFER_TIMEOUT, run_ctrl_xfer_cb);
            return;
        }
        else
        {
            dfu->status_sync = false;
        }
        break;
    }
}

void dfuh_drv_task(void)
{
    dfuh_handle_t *dfu = dfu_list;
    while (dfu)
    {
        dfuh_handle_t *next = dfu->next;
        if (!dfu->dev->suspended)
        {
            if (dfu->enum_stage < ENUM_STAGE_END)
            {
                dfu_enum_task(dfu);
            }
            else
            {
                dfu_run_task(dfu);
            }
        }
        dfu = next;
    }
}

bool dfuh_drv_open(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_register_driver(h, &dfu_drv_info);
}

bool dfuh_drv_close(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_unregister_driver(h, &dfu_drv_info);
}

size_t dfuh_get_count(void)
{
    size_t count = 0;
    dfuh_handle_t *dfu = dfu_list;
    while (dfu)
    {
        if (dfu->enum_stage >= ENUM_STAGE_END) count++;
        dfu = dfu->next;
    }
    return count;
}

dfuh_handle_t *dfuh_get_handle(size_t index)
{
    size_t i = 0;
    dfuh_handle_t *dfu = dfu_list;
    while (dfu)
    {
        if (dfu->enum_stage >= ENUM_STAGE_END)
        {
            if (i == index) return dfu;
            i++;
        }
        dfu = dfu->next;
    }
    return NULL;
}

bool dfuh_is_dfu_mode(dfuh_handle_t *dfu)
{
    if (!dfu) return false;
    return dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_DFU;
}

uint16_t dfuh_get_sector_size(dfuh_handle_t *dfu)
{
    if (!dfu) return 0;
    return dfu->func_desc->wTransferSize;
}

bool dfuh_detach(dfuh_handle_t *dfu, dfuh_detach_cb cb)
{
    if (!dfu || dfu->ops_code != OPS_CODE_IDLE || !dfu->status_sync) return false;
    if (dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_DFU) return false;
    dfu->ops_code = OPS_CODE_DETACH;
    dfu->detach_cb = cb;
    return true;
}

bool dfuh_write(dfuh_handle_t *dfu, uint16_t sector, void *buf, uint16_t len, dfuh_write_cb cb)
{
    if (!dfu || dfu->ops_code != OPS_CODE_IDLE || !dfu->status_sync) return false;
    if (dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_RUNTIME) return false;
    if (!(dfu->func_desc->bmAttributes & DFU_ATTRIBUTES_DOWNLOAD)) return false;
    if (len && !buf) return false;
    dfu->ops_code = OPS_CODE_WRITE;
    dfu->sector = sector;
    dfu->len = len;
    dfu->buf = buf;
    dfu->write_cb = cb;
    return true;
}

bool dfuh_read(dfuh_handle_t *dfu, uint16_t sector, void *buf, uint16_t len, dfuh_read_cb cb)
{
    if (!dfu || dfu->ops_code != OPS_CODE_IDLE || !dfu->status_sync) return false;
    if (dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_RUNTIME) return false;
    if (!(dfu->func_desc->bmAttributes & DFU_ATTRIBUTES_UPLOAD)) return false;
    if (len && !buf) return false;
    dfu->ops_code = OPS_CODE_READ;
    dfu->sector = sector;
    dfu->len = len;
    dfu->buf = buf;
    dfu->read_cb = cb;
    return true;
}

bool dfuh_manifest(dfuh_handle_t *dfu, dfuh_manifest_cb cb)
{
    if (!dfu || dfu->ops_code != OPS_CODE_IDLE || !dfu->status_sync) return false;
    if (dfu->itf_desc->bInterfaceProtocol == DFU_PROTOCOL_RUNTIME) return false;
    if (!(dfu->func_desc->bmAttributes & DFU_ATTRIBUTES_DOWNLOAD)) return false;
    dfu->ops_code = OPS_CODE_MANIFEST;
    dfu->manifest_cb = cb;
    return true;
}

static dfuh_handle_t *handle_alloc(void)
{
    for (size_t i = 0; i < USB_ARRAY_SIZE(handle_pool); i++)
    {
        dfuh_handle_t *dfu = &handle_pool[i];
        if (dfu->dev == NULL)
        {
            memset(dfu, 0, sizeof(dfuh_handle_t));
            return dfu;
        }
    }
    return NULL;
}

static bool dfu_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len)
{
    if (!dev || !desc || len == 0) return false;

    const usb_desc_interface_t *itf_desc = NULL;
    const dfu_desc_functional_t *func_desc = NULL;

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
            if (curr_itf->bInterfaceProtocol != DFU_PROTOCOL_RUNTIME &&
                curr_itf->bInterfaceProtocol != DFU_PROTOCOL_DFU)
                return false;
            itf_desc = curr_itf;
            break;
        }
        case DFU_DESC_FUNCTIONAL:
        {
            func_desc = (const dfu_desc_functional_t *)curr;
            if (func_desc->bLength != sizeof(dfu_desc_functional_t)) return false;
            if (func_desc->bcdDFUVersion > SUPPORTED_PROTOCOL_VERSION) return false;
            break;
        }
        }

        curr += len;
    }

    if (!itf_desc || !func_desc) return false;

    /* Allocate and initialize a new dfu handle */
    dfuh_handle_t *dfu = handle_alloc();
    if (!dfu)
    {
        USB_LOGE("Handle %p: Failed to allocate dfu handle", dev);
        return false;
    }

    dfu->dev = dev;
    dfu->itf_desc = itf_desc;
    dfu->func_desc = func_desc;
    usb_list_append((void **)&dfu_list, dfu);
    return true;
}

static bool dfu_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num)
{
    dfuh_handle_t *dfu = dfu_list;
    while (dfu)
    {
        dfuh_handle_t *next = dfu->next;
        if (dfu->dev == dev && (itf_num == USBH_DRV_ALL_INTERFACE || dfu->itf_desc->bInterfaceNumber == itf_num))
        {
            usb_list_remove((void **)&dfu_list, dfu);
            memset(dfu, 0, sizeof(dfuh_handle_t));
        }
        dfu = next;
    }
    return true;
}

#endif // USB_CLASS_DFUH_DRIVER_EN
