/********************************** (C) COPYRIGHT *******************************
* File Name          : rndish.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Remote NDIS host class driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "RNDISH"

/* @include */
#include "usb_driver.h"
#include "host/usbh_driver_private.h"

#ifdef USB_CLASS_RNDISH_DRIVER_EN

/* @define */
#ifndef RNDISH_HANDLE_POOL_SIZE
#define RNDISH_HANDLE_POOL_SIZE 1
#endif

#define CTRL_XFER_TIMEOUT        100
#define RNDIS_KEEPALIVE_INTERVAL 1000

/* @enum */
typedef enum
{
    ENUM_STAGE_IDLE,
    ENUM_STAGE_OPEN_NOTIFY_ENDP,
    ENUM_STAGE_INITIALIZE,
    ENUM_STAGE_QUERY_SUPPORTED_LIST,
    ENUM_STAGE_QUERY_MAXIMUM_FRAME_SIZE,
    ENUM_STAGE_QUERY_LINK_SPEED,
    ENUM_STAGE_QUERY_MEDIA_CONNECT_STATUS,
    ENUM_STAGE_QUERY_MAXIMUM_LIST_SIZE,
    ENUM_STAGE_QUERY_CURRENT_ADDRESS,
    ENUM_STAGE_QUERY_PERMANENT_ADDRESS,
    ENUM_STAGE_SET_CURRENT_PACKET_FILTER,
    ENUM_STAGE_SET_MULTICAST_LIST,
    ENUM_STAGE_QUERY_MAXIMUM_TOTAL_SIZE,
    ENUM_STAGE_OPEN_DATA_ENDP,
    ENUM_STAGE_ENUM_FAILED,
    ENUM_STAGE_END,
} enum_stage_t;

/* @struct */
typedef struct rndish_handle
{
    struct rndish_handle *next;
    usbh_device_t *dev;

    /* CDC_RNDIS interface information */
    const usb_desc_interface_t *ctrl_itf;
    const usb_desc_interface_t *data_itf;
    const usb_desc_endpoint_t *notify_ep;
    const usb_desc_endpoint_t *in_ep;
    const usb_desc_endpoint_t *out_ep;

    /* RNDIS initialize complete message */
    rndis_initialize_cmplt_t initialize_cmplt;

    /* Run-time context */
    bool notify_flag;
    bool connect_status;
    uint8_t enum_stage;
    size_t write_len;
    uint32_t write_timeout;
    uint32_t keepalive_tick;
    uint32_t request_id;
    uint32_t link_speed;
    uint32_t maximum_list_size;
    uint32_t maximum_frame_size;
    uint32_t maximum_total_size;
    uint32_t supported_list[64];
    uint8_t current_address[6];
    uint8_t permanent_address[6];
    rndish_connect_change_cb connect_change_cb;
    rndish_read_cb read_cb;
    rndish_write_cb write_cb;
    __attribute__((aligned(4))) uint8_t ctrl_buf[512];
    __attribute__((aligned(4))) uint8_t notify_buf[64];
} rndish_handle_t;

/* @global */
static rndish_handle_t *rndis_list = NULL;
static rndish_handle_t handle_pool[RNDISH_HANDLE_POOL_SIZE] = {0};

/* @function declarations */
static bool rndis_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len);
static bool rndis_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num);
static void rndis_drv_notify_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);
static void rndis_drv_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);
static void rndis_drv_write_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);

static const usbh_drv_info_t rndis_drv_info = {
    .vid = 0x0000,
    .pid = 0x0000,
    .dev_class = 0x00,
    .dev_subclass = 0x00,
    .dev_protocol = 0x00,
    .itf_class = USB_CLASS_WIRELESS_CONTROLLER,
    .itf_subclass = RNDIS_SUBCLASS,
    .itf_protocol = RNDIS_PROTOCOL,
    .match_bitmap = (USBH_DRV_MATCH_ITF_CLASS | USBH_DRV_MATCH_ITF_SUBCLASS | USBH_DRV_MATCH_ITF_PROTOCOL),
    .bind = rndis_drv_bind_cb,
    .unbind = rndis_drv_unbind_cb,
};

static bool send_encapsulated_command(rndish_handle_t *rndis, void *msg, size_t len, usbh_ctrl_xfer_cb cb)
{
    usb_setup_t *request = &rndis->dev->ctrl_setup;
    request->bmRequestType = USB_SET_REQ(USB_DIR_OUT, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
    request->bRequest = CDC_REQ_SEND_ENCAPSULATED_COMMAND;
    request->wValue = 0;
    request->wIndex = rndis->ctrl_itf->bInterfaceNumber;
    request->wLength = len;
    return usbh_ctrl_xfer(rndis->dev, rndis, request, msg, CTRL_XFER_TIMEOUT, cb);
}

static bool get_encapsulated_response(rndish_handle_t *rndis, void *msg, size_t len, usbh_ctrl_xfer_cb cb)
{
    usb_setup_t *request = &rndis->dev->ctrl_setup;
    request->bmRequestType = USB_SET_REQ(USB_DIR_IN, USB_REQ_TYPE_CLASS, USB_REQ_RCPT_INTERFACE);
    request->bRequest = CDC_REQ_GET_ENCAPSULATED_RESPONSE;
    request->wValue = 0;
    request->wIndex = rndis->ctrl_itf->bInterfaceNumber;
    request->wLength = sizeof(rndis->ctrl_buf);
    return usbh_ctrl_xfer(rndis->dev, rndis, request, rndis->ctrl_buf, CTRL_XFER_TIMEOUT, cb);
}

static bool query_oid(rndish_handle_t *rndis, uint32_t oid, usbh_ctrl_xfer_cb cb)
{
    rndis_query_msg_t *msg = (rndis_query_msg_t *)rndis->ctrl_buf;
    memset(msg, 0, sizeof(rndis_query_msg_t));
    msg->MessageType = RNDIS_QUERY_MSG;
    msg->MessageLength = sizeof(rndis_query_msg_t);
    msg->RequestId = ++rndis->request_id;
    msg->Oid = oid;
    msg->InformationBufferLength = 0;
    msg->InformationBufferOffset = offsetof(rndis_query_msg_t, InformationBufferOffset);
    msg->DeviceVcHandle = 0;
    return send_encapsulated_command(rndis, msg, sizeof(rndis_query_msg_t), cb);
}

static bool set_oid(rndish_handle_t *rndis, uint32_t oid, const void *data, size_t len, usbh_ctrl_xfer_cb cb)
{
    rndis_set_msg_t *msg = (rndis_set_msg_t *)rndis->ctrl_buf;
    memset(msg, 0, sizeof(rndis_set_msg_t) + len);
    msg->MessageType = RNDIS_SET_MSG;
    msg->MessageLength = sizeof(rndis_set_msg_t) + len;
    msg->RequestId = ++rndis->request_id;
    msg->Oid = oid;
    msg->InformationBufferLength = len;
    msg->InformationBufferOffset = offsetof(rndis_set_msg_t, InformationBufferOffset);
    msg->DeviceVcHandle = 0;
    memcpy(msg + 1, data, len);
    return send_encapsulated_command(rndis, msg, sizeof(rndis_set_msg_t) + len, cb);
}

static bool query_oid_cmplt_check(rndish_handle_t *rndis, const rndis_query_cmplt_t *cmplt, size_t len)
{
    if (cmplt->MessageType != RNDIS_QUERY_CMPLT) return false;
    if (cmplt->MessageLength < sizeof(rndis_query_cmplt_t) || cmplt->MessageLength != len) return false;
    if (cmplt->MessageLength != cmplt->InformationBufferOffset + 8 + cmplt->InformationBufferLength) return false;
    if (cmplt->RequestId != rndis->request_id || cmplt->Status != RNDIS_STATUS_SUCCESS) return false;
    return true;
}

static bool set_oid_cmplt_check(rndish_handle_t *rndis, const rndis_set_cmplt_t *cmplt, size_t len)
{
    if (cmplt->MessageType != RNDIS_SET_CMPLT) return false;
    if (cmplt->MessageLength < sizeof(rndis_set_cmplt_t) || cmplt->MessageLength != len) return false;
    if (cmplt->RequestId != rndis->request_id || cmplt->Status != RNDIS_STATUS_SUCCESS) return false;
    return true;
}

static void enum_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    rndish_handle_t *rndis = (rndish_handle_t *)handle;
    if (!rst)
    {
        USB_LOGE("Handle %p: Enumeration control transfer failed at stage %d", rndis, rndis->enum_stage);
        rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
        return;
    }

    if (setup->bRequest == CDC_REQ_SEND_ENCAPSULATED_COMMAND) return;

    switch (rndis->enum_stage)
    {
    case ENUM_STAGE_INITIALIZE:
    {
        rndis_initialize_cmplt_t *cmplt = (rndis_initialize_cmplt_t *)rndis->ctrl_buf;
        if (cmplt->MessageType == RNDIS_INITIALIZE_CMPLT && cmplt->MessageLength == sizeof(rndis_initialize_cmplt_t) &&
            cmplt->RequestId == rndis->request_id && cmplt->Status == RNDIS_STATUS_SUCCESS &&
            cmplt->MajorVersion <= RNDIS_MAJOR_VERSION && cmplt->MinorVersion <= RNDIS_MINOR_VERSION &&
            cmplt->Medium == RNDIS_MEDIUM_802_3)
        {
            memcpy(&rndis->initialize_cmplt, cmplt, sizeof(rndis_initialize_cmplt_t));
            USB_LOGI("Handle %p: RNDIS initialized successfully", rndis);
            rndis->enum_stage = ENUM_STAGE_QUERY_SUPPORTED_LIST;
            query_oid(rndis, OID_GEN_SUPPORTED_LIST, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: RNDIS initialize failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_SUPPORTED_LIST:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(&rndis->supported_list, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->supported_list)));
            USB_LOGI("Handle %p: Queried supported list", rndis);
            rndis->enum_stage = ENUM_STAGE_QUERY_MAXIMUM_FRAME_SIZE;
            query_oid(rndis, OID_GEN_MAXIMUM_FRAME_SIZE, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query supported list failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_MAXIMUM_FRAME_SIZE:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(&rndis->maximum_frame_size, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->maximum_frame_size)));
            USB_LOGI("Handle %p: Queried maximum frame size %u", rndis, rndis->maximum_frame_size);
            rndis->enum_stage = ENUM_STAGE_QUERY_LINK_SPEED;
            query_oid(rndis, OID_GEN_LINK_SPEED, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query maximum frame size failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_LINK_SPEED:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(&rndis->link_speed, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->link_speed)));
            USB_LOGI("Handle %p: Queried link speed %ubps", rndis, rndis->link_speed * 100);
            rndis->enum_stage = ENUM_STAGE_QUERY_MEDIA_CONNECT_STATUS;
            query_oid(rndis, OID_GEN_MEDIA_CONNECT_STATUS, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query link speed failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_MEDIA_CONNECT_STATUS:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            uint32_t status;
            memcpy(&status, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(status)));
            rndis->connect_status = status == NDIS_MEDIA_STATE_CONNECTED;
            USB_LOGI("Handle %p: Queried media connect status is %s", rndis,
                     rndis->connect_status ? "connected" : "disconnected");
            rndis->enum_stage = ENUM_STAGE_QUERY_MAXIMUM_LIST_SIZE;
            query_oid(rndis, OID_802_3_MAXIMUM_LIST_SIZE, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query media connect status failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_MAXIMUM_LIST_SIZE:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(&rndis->maximum_list_size, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->maximum_list_size)));
            USB_LOGI("Handle %p: Queried maximum list size %u", rndis, rndis->maximum_list_size);
            rndis->enum_stage = ENUM_STAGE_QUERY_CURRENT_ADDRESS;
            query_oid(rndis, OID_802_3_CURRENT_ADDRESS, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query maximum list size failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_CURRENT_ADDRESS:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(rndis->current_address, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->current_address)));
            USB_LOGI("Handle %p: Queried current address %02x:%02x:%02x:%02x:%02x:%02x", rndis,
                     rndis->current_address[0], rndis->current_address[1], rndis->current_address[2],
                     rndis->current_address[3], rndis->current_address[4], rndis->current_address[5]);
            rndis->enum_stage = ENUM_STAGE_QUERY_PERMANENT_ADDRESS;
            query_oid(rndis, OID_802_3_PERMANENT_ADDRESS, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query current address failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_PERMANENT_ADDRESS:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(rndis->permanent_address, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->permanent_address)));
            USB_LOGI("Handle %p: Queried permanent address %02x:%02x:%02x:%02x:%02x:%02x", rndis,
                     rndis->permanent_address[0], rndis->permanent_address[1], rndis->permanent_address[2],
                     rndis->permanent_address[3], rndis->permanent_address[4], rndis->permanent_address[5]);
            rndis->enum_stage = ENUM_STAGE_SET_CURRENT_PACKET_FILTER;
            uint32_t filter = NDIS_PACKET_TYPE_DIRECTED | NDIS_PACKET_TYPE_MULTICAST | NDIS_PACKET_TYPE_ALL_MULTICAST |
                              NDIS_PACKET_TYPE_BROADCAST;
            set_oid(rndis, OID_GEN_CURRENT_PACKET_FILTER, &filter, sizeof(filter), enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query permanent address failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_SET_CURRENT_PACKET_FILTER:
    {
        rndis_set_cmplt_t *cmplt = (rndis_set_cmplt_t *)rndis->ctrl_buf;
        if (set_oid_cmplt_check(rndis, cmplt, len))
        {
            USB_LOGI("Handle %p: Set current packet filter", rndis);
            rndis->enum_stage = ENUM_STAGE_SET_MULTICAST_LIST;
            static const uint8_t multicast_list[] = {0x33, 0x33, 0x00, 0x00, 0x00, 0x01};
            set_oid(rndis, OID_802_3_MULTICAST_LIST, multicast_list, sizeof(multicast_list), enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Set current packet filter failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_SET_MULTICAST_LIST:
    {
        rndis_set_cmplt_t *cmplt = (rndis_set_cmplt_t *)rndis->ctrl_buf;
        if (set_oid_cmplt_check(rndis, cmplt, len))
        {
            USB_LOGI("Handle %p: Set multicast list", rndis);
            rndis->enum_stage = ENUM_STAGE_QUERY_MAXIMUM_TOTAL_SIZE;
            query_oid(rndis, OID_GEN_MAXIMUM_TOTAL_SIZE, enum_ctrl_xfer_cb);
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Set multicast list failed", rndis);
        }
        break;
    }
    case ENUM_STAGE_QUERY_MAXIMUM_TOTAL_SIZE:
    {
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)rndis->ctrl_buf;
        if (query_oid_cmplt_check(rndis, cmplt, len))
        {
            memcpy(&rndis->maximum_total_size, rndis->ctrl_buf + cmplt->InformationBufferOffset + 8,
                   USB_MIN(cmplt->InformationBufferLength, sizeof(rndis->maximum_total_size)));
            USB_LOGI("Handle %p: Queried maximum total size %u", rndis, rndis->maximum_total_size);
            rndis->enum_stage = ENUM_STAGE_OPEN_DATA_ENDP;
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Query maximum total size failed", rndis);
        }
        break;
    }
    }
}

static void rndis_enum_task(rndish_handle_t *rndis)
{
    if (rndis->enum_stage >= ENUM_STAGE_OPEN_NOTIFY_ENDP)
    {
        if (!rndis->notify_flag)
        {
            usbh_endp_read(rndis->dev, rndis->notify_ep->bEndpointAddress, rndis->notify_buf, sizeof(rndis->notify_buf),
                           0);
        }
        else
        {
            if (usbh_is_ctrl_xfering(rndis->dev)) return;
            rndis->notify_flag = 0;
            get_encapsulated_response(rndis, rndis->ctrl_buf, sizeof(rndis->ctrl_buf), enum_ctrl_xfer_cb);
        }
    }

    switch (rndis->enum_stage)
    {
    case ENUM_STAGE_IDLE:
        if (usbh_endp_open(rndis->dev, rndis, rndis->notify_ep, rndis_drv_notify_cb))
        {
            rndis->enum_stage = ENUM_STAGE_OPEN_NOTIFY_ENDP;
        }
        else
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Failed to open notify endpoint", rndis);
        }
        break;

    case ENUM_STAGE_OPEN_NOTIFY_ENDP:
    {
        if (usbh_is_ctrl_xfering(rndis->dev)) return;
        rndis->enum_stage = ENUM_STAGE_INITIALIZE;
        rndis_initialize_msg_t *msg = (rndis_initialize_msg_t *)rndis->ctrl_buf;
        memset(msg, 0, sizeof(rndis_initialize_msg_t));
        msg->MessageType = RNDIS_INITIALIZE_MSG;
        msg->MessageLength = sizeof(rndis_initialize_msg_t);
        msg->RequestId = ++rndis->request_id;
        msg->MajorVersion = RNDIS_MAJOR_VERSION;
        msg->MinorVersion = RNDIS_MINOR_VERSION;
        msg->MaxTransferSize = sizeof(rndis->ctrl_buf);
        send_encapsulated_command(rndis, msg, sizeof(rndis_initialize_msg_t), enum_ctrl_xfer_cb);
        break;
    }
    case ENUM_STAGE_OPEN_DATA_ENDP:
        if (!usbh_endp_open(rndis->dev, rndis, rndis->in_ep, rndis_drv_read_cb))
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Failed to open IN endpoint", rndis);
            break;
        }
        if (!usbh_endp_open(rndis->dev, rndis, rndis->out_ep, rndis_drv_write_cb))
        {
            rndis->enum_stage = ENUM_STAGE_ENUM_FAILED;
            USB_LOGE("Handle %p: Failed to open OUT endpoint", rndis);
            break;
        }

        rndis->enum_stage = ENUM_STAGE_END;
        USB_LOGI("Handle %p: Enumeration completed", rndis);
        break;

    case ENUM_STAGE_ENUM_FAILED:
        rndis->enum_stage = ENUM_STAGE_END;
        rndis_drv_unbind_cb(rndis->dev, rndis->ctrl_itf->bInterfaceNumber);
        break;
    }
}

static void run_ctrl_xfer_cb(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len)
{
    rndish_handle_t *rndis = (rndish_handle_t *)handle;
    if (!rst || setup->bRequest == CDC_REQ_SEND_ENCAPSULATED_COMMAND) return;

    uint32_t message_type = *(uint32_t *)buf;

    switch (message_type)
    {
    case RNDIS_INDICATE_STATUS_MSG:
    {
        rndis_indicate_status_t *status = (rndis_indicate_status_t *)rndis->ctrl_buf;
        if (status->MessageType == RNDIS_INDICATE_STATUS_MSG)
        {
            rndis->connect_status = status->Status == RNDIS_STATUS_MEDIA_CONNECT;
            USB_LOGI("Handle %p: Connect status changed to %s", rndis,
                     rndis->connect_status ? "connected" : "disconnected");
            if (rndis->connect_change_cb)
            {
                rndis->connect_change_cb(rndis, rndis->connect_status);
            }
        }
        break;
    }

    case RNDIS_KEEPALIVE_CMPLT:
    {
        rndis_keepalive_cmplt_t *cmplt = (rndis_keepalive_cmplt_t *)rndis->ctrl_buf;
        if (cmplt->MessageType == RNDIS_KEEPALIVE_CMPLT && cmplt->MessageLength == sizeof(rndis_keepalive_cmplt_t) &&
            cmplt->RequestId == rndis->request_id && cmplt->Status == RNDIS_STATUS_SUCCESS)
        {
            // Keepalive response received successfully
        }
        break;
    }
    }
}

static void rndis_run_task(rndish_handle_t *rndis)
{
    if (rndis->notify_flag)
    {
        if (usbh_is_ctrl_xfering(rndis->dev)) return;
        rndis->notify_flag = 0;
        get_encapsulated_response(rndis, rndis->ctrl_buf, sizeof(rndis->ctrl_buf), run_ctrl_xfer_cb);
    }
    else
    {
        usbh_endp_read(rndis->dev, rndis->notify_ep->bEndpointAddress, rndis->notify_buf, sizeof(rndis->notify_buf), 0);

        if (usbh_is_ctrl_xfering(rndis->dev)) return;
        uint32_t timestamp = usbh_drv_get_timestamp(rndis->dev->host);
        if (timestamp - rndis->keepalive_tick >= RNDIS_KEEPALIVE_INTERVAL)
        {
            rndis->keepalive_tick = timestamp;
            rndis_keepalive_msg_t *msg = (rndis_keepalive_msg_t *)rndis->ctrl_buf;
            memset(msg, 0, sizeof(rndis_keepalive_msg_t));
            msg->MessageType = RNDIS_KEEPALIVE_MSG;
            msg->MessageLength = sizeof(rndis_keepalive_msg_t);
            msg->RequestId = ++rndis->request_id;
            send_encapsulated_command(rndis, msg, sizeof(rndis_keepalive_msg_t), run_ctrl_xfer_cb);
        }
    }
}

void rndish_drv_task(void)
{
    rndish_handle_t *rndis = rndis_list;
    while (rndis)
    {
        rndish_handle_t *next = rndis->next;
        if (!rndis->dev->suspended)
        {
            if (rndis->enum_stage < ENUM_STAGE_END)
            {
                rndis_enum_task(rndis);
            }
            else
            {
                rndis_run_task(rndis);
            }
        }
        rndis = next;
    }
}

bool rndish_drv_open(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_register_driver(h, &rndis_drv_info);
}

bool rndish_drv_close(usbh_handle_t *h)
{
    if (!h) return false;
    return usbh_unregister_driver(h, &rndis_drv_info);
}

size_t rndish_get_count(void)
{
    size_t count = 0;
    rndish_handle_t *rndis = rndis_list;
    while (rndis)
    {
        if (rndis->enum_stage >= ENUM_STAGE_END) count++;
        rndis = rndis->next;
    }
    return count;
}

rndish_handle_t *rndish_get_handle(size_t index)
{
    size_t i = 0;
    rndish_handle_t *rndis = rndis_list;
    while (rndis)
    {
        if (rndis->enum_stage >= ENUM_STAGE_END)
        {
            if (i == index) return rndis;
            i++;
        }
        rndis = rndis->next;
    }
    return NULL;
}

const uint8_t *rndish_get_mac_addr(rndish_handle_t *rndis)
{
    if (!rndis) return NULL;
    return rndis->current_address;
}

bool rndish_is_connected(rndish_handle_t *rndis)
{
    if (!rndis) return false;
    return rndis->connect_status;
}

uint32_t rndish_get_speed(rndish_handle_t *rndis)
{
    if (!rndis) return 0;
    return rndis->link_speed * 100;
}

uint32_t rndish_get_maximum_total_size(rndish_handle_t *rndis)
{
    if (!rndis) return 0;
    return rndis->maximum_total_size;
}

bool rndish_register_connect_change_cb(rndish_handle_t *rndis, rndish_connect_change_cb cb)
{
    if (!rndis) return false;
    rndis->connect_change_cb = cb;
    return true;
}

bool rndish_read(rndish_handle_t *rndis, void *buf, size_t len, uint32_t timeout, rndish_read_cb cb)
{
    if (!rndis || !buf || len == 0 || !rndis->connect_status) return false;
    if (usbh_is_endp_xfering(rndis->dev, rndis->in_ep->bEndpointAddress)) return false;
    rndis->read_cb = cb;
    return usbh_endp_read(rndis->dev, rndis->in_ep->bEndpointAddress, buf, len, timeout);
}

bool rndish_write(rndish_handle_t *rndis, void *buf, size_t len, uint32_t timeout, rndish_write_cb cb)
{
    if (!rndis || !buf || len == 0 || !rndis->connect_status) return false;
    if (usbh_is_endp_xfering(rndis->dev, rndis->out_ep->bEndpointAddress)) return false;
    rndis_data_packet_t *data_pkt = (rndis_data_packet_t *)buf;
    data_pkt->MessageType = RNDIS_PACKET_MSG;
    data_pkt->MessageLength = sizeof(rndis_data_packet_t) + len;
    data_pkt->DataOffset = sizeof(rndis_data_packet_t) - 8;
    data_pkt->DataLength = len;
    data_pkt->OOBDataOffset = 0;
    data_pkt->OOBDataLength = 0;
    data_pkt->NumOOBDataElements = 0;
    data_pkt->PerPacketInfoOffset = 0;
    data_pkt->PerPacketInfoLength = 0;
    data_pkt->VcHandle = 0;
    data_pkt->Reserved = 0;
    rndis->write_cb = cb;
    rndis->write_timeout = timeout;
    return usbh_endp_write(rndis->dev, rndis->out_ep->bEndpointAddress, buf, data_pkt->MessageLength, timeout);
}

static rndish_handle_t *handle_alloc(void)
{
    for (size_t i = 0; i < USB_ARRAY_SIZE(handle_pool); i++)
    {
        rndish_handle_t *rndis = &handle_pool[i];
        if (rndis->dev == NULL)
        {
            memset(rndis, 0, sizeof(rndish_handle_t));
            return rndis;
        }
    }
    return NULL;
}

static bool rndis_drv_bind_cb(usbh_device_t *dev, const void *desc, uint16_t len)
{
    if (!dev || dev->speed == USB_SPEED_LOW || !desc || len == 0) return false;

    const usb_desc_interface_t *ctrl_itf = NULL;
    const usb_desc_interface_t *data_itf = NULL;
    const usb_desc_endpoint_t *notify_ep = NULL;
    const usb_desc_endpoint_t *in_ep = NULL;
    const usb_desc_endpoint_t *out_ep = NULL;

    uint8_t curr_itf_type = 0;
    uint8_t endp_count = 0;
    const cdc_desc_call_management_t *cm_desc = NULL;
    const cdc_desc_union_t *union_desc = NULL;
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
            if (curr_itf->bInterfaceClass == USB_CLASS_WIRELESS_CONTROLLER)
            {
                if (curr_itf->bNumEndpoints > 1) return false;
                if (curr_itf->bAlternateSetting != 0) break;
                ctrl_itf = curr_itf;
                endp_count = curr_itf->bNumEndpoints;
                curr_itf_type = USB_CLASS_WIRELESS_CONTROLLER;
            }
            else if (curr_itf->bInterfaceClass == USB_CLASS_CDC_DATA)
            {
                if (!cm_desc || cm_desc->bDataInterface != curr_itf->bInterfaceNumber) return false;
                if (!union_desc || union_desc->bSubordinateInterface[0] != curr_itf->bInterfaceNumber) return false;
                if (curr_itf->bNumEndpoints > 2) return false;
                if (curr_itf->bAlternateSetting != 0) break;
                data_itf = curr_itf;
                endp_count = curr_itf->bNumEndpoints;
                curr_itf_type = USB_CLASS_CDC_DATA;
            }
            else
            {
                return false;
            }
            break;
        }

        case USB_DESC_ENDPOINT:
        {
            const usb_desc_endpoint_t *ep_desc = (const usb_desc_endpoint_t *)curr;
            uint8_t endp_dir = USB_ENDP_DIR(ep_desc->bEndpointAddress);
            uint8_t endp_type = USB_ENDP_GET_TYPE(ep_desc->bmAttributes);
            if (curr_itf_type == USB_CLASS_WIRELESS_CONTROLLER)
            {
                if (!endp_dir || endp_type != USB_ENDP_TYPE_INTR) return false;
                if (!endp_count) break;
                endp_count--;
                notify_ep = ep_desc;
            }
            else if (curr_itf_type == USB_CLASS_CDC_DATA)
            {
                if (endp_type != USB_ENDP_TYPE_BULK) return false;
                if (!endp_count) break;
                endp_count--;
                const usb_desc_endpoint_t **target_ep = endp_dir ? &in_ep : &out_ep;
                *target_ep = ep_desc;
            }
            break;
        }

        case USB_DESC_CS_INTERFACE:
        {
            uint8_t sub_type = curr[2];
            if (sub_type == CDC_DESC_HEADER)
            {
                cdc_desc_header_t *header_desc = (cdc_desc_header_t *)curr;
                if (header_desc->bLength < sizeof(cdc_desc_header_t)) return false;
            }
            else if (sub_type == CDC_DESC_UNION)
            {
                union_desc = (cdc_desc_union_t *)curr;
                if (union_desc->bLength < sizeof(cdc_desc_union_t) + 1) return false;
                if (union_desc->bControlInterface != ctrl_itf->bInterfaceNumber) return false;
            }
            else if (sub_type == CDC_DESC_CALL_MANAGEMENT)
            {
                cm_desc = (cdc_desc_call_management_t *)curr;
                if (cm_desc->bLength < sizeof(cdc_desc_call_management_t)) return false;
            }
            break;
        }
        }

        curr += len;
    }

    if (!ctrl_itf || !data_itf || !notify_ep || !in_ep || !out_ep) return false;

    /* Allocate and initialize a new rndis handle */
    rndish_handle_t *rndis = handle_alloc();
    if (!rndis)
    {
        USB_LOGE("Handle %p: Failed to allocate rndis handle", dev);
        return false;
    }

    rndis->dev = dev;
    rndis->ctrl_itf = ctrl_itf;
    rndis->data_itf = data_itf;
    rndis->notify_ep = notify_ep;
    rndis->in_ep = in_ep;
    rndis->out_ep = out_ep;
    usb_list_append((void **)&rndis_list, rndis);
    return true;
}

static bool rndis_drv_unbind_cb(usbh_device_t *dev, uint8_t itf_num)
{
    rndish_handle_t *rndis = rndis_list;
    while (rndis)
    {
        rndish_handle_t *next = rndis->next;
        if (rndis->dev == dev && (itf_num == USBH_DRV_ALL_INTERFACE || rndis->ctrl_itf->bInterfaceNumber == itf_num))
        {
            usbh_endp_close(rndis->dev, rndis->notify_ep->bEndpointAddress);
            usbh_endp_close(rndis->dev, rndis->in_ep->bEndpointAddress);
            usbh_endp_close(rndis->dev, rndis->out_ep->bEndpointAddress);
            usb_list_remove((void **)&rndis_list, rndis);
            memset(rndis, 0, sizeof(rndish_handle_t));
        }
        rndis = next;
    }
    return true;
}

static void rndis_drv_notify_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    rndish_handle_t *rndis = (rndish_handle_t *)handle;
    static const uint32_t response_available[] = {RNDIS_RESPONSE_AVAILABLE, 0x00000000};
    if (rst && len == sizeof(response_available) && memcmp(buf, response_available, sizeof(response_available)) == 0)
    {
        rndis->notify_flag = true;
    }
}

static void rndis_drv_read_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    rndish_handle_t *rndis = (rndish_handle_t *)handle;
    if (rst && rndis->read_cb)
    {
        rndis_data_packet_t *data_pkt = (rndis_data_packet_t *)buf;
        if (len >= sizeof(rndis_data_packet_t) && data_pkt->MessageType == RNDIS_PACKET_MSG &&
            data_pkt->MessageLength == len)
        {
            rndis->read_cb(rndis, (uint8_t *)buf + data_pkt->DataOffset + 8, data_pkt->DataLength);
        }
    }
}

static void rndis_drv_write_cb(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len)
{
    rndish_handle_t *rndis = (rndish_handle_t *)handle;
    if (rst && rndis->connect_status)
    {
        if (len && len % USB_ENDP_GET_MPS(rndis->out_ep->wMaxPacketSize) == 0)
        {
            rndis->write_len = len;
            usbh_endp_write(rndis->dev, rndis->out_ep->bEndpointAddress, buf, 0, rndis->write_timeout);
        }
        else if (rndis->write_cb)
        {
            rndis_data_packet_t *data_pkt = (rndis_data_packet_t *)buf;
            rndis->write_cb(rndis, (uint8_t *)buf + data_pkt->DataOffset + 8, data_pkt->DataLength);
        }
    }
}

#endif // USB_CLASS_RNDISH_DRIVER_EN
