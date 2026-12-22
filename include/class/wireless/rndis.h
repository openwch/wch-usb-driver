/********************************** (C) COPYRIGHT *******************************
* File Name          : rndis.h
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Remote NDIS definition header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef RNDIS_H
#define RNDIS_H

/* @include */
#include "usb_define.h"
#include "class/wireless/ndis.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#define RNDIS_MAJOR_VERSION           0x00000001
#define RNDIS_MINOR_VERSION           0x00000000

#define RNDIS_DF_CONNECTIONLESS       0x00000001
#define RNDIS_DF_CONNECTION_ORIENTED  0x00000002

#define RNDIS_MEDIUM_802_3            0x00000000

#define RNDIS_STATUS_SUCCESS          0x00000000
#define RNDIS_STATUS_FAILURE          0xC0000001
#define RNDIS_STATUS_INVALID_DATA     0xC0010015
#define RNDIS_STATUS_NOT_SUPPORTED    0xC00000BB
#define RNDIS_STATUS_MEDIA_CONNECT    0x4001000B
#define RNDIS_STATUS_MEDIA_DISCONNECT 0x4001000C

#define RNDIS_PACKET_MSG              0x00000001
#define RNDIS_INITIALIZE_MSG          0x00000002
#define RNDIS_INITIALIZE_CMPLT        0x80000002
#define RNDIS_HALT_MSG                0x00000003
#define RNDIS_QUERY_MSG               0x00000004
#define RNDIS_QUERY_CMPLT             0x80000004
#define RNDIS_SET_MSG                 0x00000005
#define RNDIS_SET_CMPLT               0x80000005
#define RNDIS_RESET_MSG               0x00000006
#define RNDIS_RESET_CMPLT             0x80000006
#define RNDIS_INDICATE_STATUS_MSG     0x00000007
#define RNDIS_KEEPALIVE_MSG           0x00000008
#define RNDIS_KEEPALIVE_CMPLT         0x80000008

#define RNDIS_RESPONSE_AVAILABLE      0x00000001

/* @enum */
typedef enum
{
    RNDIS_SUBCLASS = 0x01,
} rndis_subclass_t;

typedef enum
{
    RNDIS_PROTOCOL = 0x03,
} rndis_protocol_t;

/* @struct */
typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t MajorVersion;
    uint32_t MinorVersion;
    uint32_t MaxTransferSize;
} rndis_initialize_msg_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t Status;
    uint32_t MajorVersion;
    uint32_t MinorVersion;
    uint32_t DeviceFlags;
    uint32_t Medium;
    uint32_t MaxPacketsPerTransfer;
    uint32_t MaxTransferSize;
    uint32_t PacketAlignmentFactor;
    uint32_t AfListOffset;
    uint32_t AfListSize;
} rndis_initialize_cmplt_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
} rndis_halt_msg_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t Oid;
    uint32_t InformationBufferLength;
    uint32_t InformationBufferOffset;
    uint32_t DeviceVcHandle;
} rndis_query_msg_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t Status;
    uint32_t InformationBufferLength;
    uint32_t InformationBufferOffset;
} rndis_query_cmplt_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t Oid;
    uint32_t InformationBufferLength;
    uint32_t InformationBufferOffset;
    uint32_t DeviceVcHandle;
} rndis_set_msg_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t Status;
} rndis_set_cmplt_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t Reserved;
} rndis_reset_msg_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t Status;
    uint32_t AddressingReset;
} rndis_reset_cmplt_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t Status;
    uint32_t StatusBufferLength;
    uint32_t StatusBufferOffset;
} rndis_indicate_status_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
} rndis_keepalive_msg_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t RequestId;
    uint32_t Status;
} rndis_keepalive_cmplt_t;

typedef struct __attribute__((packed))
{
    uint32_t MessageType;
    uint32_t MessageLength;
    uint32_t DataOffset;
    uint32_t DataLength;
    uint32_t OOBDataOffset;
    uint32_t OOBDataLength;
    uint32_t NumOOBDataElements;
    uint32_t PerPacketInfoOffset;
    uint32_t PerPacketInfoLength;
    uint32_t VcHandle;
    uint32_t Reserved;
} rndis_data_packet_t;

/* @inline functions */

/**
 * @brief Build an out-of-band (OOB) data packet
 * 
 * @param buf The buffer to store the OOB data packet
 * @param data_len The length of the data to include in the OOB packet
 * @param total_len Pointer to store the total length of the OOB data packet
 * 
 * @return Operation result
 */
static inline bool rndis_oob_build(void *buf, size_t data_len, size_t *total_len)
{
    if (!buf || !total_len) return false;
    rndis_data_packet_t *data_pkt = (rndis_data_packet_t *)buf;
    data_pkt->MessageType = RNDIS_PACKET_MSG;
    data_pkt->MessageLength = sizeof(rndis_data_packet_t) + data_len;
    data_pkt->DataOffset = sizeof(rndis_data_packet_t) - 8;
    data_pkt->DataLength = data_len;
    data_pkt->OOBDataOffset = 0;
    data_pkt->OOBDataLength = 0;
    data_pkt->NumOOBDataElements = 0;
    data_pkt->PerPacketInfoOffset = 0;
    data_pkt->PerPacketInfoLength = 0;
    data_pkt->VcHandle = 0;
    data_pkt->Reserved = 0;
    *total_len = data_pkt->MessageLength;
    return true;
}

/**
 * @brief Parse an out-of-band (OOB) data packet
 * 
 * @param buf The buffer containing the OOB data packet
 * @param total_len The total length of the OOB data packet
 * @param offset Pointer to store the offset of the data within the OOB packet
 * @param data_len Pointer to store the length of the data within the OOB packet
 * 
 * @return Operation result
 */
static inline bool rndis_oob_parse(const void *buf, size_t total_len, size_t *offset, size_t *data_len)
{
    if (!buf || !offset || !data_len) return false;
    rndis_data_packet_t *data_pkt = (rndis_data_packet_t *)buf;
    if (total_len < sizeof(rndis_data_packet_t) || data_pkt->MessageLength != total_len) return false;
    if (data_pkt->MessageType != RNDIS_PACKET_MSG) return false;
    *offset = data_pkt->DataOffset + 8;
    *data_len = data_pkt->DataLength;
    return true;
}

#ifdef __cplusplus
}
#endif

#endif // RNDIS_H
