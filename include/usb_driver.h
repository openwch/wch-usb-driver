/********************************** (C) COPYRIGHT *******************************
* File Name          : usb_driver.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB driver header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef USB_DRIVER_H
#define USB_DRIVER_H

/* @include */
/* Standard library includes */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>

/* USB driver includes */
#include "usb_config.h"
#include "usb_define.h"

/* USB core driver includes */
#include "device/usbd_driver_public.h"
#include "host/usbh_driver_public.h"

/* USB class driver includes */
#include "class/hub/hub.h"
#include "class/hid/hid.h"
#include "class/cdc/cdc.h"
#include "class/uac/uac.h"
#include "class/msc/msc.h"
#include "class/dfu/dfu.h"
#include "class/uvc/uvc.h"
#include "class/wireless/rndis.h"

/* USB device class driver includes */
#include "class/hid/hidd.h"
#include "class/cdc/cdcd_acm.h"
#include "class/cdc/cdcd_ecm.h"
#include "class/uac/uacd.h"
#include "class/msc/mscd.h"
#include "class/dfu/dfud.h"
#include "class/uvc/uvcd.h"
#include "class/wireless/rndisd.h"

/* USB host class driver includes */
#include "class/hub/hubh.h"
#include "class/hid/hidh.h"
#include "class/cdc/cdch_acm.h"
#include "class/cdc/cdch_ecm.h"
#include "class/uac/uach.h"
#include "class/msc/msch.h"
#include "class/dfu/dfuh.h"
#include "class/uvc/uvch.h"
#include "class/wireless/rndish.h"

/* USB device vendor driver includes */
#include "vendor/wch/ch372/ch372d.h"

/* USB host vendor driver includes */
#include "vendor/wch/ch372/ch372h.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#define USB_DRIVER_VERSION_STRING "v1.1.1"
#define USB_DRIVER_VERSION_NUMBER 0x0111

#ifdef __cplusplus
}
#endif

#endif // USB_DRIVER_H
