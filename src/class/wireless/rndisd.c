/********************************** (C) COPYRIGHT *******************************
* File Name          : rndisd.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Remote NDIS device class driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @define */
#define USB_LOG_TAG "RNDISD"

/* @include */
#include "usb_driver.h"
#include "device/usbd_driver_private.h"

#ifdef USB_CLASS_RNDISD_DRIVER_EN

/* @global */
static const uint32_t response_available[] = {RNDIS_RESPONSE_AVAILABLE, 0x00000000};
static const uint32_t supported_oids[] = {
    OID_GEN_SUPPORTED_LIST,
    OID_GEN_HARDWARE_STATUS,
    OID_GEN_MEDIA_SUPPORTED,
    OID_GEN_MEDIA_IN_USE,
    OID_GEN_MAXIMUM_FRAME_SIZE,
    OID_GEN_LINK_SPEED,
    OID_GEN_TRANSMIT_BLOCK_SIZE,
    OID_GEN_RECEIVE_BLOCK_SIZE,
    OID_GEN_VENDOR_ID,
    OID_GEN_VENDOR_DESCRIPTION,
    OID_GEN_VENDOR_DRIVER_VERSION,
    OID_GEN_CURRENT_PACKET_FILTER,
    OID_GEN_MAXIMUM_TOTAL_SIZE,
    OID_GEN_MEDIA_CONNECT_STATUS,
    OID_GEN_XMIT_OK,
    OID_GEN_RCV_OK,
    OID_GEN_XMIT_ERROR,
    OID_GEN_RCV_ERROR,
    OID_GEN_RCV_NO_BUFFER,
    OID_802_3_PERMANENT_ADDRESS,
    OID_802_3_CURRENT_ADDRESS,
    OID_802_3_MULTICAST_LIST,
    OID_802_3_MAXIMUM_LIST_SIZE,
};

static uint32_t oid_query(rndisd_handle_t *h, uint32_t oid, void *buf, uint32_t *len)
{
    switch (oid)
    {
    case OID_GEN_SUPPORTED_LIST:
    {
        memcpy(buf, supported_oids, sizeof(supported_oids));
        *len = sizeof(supported_oids);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_HARDWARE_STATUS:
    {
        uint32_t hardware_status = NDIS_HARDWARE_STATUS_READY;
        memcpy(buf, &hardware_status, sizeof(hardware_status));
        *len = sizeof(hardware_status);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_MEDIA_SUPPORTED:
    case OID_GEN_MEDIA_IN_USE:
    {
        uint32_t media_supported = NDIS_MEDIUM_802_3;
        memcpy(buf, &media_supported, sizeof(media_supported));
        *len = sizeof(media_supported);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_MAXIMUM_FRAME_SIZE:
    case OID_GEN_TRANSMIT_BLOCK_SIZE:
    case OID_GEN_RECEIVE_BLOCK_SIZE:
    {
        uint32_t maximum_frame_size = 1500;
        memcpy(buf, &maximum_frame_size, sizeof(maximum_frame_size));
        *len = sizeof(maximum_frame_size);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_LINK_SPEED:
    {
        uint32_t link_speed = 0;
        if (h->eth_get_link_speed)
        {
            link_speed = h->eth_get_link_speed(h) / 100;
        }
        memcpy(buf, &link_speed, sizeof(link_speed));
        *len = sizeof(link_speed);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_VENDOR_ID:
    {
        uint32_t vendor_id = 0x00FFFFFF;
        memcpy(buf, &vendor_id, sizeof(vendor_id));
        *len = sizeof(vendor_id);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_VENDOR_DESCRIPTION:
    {
        memcpy(buf, h->vendor_description, sizeof(h->vendor_description));
        *len = strlen(h->vendor_description) + 1;
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_VENDOR_DRIVER_VERSION:
    {
        uint32_t vendor_driver_version = USB_DRIVER_VERSION_NUMBER;
        memcpy(buf, &vendor_driver_version, sizeof(vendor_driver_version));
        *len = sizeof(vendor_driver_version);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_CURRENT_PACKET_FILTER:
    {
        memcpy(buf, &h->packet_filter, sizeof(h->packet_filter));
        *len = sizeof(h->packet_filter);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_MAXIMUM_TOTAL_SIZE:
    {
        uint32_t maximum_total_size = RNDISD_DATA_BUF_SIZE;
        memcpy(buf, &maximum_total_size, sizeof(maximum_total_size));
        *len = sizeof(maximum_total_size);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_MEDIA_CONNECT_STATUS:
    {
        uint32_t status = NDIS_MEDIA_STATE_DISCONNECTED;
        if (h->eth_is_connected)
        {
            status = h->eth_is_connected(h) ? NDIS_MEDIA_STATE_CONNECTED : NDIS_MEDIA_STATE_DISCONNECTED;
        }
        memcpy(buf, &status, sizeof(status));
        *len = sizeof(status);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_XMIT_OK:
    {
        memcpy(buf, &h->tx_ok, sizeof(h->tx_ok));
        *len = sizeof(h->tx_ok);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_RCV_OK:
    {
        memcpy(buf, &h->rx_ok, sizeof(h->rx_ok));
        *len = sizeof(h->rx_ok);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_XMIT_ERROR:
    {
        memcpy(buf, &h->tx_err, sizeof(h->tx_err));
        *len = sizeof(h->tx_err);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_RCV_ERROR:
    {
        memcpy(buf, &h->rx_err, sizeof(h->rx_err));
        *len = sizeof(h->rx_err);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_GEN_RCV_NO_BUFFER:
    {
        uint32_t rcv_no_buffer = 0;
        memcpy(buf, &rcv_no_buffer, sizeof(rcv_no_buffer));
        *len = sizeof(rcv_no_buffer);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_802_3_PERMANENT_ADDRESS:
    case OID_802_3_CURRENT_ADDRESS:
    {
        memcpy(buf, h->mac_addr, sizeof(h->mac_addr));
        *len = sizeof(h->mac_addr);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_802_3_MULTICAST_LIST:
    {
        uint32_t multicast_list = 0;
        memcpy(buf, &multicast_list, sizeof(multicast_list));
        *len = sizeof(multicast_list);
        return RNDIS_STATUS_SUCCESS;
    }

    case OID_802_3_MAXIMUM_LIST_SIZE:
    {
        uint32_t maximum_list_size = 1;
        memcpy(buf, &maximum_list_size, sizeof(maximum_list_size));
        *len = sizeof(maximum_list_size);
        return RNDIS_STATUS_SUCCESS;
    }

    default:
    {
        *len = 0;
        return RNDIS_STATUS_NOT_SUPPORTED;
    }
    }
}

static uint32_t oid_set(rndisd_handle_t *h, uint32_t oid, void *buf, uint32_t len)
{
    switch (oid)
    {
    case OID_GEN_CURRENT_PACKET_FILTER:
        memcpy(&h->packet_filter, buf, sizeof(h->packet_filter));
        return RNDIS_STATUS_SUCCESS;

    case OID_GEN_SUPPORTED_LIST:
    case OID_GEN_HARDWARE_STATUS:
    case OID_GEN_MEDIA_SUPPORTED:
    case OID_GEN_MEDIA_IN_USE:
    case OID_GEN_MAXIMUM_FRAME_SIZE:
    case OID_GEN_LINK_SPEED:
    case OID_GEN_TRANSMIT_BLOCK_SIZE:
    case OID_GEN_RECEIVE_BLOCK_SIZE:
    case OID_GEN_VENDOR_ID:
    case OID_GEN_VENDOR_DESCRIPTION:
    case OID_GEN_VENDOR_DRIVER_VERSION:
    case OID_GEN_MAXIMUM_TOTAL_SIZE:
    case OID_GEN_MEDIA_CONNECT_STATUS:
    case OID_GEN_XMIT_OK:
    case OID_GEN_RCV_OK:
    case OID_GEN_XMIT_ERROR:
    case OID_GEN_RCV_ERROR:
    case OID_GEN_RCV_NO_BUFFER:
    case OID_802_3_PERMANENT_ADDRESS:
    case OID_802_3_CURRENT_ADDRESS:
    case OID_802_3_MULTICAST_LIST:
    case OID_802_3_MAXIMUM_LIST_SIZE:
        return RNDIS_STATUS_SUCCESS;

    default:
        return RNDIS_STATUS_NOT_SUPPORTED;
    }
}

static void request_parse(rndisd_handle_t *h)
{
    bool complete = false;
    uint32_t message_type = *(uint32_t *)&h->message_buf;
    switch (message_type)
    {
    case RNDIS_INITIALIZE_MSG:
    {
        uint32_t status = RNDIS_STATUS_FAILURE;
        if (h->eth_deinit_cb)
        {
            h->eth_deinit_cb(h);
        }
        if (h->eth_init_cb)
        {
            status = h->eth_init_cb(h) ? RNDIS_STATUS_SUCCESS : RNDIS_STATUS_FAILURE;
        }

        USB_LOGI("Handle %p: Initializing RNDIS device status: %s", h,
                 status == RNDIS_STATUS_SUCCESS ? "SUCCESS" : "FAILURE");

        rndis_initialize_msg_t *msg = (rndis_initialize_msg_t *)h->message_buf;
        rndis_initialize_cmplt_t *cmplt = (rndis_initialize_cmplt_t *)h->complete_buf;
        cmplt->MessageType = RNDIS_INITIALIZE_CMPLT;
        cmplt->MessageLength = sizeof(rndis_initialize_cmplt_t);
        cmplt->RequestId = msg->RequestId;
        cmplt->Status = status;
        cmplt->MajorVersion = RNDIS_MAJOR_VERSION;
        cmplt->MinorVersion = RNDIS_MINOR_VERSION;
        cmplt->DeviceFlags = RNDIS_DF_CONNECTIONLESS;
        cmplt->Medium = RNDIS_MEDIUM_802_3;
        cmplt->MaxPacketsPerTransfer = 1;
        cmplt->MaxTransferSize = RNDISD_DATA_BUF_SIZE;
        cmplt->PacketAlignmentFactor = 2;
        cmplt->AfListOffset = 0;
        cmplt->AfListSize = 0;
        complete = true;
        break;
    }
    case RNDIS_HALT_MSG:
    {
        USB_LOGI("Handle %p: Halting RNDIS device", h);
        if (h->eth_deinit_cb)
        {
            h->eth_deinit_cb(h);
        }
        break;
    }
    case RNDIS_QUERY_MSG:
    {
        uint32_t buf_len = 0;
        rndis_query_msg_t *msg = (rndis_query_msg_t *)h->message_buf;
        rndis_query_cmplt_t *cmplt = (rndis_query_cmplt_t *)h->complete_buf;
        USB_LOGI("Handle %p: Processing RNDIS query message OID: 0x%08X", h, msg->Oid);
        uint32_t status = oid_query(h, msg->Oid, h->complete_buf + sizeof(rndis_query_cmplt_t), &buf_len);
        cmplt->MessageType = RNDIS_QUERY_CMPLT;
        cmplt->MessageLength = sizeof(rndis_query_cmplt_t) + buf_len;
        cmplt->RequestId = msg->RequestId;
        cmplt->Status = status;
        cmplt->InformationBufferLength = buf_len;
        cmplt->InformationBufferOffset = 16;
        complete = true;
        break;
    }
    case RNDIS_SET_MSG:
    {
        rndis_set_msg_t *msg = (rndis_set_msg_t *)h->message_buf;
        rndis_set_cmplt_t *cmplt = (rndis_set_cmplt_t *)h->complete_buf;
        USB_LOGI("Handle %p: Processing RNDIS set message OID: 0x%08X", h, msg->Oid);
        cmplt->MessageType = RNDIS_SET_CMPLT;
        cmplt->MessageLength = sizeof(rndis_set_cmplt_t);
        cmplt->RequestId = msg->RequestId;
        cmplt->Status = oid_set(h, msg->Oid, h->message_buf + sizeof(rndis_set_msg_t), msg->InformationBufferLength);
        complete = true;
        break;
    }
    case RNDIS_RESET_MSG:
    {
        USB_LOGI("Handle %p: Processing RNDIS reset message", h);
        uint32_t status = RNDIS_STATUS_FAILURE;
        if (h->eth_deinit_cb)
        {
            h->eth_deinit_cb(h);
        }
        if (h->eth_init_cb)
        {
            status = h->eth_init_cb(h) ? RNDIS_STATUS_SUCCESS : RNDIS_STATUS_FAILURE;
        }

        rndis_reset_cmplt_t *cmplt = (rndis_reset_cmplt_t *)h->complete_buf;
        cmplt->MessageType = RNDIS_RESET_CMPLT;
        cmplt->MessageLength = sizeof(rndis_reset_cmplt_t);
        cmplt->Status = status;
        cmplt->AddressingReset = 0;
        complete = true;
        break;
    }
    case RNDIS_KEEPALIVE_MSG:
    {
        USB_LOGI("Handle %p: Processing RNDIS keepalive message", h);
        rndis_keepalive_msg_t *msg = (rndis_keepalive_msg_t *)h->message_buf;
        rndis_keepalive_cmplt_t *cmplt = (rndis_keepalive_cmplt_t *)h->complete_buf;
        cmplt->MessageType = RNDIS_KEEPALIVE_CMPLT;
        cmplt->MessageLength = sizeof(rndis_keepalive_cmplt_t);
        cmplt->RequestId = msg->RequestId;
        cmplt->Status = RNDIS_STATUS_SUCCESS;
        complete = true;
        break;
    }
    }

    if (complete)
    {
        usbd_endp_write(h->usbd_handle, h->notify_ep->bEndpointAddress, response_available, sizeof(response_available));
    }
}

static bool ctrl_xfer_setup(void *handle, const usb_setup_t *setup, void **buf, size_t *len)
{
    rndisd_handle_t *h = (rndisd_handle_t *)handle;

    if (USB_GET_REQ_TYPE(setup->bmRequestType) == USB_REQ_TYPE_CLASS)
    {
        switch (setup->bRequest)
        {
        case CDC_REQ_SEND_ENCAPSULATED_COMMAND:
            h->comm_busy = true;
            *buf = &h->message_buf;
            *len = sizeof(h->message_buf);
            return true;

        case CDC_REQ_GET_ENCAPSULATED_RESPONSE:
            *buf = &h->complete_buf;
            *len = *(uint32_t *)(&h->complete_buf[4]);
            return true;
        }
    }
    return false;
}

static void ctrl_xfer_status(void *handle, const usb_setup_t *setup, void *buf, size_t len)
{
    rndisd_handle_t *h = (rndisd_handle_t *)handle;

    if (USB_GET_REQ_TYPE(setup->bmRequestType) == USB_REQ_TYPE_CLASS)
    {
        switch (setup->bRequest)
        {
        case CDC_REQ_SEND_ENCAPSULATED_COMMAND:
            request_parse(h);
            break;

        case CDC_REQ_GET_ENCAPSULATED_RESPONSE:
            h->comm_busy = false;
            break;
        }
    }
}

static void xfer_callback(void *handle, usb_endp_t endp, void *buf, size_t len)
{
    rndisd_handle_t *h = (rndisd_handle_t *)handle;
    rndis_data_packet_t *data_pkt = (rndis_data_packet_t *)buf;
    if (len >= sizeof(rndis_data_packet_t) && data_pkt->MessageType == RNDIS_PACKET_MSG &&
        data_pkt->MessageLength == len)
    {
        if (USB_ENDP_DIR(endp))
        {
            h->tx_ok++;
            if (h->write_comp_cb) h->write_comp_cb(h, (uint8_t *)buf + data_pkt->DataOffset + 8, data_pkt->DataLength);
        }
        else
        {
            h->rx_ok++;
            if (h->read_comp_cb) h->read_comp_cb(h, (uint8_t *)buf + data_pkt->DataOffset + 8, data_pkt->DataLength);
        }
    }
}

bool rndisd_drv_open(rndisd_handle_t *rndisd)
{
    if (!rndisd || !rndisd->usbd_handle || !rndisd->notify_ep || !rndisd->in_ep || !rndisd->out_ep) return false;

    usbd_ctrl_xfer_cbs_t cbs = {
        .setup = ctrl_xfer_setup,
        .data = NULL,
        .status = ctrl_xfer_status,
    };

    if (!usbd_register_itf_req_cb(rndisd->usbd_handle, rndisd, rndisd->ctrl_itf_num, &cbs)) goto unregister_itf;
    if (!usbd_endp_open(rndisd->usbd_handle, rndisd, rndisd->notify_ep, NULL)) goto close_notify_ep;
    if (!usbd_endp_open(rndisd->usbd_handle, rndisd, rndisd->in_ep, xfer_callback)) goto close_in_ep;
    if (!usbd_endp_open(rndisd->usbd_handle, rndisd, rndisd->out_ep, xfer_callback)) goto close_out_ep;

    rndisd->tx_ok = 0;
    rndisd->tx_err = 0;
    rndisd->rx_ok = 0;
    rndisd->rx_err = 0;
    rndisd->packet_filter = 0;

    USB_LOGI("Handle %p: Successfully opened RNDISD", rndisd);
    return true;

close_out_ep:
    usbd_endp_close(rndisd->usbd_handle, rndisd->out_ep->bEndpointAddress);

close_in_ep:
    usbd_endp_close(rndisd->usbd_handle, rndisd->in_ep->bEndpointAddress);

close_notify_ep:
    usbd_endp_close(rndisd->usbd_handle, rndisd->notify_ep->bEndpointAddress);

unregister_itf:
    usbd_unregister_itf_req_cb(rndisd->usbd_handle, rndisd->ctrl_itf_num);
    USB_LOGE("Handle %p: Failed to open RNDISD", rndisd);
    return false;
}

bool rndisd_drv_connection_changed(rndisd_handle_t *rndisd, bool is_connected)
{
    if (!rndisd || rndisd->comm_busy || usbd_endp_is_busy(rndisd->usbd_handle, rndisd->notify_ep->bEndpointAddress))
    {
        return false;
    }

    USB_LOGI("Handle %p: RNDIS connection changed: %s", rndisd, is_connected ? "CONNECTED" : "DISCONNECTED");
    rndis_indicate_status_t *indicate = (rndis_indicate_status_t *)rndisd->complete_buf;
    indicate->MessageType = RNDIS_INDICATE_STATUS_MSG;
    indicate->MessageLength = sizeof(rndis_indicate_status_t);
    indicate->Status = is_connected ? RNDIS_STATUS_MEDIA_CONNECT : RNDIS_STATUS_MEDIA_DISCONNECT;
    indicate->StatusBufferLength = 0;
    indicate->StatusBufferOffset = 0;
    usbd_endp_write(rndisd->usbd_handle, rndisd->notify_ep->bEndpointAddress, response_available,
                    sizeof(response_available));
    return true;
}

bool rndisd_drv_read(rndisd_handle_t *rndisd, void *buf, size_t len)
{
    return usbd_endp_read(rndisd->usbd_handle, rndisd->out_ep->bEndpointAddress, buf, len);
}

bool rndisd_drv_write(rndisd_handle_t *rndisd, const void *buf, size_t len)
{
    if (!rndisd || usbd_endp_is_busy(rndisd->usbd_handle, rndisd->in_ep->bEndpointAddress)) return false;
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
    return usbd_endp_write(rndisd->usbd_handle, rndisd->in_ep->bEndpointAddress, buf, data_pkt->MessageLength);
}

#endif // USB_CLASS_RNDISD_DRIVER_EN
