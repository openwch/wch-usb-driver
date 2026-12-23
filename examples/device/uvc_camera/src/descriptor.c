/********************************** (C) COPYRIGHT *******************************
* File Name          : descriptor.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB descriptor for UVC Camera example
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @include*/
#include "usb_driver.h"

/* @global */
const usb_desc_device_t device_desc = {
    .bLength = 0x12,
    .bDescriptorType = 0x01,
    .bcdUSB = 0x0200,
    .bDeviceClass = USB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = 0x40,
    .idVendor = 0x1A86,
    .idProduct = 0xFE34,
    .bcdDevice = USB_DRIVER_VERSION_NUMBER,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

const usb_desc_qualifier_t qua_desc = {
    .bLength = 0x0A,
    .bDescriptorType = 0x06,
    .bcdUSB = 0x0200,
    .bDeviceClass = USB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = 0x40,
    .bNumConfigurations = 0x01,
    .bReserved = 0x00,
};

const uint8_t config_desc[] = {
    0x09,                                               // bLength
    USB_DESC_CONFIGURATION,                             // bDescriptorType (Configuration)
    USB_U16_TO_U8_LSB(176),                             // wTotalLength 176
    0x02,                                               // bNumInterfaces 2
    0x01,                                               // bConfigurationValue
    0x00,                                               // iConfiguration (String Index)
    0x80,                                               // bmAttributes
    0x32,                                               // bMaxPower 100mA

    0x08,                                               // bLength
    USB_DESC_INTERFACE_ASSOCIATION,                     // bDescriptorType (IAD)
    0x00,                                               // bFirstInterface
    0x02,                                               // bInterfaceCount
    USB_CLASS_VIDEO,                                    // bFunctionClass (Video)
    UVC_SUBCLASS_VIDEO_INTERFACE_COLLECTION,            // bFunctionSubClass (Video Interface Collection)
    UVC_PROTOCOL_UNDEFINED,                             // bFunctionProtocol
    0x00,                                               // iFunction (String Index)

    0x09,                                               // bLength
    USB_DESC_INTERFACE,                                 // bDescriptorType (Interface)
    0x00,                                               // bInterfaceNumber 0
    0x00,                                               // bAlternateSetting
    0x00,                                               // bNumEndpoints 0
    USB_CLASS_VIDEO,                                    // bInterfaceClass (Video)
    UVC_SUBCLASS_VIDEO_CONTROL,                         // bInterfaceSubClass (Video Control)
    UVC_PROTOCOL_15,                                    // bInterfaceProtocol
    0x00,                                               // iInterface (String Index)

    0x0D,                                               // bLength
    USB_DESC_CS_INTERFACE,                              // bDescriptorType (CS_INTERFACE)
    UVC_VC_DESC_HEADER,                                 // bDescriptorSubtype (VC_HEADER)
    USB_U16_TO_U8_LSB(0x0150),                          // bcdUVC 1.50
    USB_U16_TO_U8_LSB(40),                              // wTotalLength 40
    USB_U32_TO_U8_LSB(0),                               // dwClockFrequency 0Hz
    0x01,                                               // bInCollection
    0x01,                                               // baInterfaceNr(1) VideoStreaming Interface 1

    0x12,                                               // bLength
    USB_DESC_CS_INTERFACE,                              // bDescriptorType (CS_INTERFACE)
    UVC_VC_DESC_INPUT_TERMINAL,                         // bDescriptorSubtype (VC_INPUT_TERMINAL)
    0x01,                                               // bTerminalID
    USB_U16_TO_U8_LSB(UVC_INPUT_TERMINAL_TYPE_CAMERA),  // wTerminalType (ITT_CAMERA)
    0x00,                                               // bAssocTerminal
    0x00,                                               // iTerminal (String Index)
    USB_U16_TO_U8_LSB(0x0000),                          // wObjectiveFocalLengthMin
    USB_U16_TO_U8_LSB(0x0000),                          // wObjectiveFocalLengthMax
    USB_U16_TO_U8_LSB(0x0000),                          // wOcularFocalLength
    0x03,                                               // bControlSize
    0x00,
    0x00,
    0x00,                                               // bmControls

    0x09,                                               // bLength
    USB_DESC_CS_INTERFACE,                              // bDescriptorType (CS_INTERFACE)
    UVC_VC_DESC_OUTPUT_TERMINAL,                        // bDescriptorSubtype (VC_OUTPUT_TERMINAL)
    0x02,                                               // bTerminalID
    USB_U16_TO_U8_LSB(UVC_USB_TERMINAL_TYPE_STREAMING), // wTerminalType (TT_STREAMING)
    0x00,                                               // bAssocTerminal
    0x01,                                               // bSourceID (Input Terminal 1)
    0x00,                                               // iTerminal (String Index)

    0x09,                                               // bLength
    USB_DESC_INTERFACE,                                 // bDescriptorType (Interface)
    0x01,                                               // bInterfaceNumber 1
    0x00,                                               // bAlternateSetting
    0x00,                                               // bNumEndpoints 0
    USB_CLASS_VIDEO,                                    // bInterfaceClass (Video)
    UVC_SUBCLASS_VIDEO_STREAMING,                       // bInterfaceSubClass (Video Streaming)
    UVC_PROTOCOL_15,                                    // bInterfaceProtocol
    0x00,                                               // iInterface (String Index)

    0x0E,                                               // bLength
    USB_DESC_CS_INTERFACE,                              // bDescriptorType (CS_INTERFACE)
    UVC_VS_DESC_INPUT_HEADER,                           // bDescriptorSubtype (VS_INPUT_HEADER)
    0x01,                                               // bNumFormats
    USB_U16_TO_U8_LSB(85),                              // wTotalLength 85
    0x81,                                               // bEndpointAddress (EP1 IN)
    0x00,                                               // bmInfo
    0x02,                                               // bTerminalLink (Output Terminal 2)
    0x00,                                               // bStillCaptureMethod
    0x00,                                               // bTriggerSupport
    0x00,                                               // bTriggerUsage
    0x01,                                               // bControlSize
    0x00,                                               // bmaControls(0)

    0x1B,                                               // bLength
    USB_DESC_CS_INTERFACE,                              // bDescriptorType (CS_INTERFACE)
    UVC_VS_DESC_FORMAT_UNCOMPRESSED,                    // bDescriptorSubtype (VS_FORMAT_UNCOMPRESSED)
    0x01,                                               // bFormatIndex
    0x01,                                               // bNumFrameDescriptors
    0x59,
    0x55,
    0x59,
    0x32,
    0x00,
    0x00,
    0x10,
    0x00,
    0x80,
    0x00,
    0x00,
    0xAA,
    0x00,
    0x38,
    0x9B,
    0x71,                                   // guidFormat "YUY2"
    0x10,                                   // bBitsPerPixel 16
    0x01,                                   // bDefaultFrameIndex
    0x00,                                   // bAspectRatioX
    0x00,                                   // bAspectRatioY
    0x00,                                   // bmInterlaceFlags
    0x00,                                   // bCopyProtect

    0x26,                                   // bLength
    USB_DESC_CS_INTERFACE,                  // bDescriptorType (CS_INTERFACE)
    UVC_VS_DESC_FRAME_UNCOMPRESSED,         // bDescriptorSubtype (VS_FRAME_UNCOMPRESSED)
    0x01,                                   // bFrameIndex
    0x00,                                   // bmCapabilities
    USB_U16_TO_U8_LSB(320),                 // wWidth 320
    USB_U16_TO_U8_LSB(240),                 // wHeight 240
    USB_U32_TO_U8_LSB(320 * 240 * 16 * 1),  // dwMinBitRate 1228800
    USB_U32_TO_U8_LSB(320 * 240 * 16 * 50), // dwMaxBitRate 61440000
    USB_U32_TO_U8_LSB(320 * 240 * 16 / 8),  // dwMaxVideoFrameBufferSize 153600
    USB_U32_TO_U8_LSB(1000000),             // dwDefaultFrameInterval 1000000 (10fps)
    0x00,                                   // bFrameIntervalType (Continuous)
    USB_U32_TO_U8_LSB(200000),              // dwMinFrameInterval 200000 (50fps)
    USB_U32_TO_U8_LSB(10000000),            // dwMaxFrameInterval 10000000 (1fps)
    USB_U32_TO_U8_LSB(200000),              // dwFrameIntervalStep 200000

    0x06,                                   // bLength
    USB_DESC_CS_INTERFACE,                  // bDescriptorType (CS_INTERFACE)
    UVC_VS_DESC_COLORFORMAT,                // bDescriptorSubtype (VS_COLORFORMAT)
    0x01,                                   // bColorPrimaries
    0x01,                                   // bTransferCharacteristics
    0x04,                                   // bMatrixCoefficients

    0x09,                                   // bLength
    USB_DESC_INTERFACE,                     // bDescriptorType (Interface)
    0x01,                                   // bInterfaceNumber 1
    0x01,                                   // bAlternateSetting
    0x01,                                   // bNumEndpoints 1
    USB_CLASS_VIDEO,                        // bInterfaceClass (Video)
    UVC_SUBCLASS_VIDEO_STREAMING,           // bInterfaceSubClass (Video Streaming)
    UVC_PROTOCOL_15,                        // bInterfaceProtocol
    0x05,                                   // iInterface (String Index)

    0x07,                                   // bLength
    USB_DESC_ENDPOINT,                      // bDescriptorType
    0x81,                                   // bEndpointAddress (IN/D2H)
    0x05,                                   // bmAttributes (Isochronous | Async | Data)
    USB_U16_TO_U8_LSB(642),                 // wMaxPacketSize 642
    0x01,                                   // bInterval 1
};
