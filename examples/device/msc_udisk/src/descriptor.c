/********************************** (C) COPYRIGHT *******************************
* File Name          : descriptor.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB descriptor for MSC U-Disk example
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
    .bDeviceClass = USB_CLASS_MSC,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = 0x40,
    .idVendor = 0x1A86,
    .idProduct = 0xFE35,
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
    .bDeviceClass = USB_CLASS_MSC,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = 0x40,
    .bNumConfigurations = 0x01,
    .bReserved = 0x00,
};

const uint8_t config_desc_hs[] = {
    0x09,                   // bLength
    USB_DESC_CONFIGURATION, // bDescriptorType (Configuration)
    USB_U16_TO_U8_LSB(32),  // wTotalLength 32
    0x01,                   // bNumInterfaces 1
    0x01,                   // bConfigurationValue
    0x00,                   // iConfiguration (String Index)
    0x80,                   // bmAttributes
    0x32,                   // bMaxPower 100mA

    0x09,                   // bLength
    USB_DESC_INTERFACE,     // bDescriptorType (Interface)
    0x00,                   // bInterfaceNumber
    0x00,                   // bAlternateSetting
    0x02,                   // bNumEndpoints
    USB_CLASS_MSC,          // bInterfaceClass
    MSC_SUBCLASS_SCSI,      // bInterfaceSubClass
    MSC_PROTOCOL_BULK_ONLY, // bInterfaceProtocol
    0x00,                   // iInterface

    0x07,                   // bLength
    USB_DESC_ENDPOINT,      // bDescriptorType
    0x81,                   // bEndpointAddress
    0x02,                   // bmAttributes
    USB_U16_TO_U8_LSB(512), // wMaxPacketSize
    0x00,                   // bInterval

    0x07,                   // bLength
    USB_DESC_ENDPOINT,      // bDescriptorType
    0x01,                   // bEndpointAddress
    0x02,                   // bmAttributes
    USB_U16_TO_U8_LSB(512), // wMaxPacketSize
    0x00,                   // bInterval
};

const uint8_t config_desc_fs[] = {
    0x09,                   // bLength
    USB_DESC_CONFIGURATION, // bDescriptorType (Configuration)
    USB_U16_TO_U8_LSB(32),  // wTotalLength 32
    0x01,                   // bNumInterfaces 1
    0x01,                   // bConfigurationValue
    0x00,                   // iConfiguration (String Index)
    0x80,                   // bmAttributes
    0x32,                   // bMaxPower 100mA

    0x09,                   // bLength
    USB_DESC_INTERFACE,     // bDescriptorType (Interface)
    0x00,                   // bInterfaceNumber
    0x00,                   // bAlternateSetting
    0x02,                   // bNumEndpoints
    USB_CLASS_MSC,          // bInterfaceClass
    MSC_SUBCLASS_SCSI,      // bInterfaceSubClass
    MSC_PROTOCOL_BULK_ONLY, // bInterfaceProtocol
    0x00,                   // iInterface

    0x07,                   // bLength
    USB_DESC_ENDPOINT,      // bDescriptorType
    0x81,                   // bEndpointAddress
    0x02,                   // bmAttributes
    USB_U16_TO_U8_LSB(64),  // wMaxPacketSize
    0x00,                   // bInterval

    0x07,                   // bLength
    USB_DESC_ENDPOINT,      // bDescriptorType
    0x01,                   // bEndpointAddress
    0x02,                   // bmAttributes
    USB_U16_TO_U8_LSB(64),  // wMaxPacketSize
    0x00,                   // bInterval
};
