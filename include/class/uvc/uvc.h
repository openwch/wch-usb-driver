/********************************** (C) COPYRIGHT *******************************
* File Name          : uvc.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB UVC class definition header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef UVC_H
#define UVC_H

/* @include */
#include "usb_define.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#define UVC_SUPPORT_GET_REQUEST 0x01
#define UVC_SUPPORT_SET_REQUEST 0x02

#define UVC_FRAMING_INFO_FID    0x01
#define UVC_FRAMING_INFO_EOF    0x02
#define UVC_FRAMING_INFO_EOS    0x04

/* @enum */
typedef enum
{
    UVC_SUBCLASS_VIDEO_CONTROL = 0x01,
    UVC_SUBCLASS_VIDEO_STREAMING = 0x02,
    UVC_SUBCLASS_VIDEO_INTERFACE_COLLECTION = 0x03,
} uvc_subclass_t;

typedef enum
{
    UVC_PROTOCOL_UNDEFINED = 0x00,
    UVC_PROTOCOL_15 = 0x01,
} uvc_protocol_t;

typedef enum
{
    UVC_VC_DESC_HEADER = 0x01,
    UVC_VC_DESC_INPUT_TERMINAL = 0x02,
    UVC_VC_DESC_OUTPUT_TERMINAL = 0x03,
    UVC_VC_DESC_SELECTOR_UNIT = 0x04,
    UVC_VC_DESC_PROCESSING_UNIT = 0x05,
    UVC_VC_DESC_EXTENSION_UNIT = 0x06,
    UVC_VC_DESC_ENCODING_UNIT = 0x07,
} uvc_vc_desc_t;

typedef enum
{
    UVC_VS_DESC_INPUT_HEADER = 0x01,
    UVC_VS_DESC_OUTPUT_HEADER = 0x02,
    UVC_VS_DESC_STILL_IMAGE_FRAME = 0x03,
    UVC_VS_DESC_FORMAT_UNCOMPRESSED = 0x04,
    UVC_VS_DESC_FRAME_UNCOMPRESSED = 0x05,
    UVC_VS_DESC_FORMAT_MJPEG = 0x06,
    UVC_VS_DESC_FRAME_MJPEG = 0x07,
    UVC_VS_DESC_FORMAT_MPEG2TS = 0x0A,
    UVC_VS_DESC_FORMAT_DV = 0x0C,
    UVC_VS_DESC_COLORFORMAT = 0x0D,
    UVC_VS_DESC_FORMAT_FRAME_BASED = 0x10,
    UVC_VS_DESC_FRAME_FRAME_BASED = 0x11,
    UVC_VS_DESC_FORMAT_STREAM_BASED = 0x12,
    UVC_VS_DESC_FORMAT_H264 = 0x13,
    UVC_VS_DESC_FRAME_H264 = 0x14,
    UVC_VS_DESC_FORMAT_H264_SIMULCAST = 0x15,
    UVC_VS_DESC_FORMAT_VP8 = 0x16,
    UVC_VS_DESC_FRAME_VP8 = 0x17,
    UVC_VS_DESC_FORMAT_VP8_SIMULCAST = 0x18,
} uvc_vs_desc_t;

typedef enum
{
    UVC_ENDP_SUBTYPE_GENERAL = 0x01,
    UVC_ENDP_SUBTYPE_ENDPOINT = 0x02,
    UVC_ENDP_SUBTYPE_INTERRUPT = 0x03,
} uvc_endp_subtype_t;

typedef enum
{
    UVC_USB_TERMINAL_TYPE_VENDOR_SPECIFIC = 0x0100,
    UVC_USB_TERMINAL_TYPE_STREAMING = 0x0101,
} uvc_usb_terminal_type_t;

typedef enum
{
    UVC_INPUT_TERMINAL_TYPE_VENDOR_SPECIFIC = 0x0200,
    UVC_INPUT_TERMINAL_TYPE_CAMERA = 0x0201,
    UVC_INPUT_TERMINAL_TYPE_MEDIA_TRANSPORT = 0x0202,
} uvc_input_terminal_type_t;

typedef enum
{
    UVC_OUTPUT_TERMINAL_TYPE_VENDOR_SPECIFIC = 0x0300,
    UVC_OUTPUT_TERMINAL_TYPE_DISPLAY = 0x0301,
    UVC_OUTPUT_TERMINAL_TYPE_MEDIA_TRANSPORT = 0x0302,
} uvc_output_terminal_type_t;

typedef enum
{
    UVC_EXTENSION_TERMINAL_TYPE_EXTERNAL_VENDOR_SPECIFIC = 0x0400,
    UVC_EXTENSION_TERMINAL_TYPE_COMPOSITE_CONNECTOR = 0x0401,
    UVC_EXTENSION_TERMINAL_TYPE_SVIDEO_CONNECTOR = 0x0402,
    UVC_EXTENSION_TERMINAL_TYPE_COMPONENT_CONNECTOR = 0x0403,
} uvc_extension_terminal_type_t;

typedef enum
{
    UVC_REQ_SET_CUR = 0x01,
    UVC_REQ_SET_CUR_ALL = 0x11,
    UVC_REQ_GET_CUR = 0x81,
    UVC_REQ_GET_MIN = 0x82,
    UVC_REQ_GET_MAX = 0x83,
    UVC_REQ_GET_RES = 0x84,
    UVC_REQ_GET_LEN = 0x85,
    UVC_REQ_GET_INFO = 0x86,
    UVC_REQ_GET_DEF = 0x87,
    UVC_REQ_GET_CUR_ALL = 0x91,
    UVC_REQ_GET_MIN_ALL = 0x92,
    UVC_REQ_GET_MAX_ALL = 0x93,
    UVC_REQ_GET_RES_ALL = 0x94,
    UVC_REQ_GET_DEF_ALL = 0x97,
} uvc_request_t;

typedef enum
{
    UVC_VS_REQ_PROBE_CONTROL = 0x01,
    UVC_VS_REQ_COMMIT_CONTROL = 0x02,
    UVC_VS_REQ_STILL_PROBE_CONTROL = 0x03,
    UVC_VS_REQ_STILL_COMMIT_CONTROL = 0x04,
    UVC_VS_REQ_STILL_IMAGE_TRIGGER_CONTROL = 0x05,
    UVC_VS_REQ_STREAM_ERROR_CODE_CONTROL = 0x06,
    UVC_VS_REQ_GENERATE_KEY_FRAME_CONTROL = 0x07,
    UVC_VS_REQ_UPDATE_FRAME_SEGMENT_CONTROL = 0x08,
    UVC_VS_REQ_SYNC_DELAY_CONTROL = 0x09,
} uvc_vs_req_selector_t;

/* @struct */
typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint16_t bcdUVC;
    uint16_t wTotalLength;
    uint32_t dwClockFrequency;
    uint8_t bInCollection;
    uint8_t baInterfaceNr[];
} uvc_desc_vc_header_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bTerminalID;
    uint16_t wTerminalType;
    uint8_t bAssocTerminal;
    uint8_t iTerminal;
} uvc_desc_vc_input_terminal_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bTerminalID;
    uint16_t wTerminalType;
    uint8_t bAssocTerminal;
    uint8_t bSourceID;
    uint8_t iTerminal;
} uvc_desc_vc_output_terminal_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bTerminalID;
    uint16_t wTerminalType;
    uint8_t bAssocTerminal;
    uint8_t iTerminal;
    uint16_t wObjectiveFocalLengthMin;
    uint16_t wObjectiveFocalLengthMax;
    uint16_t wOcularFocalLength;
    uint8_t bControlSize;
    uint8_t bmControls[3];
} uvc_desc_vc_camera_terminal_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bUnitID;
    uint8_t bNrInPins;
    // uint8_t baSourceID[];
    uint8_t iSelector;
} uvc_desc_vc_selector_unit_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bUnitID;
    uint8_t bSourceID;
    uint16_t wMaxMultiplier;
    uint8_t bControlSize;
    uint8_t bmControls[3];
    uint8_t iProcessing;
    uint8_t bmVideoStandards;
} uvc_desc_vc_processing_unit_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bUnitID;
    uint8_t guidExtensionCode[16];
    uint8_t bNumControls;
    uint8_t bNrInPins;
    // uint8_t baSourceID[];
    uint8_t bControlSize;
    // uint8_t bmControls[];
    uint8_t iExtension;
} uvc_desc_vc_extension_unit_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bUnitID;
    uint8_t bSourceID;
    uint8_t iEncoding;
    uint8_t bControlSize;
    uint8_t bmControls[3];
    uint8_t bmControlsRuntime[3];
} uvc_desc_vc_encoding_unit_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint16_t wMaxTransferSize;
} uvc_desc_vc_interrupt_endpoint_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bNumFormats;
    uint16_t wTotalLength;
    uint8_t bEndpointAddress;
    uint8_t bmInfo;
    uint8_t bTerminalLink;
    uint8_t bStillCaptureMethod;
    uint8_t bTriggerSupport;
    uint8_t bTriggerUsage;
    uint8_t bControlSize;
    uint8_t bmaControls[];
} uvc_desc_vs_input_header_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bNumFormats;
    uint16_t wTotalLength;
    uint8_t bEndpointAddress;
    uint8_t bTerminalLink;
    uint8_t bControlSize;
    uint8_t bmaControls[];
} uvc_desc_vs_output_header_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bEndpointAddress;
    uint8_t bNumImageSizePatterns;
    // uint16_t wWidth[];
    // uint16_t wHeight[];
    uint8_t bNumCompressionPatterns;
    // uint8_t bCompressionPatterns[];
} uvc_desc_vs_still_image_frame_t;

typedef struct __attribute__((packed))
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bColorPrimaries;
    uint8_t bTransferCharacteristics;
    uint8_t bMatrixCoefficients;
} uvc_desc_vs_color_matching_t;

typedef struct __attribute__((packed))
{
    uint16_t bmHint;
    uint8_t bFormatIndex;
    uint8_t bFrameIndex;
    uint32_t dwFrameInterval;
    uint16_t wKeyFrameRate;
    uint16_t wPFrameRate;
    uint16_t wCompQuality;
    uint16_t wCompWindowSize;
    uint16_t wDelay;
    uint32_t dwMaxVideoFrameSize;
    uint32_t dwMaxPayloadTransferSize;
    uint32_t dwClockFrequency;
    uint8_t bmFramingInfo;
    uint8_t bPreferedVersion;
    uint8_t bMinVersion;
    uint8_t bMaxVersion;
    uint8_t bUsage;
    uint8_t bBitDepthLuma;
    uint8_t bmSettings;
    uint8_t bMaxNumberOfRefFramesPlus1;
    uint16_t bmRateControlModes;
    uint8_t bmLayoutPerStream[8];
} uvc_video_probe_and_commit_params_t;

#ifdef __cplusplus
}
#endif

#endif // UVC_H
