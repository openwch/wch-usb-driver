/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Main program for RNDIS example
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
#include "ethernet.h"

#include "usb_driver.h"
#include "descriptor.h"

/* @define */
#ifndef USBD_INDEX
#define USBD_INDEX 0
#endif

#if USBD_INDEX >= USB_COUNT
#error "Not supported: USBD_INDEX exceeds USB_COUNT"
#endif

/* @global */
static volatile bool enum_completed;
static usbd_handle_t *usbd_handle;
static rndisd_handle_t rndis_handle;
static volatile bool tx_flag;
static volatile bool rx_flag;
static volatile size_t tx_len;
static volatile size_t rx_len;
static __attribute__((aligned(4))) uint8_t tx_buf[RNDISD_DATA_BUF_SIZE];
static __attribute__((aligned(4))) uint8_t rx_buf[RNDISD_DATA_BUF_SIZE];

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
            "RNDIS Example",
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
    static uint8_t other_speed_desc[sizeof(config_desc_hs)];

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
        memcpy(other_speed_desc, speed == USB_SPEED_HIGH ? config_desc_fs : config_desc_hs, sizeof(config_desc_hs));
        other_speed_desc[1] = USB_DESC_OTHER_SPEED_CONFIG;
        *len = sizeof(other_speed_desc);
        return (const void *)other_speed_desc;
    }

    return NULL;
}

static bool rndis_eth_init(struct rndisd_handle *rndisd)
{
    ethernet_init(board_get_mac_address());
    return true;
}

static bool rndis_eth_deinit(struct rndisd_handle *rndisd)
{
    ethernet_deinit();
    return true;
}

static bool rndis_eth_is_connected(struct rndisd_handle *rndisd)
{
    return ethernet_is_connected();
}

static uint32_t rndis_eth_get_link_speed(struct rndisd_handle *rndisd)
{
    return ethernet_get_link_speed();
}

static void rndis_read_comp_cb(rndisd_handle_t *rndisd, void *buf, size_t len)
{
    rx_flag = true;
    rx_len = len;
}

static void rndis_write_comp_cb(struct rndisd_handle *rndisd, const void *buf, size_t len)
{
    tx_flag = false;
    tx_len = 0;
}

static void reset_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    enum_completed = false;
}

static void enum_completed_event_cb(usbd_handle_t *h, usbd_event_ctx_t *ctx)
{
    enum_completed = true;
    tx_flag = false;
    rx_flag = false;
    tx_len = 0;
    rx_len = 0;

    /* Initialize RNDIS device handle */
    memset(&rndis_handle, 0, sizeof(rndis_handle));
    rndis_handle.usbd_handle = h;
    rndis_handle.ctrl_itf_num = 0;
    rndis_handle.data_itf_num = 1;
    memcpy(rndis_handle.mac_addr, board_get_mac_address(), sizeof(rndis_handle.mac_addr));
    rndis_handle.eth_init_cb = rndis_eth_init;
    rndis_handle.eth_deinit_cb = rndis_eth_deinit;
    rndis_handle.eth_is_connected = rndis_eth_is_connected;
    rndis_handle.eth_get_link_speed = rndis_eth_get_link_speed;
    rndis_handle.read_comp_cb = rndis_read_comp_cb;
    rndis_handle.write_comp_cb = rndis_write_comp_cb;
    if (ctx->enum_completed.link_speed == USB_SPEED_HIGH)
    {
        rndis_handle.notify_ep = (const usb_desc_endpoint_t *)&config_desc_hs[45];
        rndis_handle.in_ep = (const usb_desc_endpoint_t *)&config_desc_hs[61];
        rndis_handle.out_ep = (const usb_desc_endpoint_t *)&config_desc_hs[68];
    }
    else
    {
        rndis_handle.notify_ep = (const usb_desc_endpoint_t *)&config_desc_fs[45];
        rndis_handle.in_ep = (const usb_desc_endpoint_t *)&config_desc_fs[61];
        rndis_handle.out_ep = (const usb_desc_endpoint_t *)&config_desc_fs[68];
    }
    assert(rndisd_drv_open(&rndis_handle));
}

static void rndis_connect_handle(void)
{
    static bool last_connected = false;
    bool is_connected = ethernet_is_connected();
    if (is_connected != last_connected)
    {
        /* Handle RNDIS connection change */
        if (rndisd_drv_connection_changed(&rndis_handle, is_connected))
        {
            printf("RNDIS connection changed: %s\n", is_connected ? "CONNECTED" : "DISCONNECTED");
            last_connected = is_connected;

            if (is_connected)
            {
                rndisd_drv_read(&rndis_handle, rx_buf, sizeof(rx_buf));
            }
        }
    }
}

static void rndis_transfer_handle(void)
{
    if (rx_flag)
    {
        size_t offset, data_len;
        if (rndis_oob_parse(rx_buf, rx_len, &offset, &data_len))
        {
            /* Write the Ethernet data extracted from the RNDIS packet */
            if (ethernet_write(rx_buf + offset, data_len))
            {
                rx_flag = false;
                rx_len = 0;
                rndisd_drv_read(&rndis_handle, rx_buf, sizeof(rx_buf));
            }
        }
        else
        {
            rx_flag = false;
            rx_len = 0;
            rndisd_drv_read(&rndis_handle, rx_buf, sizeof(rx_buf));
        }
    }

    if (!tx_flag)
    {
        /* Read data from Ethernet into the TX buffer, offset by the size of RNDIS header */
        size_t len = ethernet_read(tx_buf + sizeof(rndis_data_packet_t), sizeof(tx_buf) - sizeof(rndis_data_packet_t));
        size_t total_len;
        if (len > 0 && rndis_oob_build(tx_buf, len, &total_len))
        {
            tx_len = total_len;
            tx_flag = true;
        }
    }

    if (tx_len > 0)
    {
        if (rndisd_drv_write(&rndis_handle, tx_buf, tx_len))
        {
            tx_len = 0;
        }
    }
}

int main(void)
{
    board_init();

    usbd_handle = board_usb_init(USBD_INDEX, USB_MODE_DEVICE);
    assert(usbd_handle != NULL);

    assert(usbd_register_event_callback(usbd_handle, USBD_EVENT_RESET, reset_event_cb));
    assert(usbd_register_event_callback(usbd_handle, USBD_EVENT_ENUM_COMPLETED, enum_completed_event_cb));
    assert(usbd_drv_open(usbd_handle, USB_SPEED_HIGH, false, get_stand_desc_cb));

    while (1)
    {
        ethernet_task();

        if (enum_completed)
        {
            rndis_connect_handle();

            rndis_transfer_handle();
        }
    }

    return 0;
}
