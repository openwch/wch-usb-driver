/********************************** (C) COPYRIGHT *******************************
* File Name          : hidh_mouse.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB HID host mouse class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "HIDH_MOUSE"

/* @include */
#include "usb_driver.h"
#include "host/usbh_driver_private.h"
#include "class/hid/hidh_private.h"

#ifdef HIDH_MOUSE_EN

#ifndef HIDH_MOUSE_MAX_COUNT
#define HIDH_MOUSE_MAX_COUNT 1
#endif

/* @struct */
typedef struct mouse_handle
{
    struct mouse_handle *next;
    bool used;
    hidh_handle_t *hid;
    hidh_instance_t instance;

    uint8_t button;
    int32_t dx;
    int32_t dy;
    int32_t wheel;
} mouse_handle_t;

/* @global */
hidh_mouse_status_t hidh_mouse_status = {0};
static hidh_mouse_changed_cb changed_cb = NULL;
static mouse_handle_t *mouse_list = NULL;
static mouse_handle_t handle_pool[HIDH_MOUSE_MAX_COUNT] = {0};

void hidh_register_mouse_changed_cb(hidh_mouse_changed_cb cb)
{
    changed_cb = cb;
}

void hidh_unregister_mouse_changed_cb(void)
{
    changed_cb = NULL;
}

void hidh_mouse_task(void)
{
    int32_t wheel = 0;
    hidh_mouse_status_t status;
    status.buttons = 0;
    status.x = hidh_mouse_status.x;
    status.y = hidh_mouse_status.y;

    mouse_handle_t *mouse = mouse_list;
    while (mouse)
    {
        status.buttons |= mouse->button;
        status.x = USB_MAX((int32_t)status.x + mouse->dx, 0);
        status.y = USB_MAX((int32_t)status.y + mouse->dy, 0);
        mouse->dx = 0;
        mouse->dy = 0;
        wheel += mouse->wheel;
        mouse->wheel = 0;

        mouse = mouse->next;
    }

    if (status.buttons != hidh_mouse_status.buttons || status.x != hidh_mouse_status.x ||
        status.y != hidh_mouse_status.y || wheel != 0)
    {
        hidh_mouse_change_t change;
        change.dx = status.x - hidh_mouse_status.x;
        change.dy = status.y - hidh_mouse_status.y;
        change.wheel = wheel;

        hidh_mouse_status.x = status.x;
        hidh_mouse_status.y = status.y;
        hidh_mouse_status.buttons = status.buttons;

        if (changed_cb)
        {
            changed_cb(&hidh_mouse_status, &change);
        }
    }
}

static void mouse_delete_cb(hidh_instance_t *instance)
{
    mouse_handle_t *mouse = (mouse_handle_t *)instance->handle;
    usb_list_remove((void **)&mouse_list, mouse);
    memset(mouse, 0, sizeof(mouse_handle_t));
}

static void mouse_start_parse_cb(hidh_instance_t *instance)
{
    mouse_handle_t *mouse = (mouse_handle_t *)instance->handle;
    mouse->button = 0;
    mouse->dx = 0;
    mouse->dy = 0;
    mouse->wheel = 0;
}

static void mouse_get_report_cb(hidh_instance_t *instance, uint16_t page, uint16_t usage, int32_t value)
{
    mouse_handle_t *mouse = (mouse_handle_t *)instance->handle;
    if (page == HID_USAGE_PAGE_BUTTON)
    {
        if (0 < usage && usage <= 8)
        {
            mouse->button |= (value ? 1U : 0U) << (usage - 1);
        }
    }
    else if (page == HID_USAGE_PAGE_DESKTOP)
    {
        switch (usage)
        {
        case HID_DESKTOP_USAGE_X:
            mouse->dx = value;
            break;
        case HID_DESKTOP_USAGE_Y:
            mouse->dy = value;
            break;
        case HID_DESKTOP_USAGE_WHEEL:
            mouse->wheel = value;
            break;
        }
    }
}

static uint32_t mouse_set_report_cb(hidh_instance_t *instance, uint16_t page, uint16_t usage)
{
    return 0;
}

hidh_instance_t *hidh_mouse_create_instance(hidh_handle_t *hid)
{
    for (size_t i = 0; i < USB_ARRAY_SIZE(handle_pool); i++)
    {
        mouse_handle_t *mouse = &handle_pool[i];
        if (!mouse->used)
        {
            memset(mouse, 0, sizeof(mouse_handle_t));
            usb_list_append((void **)&mouse_list, mouse);
            mouse->used = true;
            mouse->hid = hid;
            mouse->instance.handle = mouse;
            mouse->instance.delete_cb = mouse_delete_cb;
            mouse->instance.start_parse_cb = mouse_start_parse_cb;
            mouse->instance.get_report_cb = mouse_get_report_cb;
            mouse->instance.set_report_cb = mouse_set_report_cb;
            return &mouse->instance;
        }
    }
    return NULL;
}

#endif // HIDH_MOUSE_EN
