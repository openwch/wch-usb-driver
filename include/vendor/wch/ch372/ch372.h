/********************************** (C) COPYRIGHT *******************************
* File Name          : ch372.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB CH372 vendor definition header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef CH372_H
#define CH372_H

/* @include */
#include "usb_define.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#define CH372_VID 0x1A86
#define CH372_PID 0x5537

/* @enum */
typedef enum
{
    CH372_SUBCLASS = 0xFF,
} ch372_subclass_t;

typedef enum
{
    CH372_PROTOCOL = 0xFF,
} ch372_protocol_t;

#ifdef __cplusplus
}
#endif

#endif // CH372_H
