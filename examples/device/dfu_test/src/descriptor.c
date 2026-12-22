/********************************** (C) COPYRIGHT *******************************
* File Name          : descriptor.c
* Author             : WCH
* Version            : V1.1.0
* Date               : 2026/12/14
* Description        : USB descriptor for DFU Test example
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @include*/
#include "flash.h"

#include "usb_driver.h"

/* @global */
const usb_desc_device_t device_desc_runtime = {
    .bLength = 0x12,
    .bDescriptorType = 0x01,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0x00,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = 0x40,
    .idVendor = 0x1A86,
    .idProduct = 0x0E36,
    .bcdDevice = USB_DRIVER_VERSION_NUMBER,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

const usb_desc_device_t device_desc_dfu = {
    .bLength = 0x12,
    .bDescriptorType = 0x01,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0x00,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = 0x40,
    .idVendor = 0x1A86,
    .idProduct = 0xFE36,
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
    .bDeviceClass = 0x00,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = 0x40,
    .bNumConfigurations = 0x01,
    .bReserved = 0x00,
};

const uint8_t config_desc_runtime[] = {
    0x09,                           // bLength
    0x02,                           // bDescriptorType (Configuration)
    USB_U16_TO_U8_LSB(27),          // wTotalLength 27
    0x01,                           // bNumInterfaces 1
    0x01,                           // bConfigurationValue
    0x00,                           // iConfiguration (String Index)
    0x80,                           // bmAttributes
    0x32,                           // bMaxPower 100mA

    0x09,                           // bLength
    USB_DESC_INTERFACE,             // bDescriptorType (Interface)
    0x00,                           // bInterfaceNumber 0
    0x00,                           // bAlternateSetting
    0x00,                           // bNumEndpoints 0
    USB_CLASS_APPLICATION_SPECIFIC, // bInterfaceClass:(Application Specific)
    DFU_SUBCLASS,                   // bInterfaceSubClass
    DFU_PROTOCOL_RUNTIME,           // bInterfaceProtocol (Device Firmware Upgrade)
    0x00,                           // iInterface (String Index)

    0x09,                           // bLength
    DFU_DESC_FUNCTIONAL,            // bDescriptorType (DFU Functional)
    0x0F,                           // bmAttributes
    USB_U16_TO_U8_LSB(1000),        // wDetachTimeOut
    USB_U16_TO_U8_LSB(0),           // wTransferSize
    USB_U16_TO_U8_LSB(0x0110),      // bcdDFUVersion
};

const uint8_t config_desc_dfu[] = {
    0x09,                                 // bLength
    0x02,                                 // bDescriptorType (Configuration)
    USB_U16_TO_U8_LSB(27),                // wTotalLength 27
    0x01,                                 // bNumInterfaces 1
    0x01,                                 // bConfigurationValue
    0x00,                                 // iConfiguration (String Index)
    0x80,                                 // bmAttributes
    0x32,                                 // bMaxPower 100mA

    0x09,                                 // bLength
    USB_DESC_INTERFACE,                   // bDescriptorType (Interface)
    0x00,                                 // bInterfaceNumber 0
    0x00,                                 // bAlternateSetting
    0x00,                                 // bNumEndpoints 0
    USB_CLASS_APPLICATION_SPECIFIC,       // bInterfaceClass:(Application Specific)
    DFU_SUBCLASS,                         // bInterfaceSubClass
    DFU_PROTOCOL_DFU,                     // bInterfaceProtocol (Device Firmware Upgrade)
    0x00,                                 // iInterface (String Index)

    0x09,                                 // bLength
    DFU_DESC_FUNCTIONAL,                  // bDescriptorType (DFU Functional)
    0x0F,                                 // bmAttributes
    USB_U16_TO_U8_LSB(1000),              // wDetachTimeOut
    USB_U16_TO_U8_LSB(FLASH_SECTOR_SIZE), // wTransferSize
    USB_U16_TO_U8_LSB(0x0110),            // bcdDFUVersion
};
