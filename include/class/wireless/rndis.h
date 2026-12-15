/********************************** (C) COPYRIGHT *******************************
* File Name          : rndis.h
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : Remote NDIS definition header file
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

#ifdef __cplusplus
}
#endif

#endif // RNDIS_H
