/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Main program for RNDIS Bridge example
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
#ifndef USBD0_INDEX
#define USBD0_INDEX 0
#endif

#ifndef USBD1_INDEX
#define USBD1_INDEX 1
#endif

#if USBD0_INDEX == USBD1_INDEX
#error "Not supported: USBD0_INDEX and USBD1_INDEX cannot be the same"
#endif

#if USBD0_INDEX >= USB_COUNT
#error "Not supported: USBD0_INDEX exceeds USB_COUNT"
#endif

#if USBD1_INDEX >= USB_COUNT
#error "Not supported: USBD1_INDEX exceeds USB_COUNT"
#endif

#define XFER_BUF_COUNT 8

#if XFER_BUF_COUNT <= 2
#error "Not supported: XFER_BUF_COUNT must be greater than 2"
#endif

/* @struct */
typedef struct
{
    uint8_t load;
    uint8_t deal;
    uint8_t stop;
    uint8_t count;
} xfer_ctx_t;

/* @global */
static volatile bool enum_completed[2];
static usbd_handle_t *usbd_handles[2];
static rndisd_handle_t rndis_handle[2];
static xfer_ctx_t xfer_ctxs[2];
static uint16_t xfer_lens[2][XFER_BUF_COUNT];
static __attribute__((aligned(4))) uint8_t xfer_bufs[2][XFER_BUF_COUNT][RNDISD_DATA_BUF_SIZE];

static const void *get_string_desc_cb(uint8_t string_index, size_t *len)
{
    static uint8_t string_desc_buf[256];
    static const char *string_desc[] = {
        "wch.cn",
        "RNDIS Bridge Example",
    };

    if (string_index == 0)
    {
        static const uint8_t lang_id_desc[] = {0x04, 0x03, 0x09, 0x04};
        *len = sizeof(lang_id_desc);
        return lang_id_desc;
    }
    else if (string_index <= USB_ARRAY_SIZE(string_desc))
    {
        const char *str = string_desc[string_index - 1];
        *len = strlen(str) * 2 + 2;
        string_desc_buf[0] = *len;
        string_desc_buf[1] = USB_DESC_STRING;
        for (size_t i = 0; i < strlen(str); i++)
        {
            string_desc_buf[2 + i * 2] = str[i];
            string_desc_buf[3 + i * 2] = 0;
        }
        return (const void *)string_desc_buf;
    }

    return NULL;
}

static const void *get_stand_desc_cb(usbd_handle_t *h, uint8_t type, uint8_t index, usb_speed_t speed, size_t *len)
{
    static uint8_t other_speed_desc_buf[2][sizeof(config_desc_hs)];
    uint8_t *other_speed_desc_ptr;

    switch (type)
    {
    case USB_DESC_DEVICE:
        *len = sizeof(device_desc);
        return (const void *)&device_desc;

    case USB_DESC_CONFIGURATION:
        *len = sizeof(config_desc_hs);
        return speed == USB_SPEED_HIGH ? (const void *)&config_desc_hs : (const void *)&config_desc_fs;

    case USB_DESC_STRING:
        return get_string_desc_cb(index, len);

    case USB_DESC_DEVICE_QUALIFIER:
        *len = sizeof(qua_desc);
        return (const void *)&qua_desc;

    case USB_DESC_OTHER_SPEED_CONFIG:
        other_speed_desc_ptr = h == usbd_handles[0] ? other_speed_desc_buf[0] : other_speed_desc_buf[1];
        memcpy(other_speed_desc_ptr, speed == USB_SPEED_HIGH ? config_desc_fs : config_desc_hs, sizeof(config_desc_hs));
        other_speed_desc_ptr[1] = USB_DESC_OTHER_SPEED_CONFIG;
        *len = sizeof(other_speed_desc_buf[0]);
        return (const void *)other_speed_desc_ptr;
    }

    return NULL;
}

static bool rndis_eth_init(struct rndisd_handle *rndisd)
{
    return true;
}

static bool rndis_eth_deinit(struct rndisd_handle *rndisd)
{
    return true;
}

static bool rndis_eth_is_connected(struct rndisd_handle *rndisd)
{
    return true;
}

static uint32_t rndis_eth_get_link_speed(struct rndisd_handle *rndisd)
{
    return 480000000;
}

static void rndis_load_handle(rndisd_handle_t *rndisd, uint8_t i, size_t len)
{
    if (enum_completed[i ^ 1])
    {
        xfer_ctx_t *ctx = &xfer_ctxs[i];
        xfer_lens[i][ctx->load] = len;
        ctx->load = ctx->load + 1 >= XFER_BUF_COUNT ? 0 : ctx->load + 1;
        ctx->count++;

        if (ctx->count >= XFER_BUF_COUNT - 2)
        {
            ctx->stop = 1;
        }
        else
        {
            rndisd_drv_read(rndisd, xfer_bufs[i][ctx->load], RNDISD_DATA_BUF_SIZE);
        }
    }
    else
    {
        rndisd_drv_read(rndisd, xfer_bufs[i][0], RNDISD_DATA_BUF_SIZE);
    }
}

static void rndis_read_comp_cb(rndisd_handle_t *rndisd, void *buf, size_t len)
{
    /* Start the next read operation */
    rndis_load_handle(rndisd, rndisd == &rndis_handle[0] ? 0 : 1, len);
}

static void reset_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    if (h == usbd_handles[0])
    {
        enum_completed[0] = false;
    }
    else
    {
        enum_completed[1] = false;
    }
}

static void enum_completed_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    rndisd_handle_t *rndisd;

    uint8_t mac_addr[6];
    memcpy(mac_addr, board_get_mac_address(), sizeof(mac_addr));

    if (h == usbd_handles[0])
    {
        enum_completed[0] = true;
        rndisd = &rndis_handle[0];
    }
    else
    {
        enum_completed[1] = true;
        rndisd = &rndis_handle[1];

        mac_addr[3] ^= 0xFF;
        mac_addr[4] ^= 0xFF;
        mac_addr[5] ^= 0xFF;
    }

    memset(rndisd, 0, sizeof(rndisd_handle_t));
    rndisd->usbd_handle = h;
    rndisd->ctrl_itf_num = 0;
    rndisd->data_itf_num = 1;
    memcpy(rndisd->mac_addr, mac_addr, sizeof(rndisd->mac_addr));
    rndisd->eth_init_cb = rndis_eth_init;
    rndisd->eth_deinit_cb = rndis_eth_deinit;
    rndisd->eth_is_connected = rndis_eth_is_connected;
    rndisd->eth_get_link_speed = rndis_eth_get_link_speed;
    rndisd->read_comp_cb = rndis_read_comp_cb;
    if (ctx->enum_completed.link_speed == USB_SPEED_HIGH)
    {
        rndisd->notify_ep = (const usb_desc_endpoint_t *)&config_desc_hs[45];
        rndisd->in_ep = (const usb_desc_endpoint_t *)&config_desc_hs[61];
        rndisd->out_ep = (const usb_desc_endpoint_t *)&config_desc_hs[68];
    }
    else
    {
        rndisd->notify_ep = (const usb_desc_endpoint_t *)&config_desc_fs[45];
        rndisd->in_ep = (const usb_desc_endpoint_t *)&config_desc_fs[61];
        rndisd->out_ep = (const usb_desc_endpoint_t *)&config_desc_fs[68];
    }
    assert(rndisd_drv_open(rndisd));

    if (enum_completed[0] && enum_completed[1])
    {
        memset(xfer_ctxs, 0, sizeof(xfer_ctxs));
        memset(xfer_lens, 0, sizeof(xfer_lens));
        rndisd_drv_read(&rndis_handle[0], xfer_bufs[0][0], RNDISD_DATA_BUF_SIZE);
        rndisd_drv_read(&rndis_handle[1], xfer_bufs[1][0], RNDISD_DATA_BUF_SIZE);
    }
}

static void rndis_transfer_handle(uint8_t i)
{
    uint8_t target = i ^ 1;
    xfer_ctx_t *ctx = &xfer_ctxs[i];
    if (xfer_ctxs[i].count && enum_completed[target])
    {
        if (rndisd_drv_write(&rndis_handle[target], xfer_bufs[i][ctx->deal], xfer_lens[i][ctx->deal]))
        {
            ctx->deal = ctx->deal + 1 >= XFER_BUF_COUNT ? 0 : ctx->deal + 1;
            board_disable_irq();
            ctx->count--;
            board_enable_irq();
        }
    }

    if (ctx->stop && ctx->count <= 2)
    {
        if (rndisd_drv_read(&rndis_handle[i], xfer_bufs[i][ctx->load], RNDISD_DATA_BUF_SIZE))
        {
            ctx->stop = 0;
        }
    }
}

int main(void)
{
    board_init();

    usbd_handles[0] = board_usb_init(USBD0_INDEX, USB_MODE_DEVICE);
    usbd_handles[1] = board_usb_init(USBD1_INDEX, USB_MODE_DEVICE);
    assert(usbd_handles[0] != NULL && usbd_handles[1] != NULL);

    enum_completed[0] = false;
    enum_completed[1] = false;
    assert(usbd_register_event_callback(usbd_handles[0], USBD_EVENT_RESET, reset_event_cb));
    assert(usbd_register_event_callback(usbd_handles[1], USBD_EVENT_RESET, reset_event_cb));
    assert(usbd_register_event_callback(usbd_handles[0], USBD_EVENT_ENUM_COMPLETED, enum_completed_event_cb));
    assert(usbd_register_event_callback(usbd_handles[1], USBD_EVENT_ENUM_COMPLETED, enum_completed_event_cb));
    assert(usbd_drv_open(usbd_handles[0], USB_SPEED_HIGH, false, get_stand_desc_cb));
    assert(usbd_drv_open(usbd_handles[1], USB_SPEED_HIGH, false, get_stand_desc_cb));

    while (1)
    {
        if (enum_completed[0] && enum_completed[1])
        {
            for (uint8_t i = 0; i < 2; i++)
            {
                rndis_transfer_handle(i);
            }
        }
    }

    return 0;
}
