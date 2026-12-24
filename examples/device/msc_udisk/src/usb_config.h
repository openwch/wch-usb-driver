/********************************** (C) COPYRIGHT *******************************
* File Name          : usb_config.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB driver configuration header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef USB_CONFIG_H
#define USB_CONFIG_H

/* @include */
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* USB device and host drivers enable macros */
#define USB_DEVICE_DRIVER_EN
// #define USB_HOST_DRIVER_EN

/* USB class device drivers enable macros */
#ifdef USB_DEVICE_DRIVER_EN
// #define USB_CLASS_HIDD_DRIVER_EN
// #define USB_CLASS_CDCD_ACM_DRIVER_EN
// #define USB_CLASS_CDCD_ECM_DRIVER_EN
// #define USB_CLASS_UACD_DRIVER_EN
#define USB_CLASS_MSCD_DRIVER_EN
// #define USB_CLASS_DFUD_DRIVER_EN
// #define USB_CLASS_RNDISD_DRIVER_EN
// #define USB_VENDOR_CH372D_DRIVER_EN
#endif

/* USB class host drivers enable macros */
#ifdef USB_HOST_DRIVER_EN
// #define USB_CLASS_HUBH_DRIVER_EN
// #define USB_CLASS_HIDH_DRIVER_EN
// #define USB_CLASS_CDCH_ACM_DRIVER_EN
// #define USB_CLASS_CDCH_ECM_DRIVER_EN
// #define USB_CLASS_UACH_DRIVER_EN
// #define USB_CLASS_MSCH_DRIVER_EN
// #define USB_CLASS_DFUH_DRIVER_EN
// #define USB_CLASS_UVCH_DRIVER_EN
// #define USB_CLASS_RNDISH_DRIVER_EN
// #define USB_VENDOR_CH372H_DRIVER_EN
#endif

/* USB driver log output enable macros */
#define USB_DRIVER_LOG_INFO_EN
#define USB_DRIVER_LOG_WARNING_EN
#define USB_DRIVER_LOG_ERROR_EN

/* USB driver log output interface macros */
#ifndef USB_LOG_OUTPUT
#define USB_LOG_OUTPUT(format, ...) printf(format, ##__VA_ARGS__)
#endif

/* USB device driver parameter macros */
#ifdef USB_DEVICE_DRIVER_EN
#define USBD_DEV_REQ_CB_COUNT  12
#define USBD_ITF_REQ_CB_COUNT  4
#define USBD_ENDP_REQ_CB_COUNT 2
#endif

/* USB host driver parameters macros */
#ifdef USB_HOST_DRIVER_EN
#define USBH_DRIVER_MAX_COUNT   4
#define USBH_DEVICE_POOL_SIZE   4
#define USBH_ENDPOINT_POOL_SIZE 12
#define USBH_DESC_BUF_SIZE      512
#endif

/* USB HUB host class driver configuration macros */
#ifdef USB_CLASS_HUBH_DRIVER_EN
#define HUBH_HANDLE_POOL_SIZE 4
#endif

/* USB HID host class driver configuration macros */
#ifdef USB_CLASS_HIDH_DRIVER_EN
#define HIDH_HANDLE_POOL_SIZE     16
#define HIDH_REPORT_DESC_BUF_SIZE 512
#endif

/* USB CDC-ACM host class driver configuration macros */
#ifdef USB_CLASS_CDCH_ACM_DRIVER_EN
#define CDCH_ACM_HANDLE_POOL_SIZE 2
#endif

/* USB CDC-ECM host class driver configuration macros */
#ifdef USB_CLASS_CDCH_ECM_DRIVER_EN
#define CDCH_ECM_HANDLE_POOL_SIZE 2
#endif

/* USB UAC host class driver configuration macros */
#ifdef USB_CLASS_UACH_DRIVER_EN
#define UACH_HANDLE_POOL_SIZE             2
#define UACH_MAX_STREAM_ITF_COUNT         4
#define UACH_MAX_STREAM_ALT_SETTING_COUNT 4
#endif

/* USB MSC host class driver configuration macros */
#ifdef USB_CLASS_MSCH_DRIVER_EN
#define MSCH_HANDLE_POOL_SIZE 2
#define MSCH_LUN_MAX_COUNT    4
#endif

/* USB DFU host class driver configuration macros */
#ifdef USB_CLASS_DFUH_DRIVER_EN
#define DFUH_HANDLE_POOL_SIZE 2
#endif

/* USB UVC host class driver configuration macros */
#ifdef USB_CLASS_UVCH_DRIVER_EN
#define UVCH_HANDLE_POOL_SIZE             2
#define UVCH_MAX_STREAM_ITF_COUNT         4
#define UVCH_MAX_STREAM_ALT_SETTING_COUNT 4
#endif

/* USB RNDIS host class driver configuration macros */
#ifdef USB_CLASS_RNDISH_DRIVER_EN
#define RNDISH_HANDLE_POOL_SIZE 2
#endif

/* USB CH372 host vendor driver configuration macros */
#ifdef USB_VENDOR_CH372H_DRIVER_EN
#define CH372H_HANDLE_POOL_SIZE 2
#endif

#ifdef __cplusplus
}
#endif

#endif // USB_CONFIG_H
