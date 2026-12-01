/********************************** (C) COPYRIGHT *******************************
* File Name          : dfuh.c
* Author             : WCH
* Version            : V1.0.0
* Date               : 2026/10/20
* Description        : USB DFU host class driver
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

#define CTRL_XFER_TIMEOUT          100
#define SUPPORTED_PROTOCOL_VERSION 0x0110

/* @enum */
typedef enum
{
    ENUM_STAGE_IDLE,
    ENUM_STAGE_PRINTF_INFO,
    ENUM_STAGE_ENUM_FAILED,
    ENUM_STAGE_END,
} enum_stage_t;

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
        USB_LOGI("Handle %p: Enumeration completed", dfu);
        break;

    case ENUM_STAGE_ENUM_FAILED:
        dfu->enum_stage = ENUM_STAGE_END;
        dfu_drv_unbind_cb(dfu->dev, dfu->itf_desc->bInterfaceNumber);
        break;
    }
}

static void dfu_run_task(dfuh_handle_t *dfu)
{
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
