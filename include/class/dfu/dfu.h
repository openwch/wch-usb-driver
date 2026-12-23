/********************************** (C) COPYRIGHT *******************************
* File Name          : dfu.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB DFU class definition header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef DFU_H
#define DFU_H

/* @include */
#include "usb_define.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#define DFU_ATTRIBUTES_DOWNLOAD   (1 << 0)
#define DFU_ATTRIBUTES_UPLOAD     (1 << 1)
#define DFU_ATTRIBUTES_MANIFEST   (1 << 2)
#define DFU_ATTRIBUTES_WILLDETACH (1 << 3)

/* @enum */
typedef enum
{
    DFU_SUBCLASS = 0x01,
} dfu_subclass_t;

typedef enum
{
    DFU_PROTOCOL_RUNTIME = 0x01,
    DFU_PROTOCOL_DFU = 0x02,
} dfu_protocol_t;

typedef enum
{
    DFU_DESC_FUNCTIONAL = 0x21,
} dfu_desc_t;

typedef enum
{
    DFU_REQUEST_DETACH = 0x00,
    DFU_REQUEST_DNLOAD = 0x01,
    DFU_REQUEST_UPLOAD = 0x02,
    DFU_REQUEST_GETSTATUS = 0x03,
    DFU_REQUEST_CLRSTATUS = 0x04,
    DFU_REQUEST_GETSTATE = 0x05,
    DFU_REQUEST_ABORT = 0x06,
} dfu_request_t;

typedef enum
{
    DFU_STATUS_OK = 0x00,
    DFU_STATUS_ERR_TARGET = 0x01,
    DFU_STATUS_ERR_FILE = 0x02,
    DFU_STATUS_ERR_WRITE = 0x03,
    DFU_STATUS_ERR_ERASE = 0x04,
    DFU_STATUS_ERR_CHECK_ERASED = 0x05,
    DFU_STATUS_ERR_PROG = 0x06,
    DFU_STATUS_ERR_VERIFY = 0x07,
    DFU_STATUS_ERR_ADDRESS = 0x08,
    DFU_STATUS_ERR_NOTDONE = 0x09,
    DFU_STATUS_ERR_FIRMWARE = 0x0A,
    DFU_STATUS_ERR_VENDOR = 0x0B,
    DFU_STATUS_ERR_USBR = 0x0C,
    DFU_STATUS_ERR_POR = 0x0D,
    DFU_STATUS_ERR_UNKNOWN = 0x0E,
    DFU_STATUS_ERR_STALLEDPKT = 0x0F,
} dfu_status_t;

typedef enum
{
    DFU_STATE_APP_IDLE = 0x00,
    DFU_STATE_APP_DETACH = 0x01,
    DFU_STATE_DFU_IDLE = 0x02,
    DFU_STATE_DFU_DNLOAD_SYNC = 0x03,
    DFU_STATE_DFU_DNLOAD_BUSY = 0x04,
    DFU_STATE_DFU_DNLOAD_IDLE = 0x05,
    DFU_STATE_DFU_MANIFEST_SYNC = 0x06,
    DFU_STATE_DFU_MANIFEST = 0x07,
    DFU_STATE_DFU_MANIFEST_WAIT_RESET = 0x08,
    DFU_STATE_DFU_UPLOAD_IDLE = 0x09,
    DFU_STATE_DFU_ERROR = 0x0A,
} dfu_state_t;

/* @struct */
typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bmAttributes;
    uint16_t wDetachTimeOut;
    uint16_t wTransferSize;
    uint16_t bcdDFUVersion;
} dfu_desc_functional_t;

typedef struct __attribute__((packed))
{
    uint8_t bStatus;
    uint8_t bwPollTimeout[3];
    uint8_t bState;
    uint8_t iString;
} dfu_get_status_resp_t;

#ifdef __cplusplus
}
#endif

#endif // DFU_H
