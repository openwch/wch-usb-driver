/********************************** (C) COPYRIGHT *******************************
* File Name          : board.c
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : Board support package
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @include */
#include "board.h"
#include "debug.h"
#include "ch32f20x.h"
#include "usb_driver.h"
#include "usbfs_port.h"

/* @define */
#define USBFSD_BASE_ADDR     0x50000000
#define USBFSH_BASE_ADDR     0x50000000

#define ROM_CONFIG_USER_ADDR 0x1FFFF7E8

/* @enum */
typedef enum
{
    USBFS_INDEX,
} usb_index_t;

/* @global */
static usb_mode_t usb_modes[1];

#ifdef USB_DEVICE_DRIVER_EN
static usbd_handle_t usbd_handles[USB_COUNT];
static usbfsd_ctx_t usbfsd_ctx;
#endif

#ifdef USB_HOST_DRIVER_EN
static usbh_handle_t usbh_handles[USB_COUNT];
static usbfsh_ctx_t usbfsh_ctx;
#endif

void board_init(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    Delay_Init();
    USART_Printf_Init(921600);

    printf("======== Startup Information ========\r\n");
    printf("Compiled Time: %s %s\n", __DATE__, __TIME__);
    printf("ARM Compiler: %s\r\n", __VERSION__);
    printf("System Clock: %ld\r\n", SystemCoreClock);
    printf("USB Driver Version: %s\r\n", USB_DRIVER_VERSION_STRING);
    printf("=====================================\r\n\r\n");
}

void board_enable_irq(void)
{
    __enable_irq();
}

void board_disable_irq(void)
{
    __disable_irq();
    __ISB();
}

void board_delay_ms(uint32_t ms)
{
    Delay_Ms(ms);
}

const uint8_t *board_get_mac_address(void)
{
    static uint8_t mac_addr[6];
    const uint8_t *mac_ptr = (uint8_t *)(ROM_CONFIG_USER_ADDR + 5);

    for (uint8_t i = 0; i < 6; i++)
    {
        mac_addr[i] = *mac_ptr--;
    }

    return mac_addr;
}

static void _Delay_Ms(uint32_t n)
{
    Delay_Ms(n);
}

void *board_usb_init(uint8_t index, usb_mode_t mode)
{
    if (index >= USB_COUNT || mode == USB_MODE_IDLE || usb_modes[index] != USB_MODE_IDLE) return NULL;

    switch (index)
    {
    case USBFS_INDEX:
    {
#if defined CH32F20x_D8C
        RCC_USBCLK48MConfig(RCC_USBCLK48MCLKSource_USBPHY);
        RCC_USBHSPLLCLKConfig(RCC_HSBHSPLLCLKSource_HSE);
        RCC_USBHSConfig(RCC_USBPLL_Div2);
        RCC_USBHSPLLCKREFCLKConfig(RCC_USBHSPLLCKREFCLK_4M);
        RCC_USBHSPHYPLLALIVEcmd(ENABLE);
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_USBHS, ENABLE);
#endif
#if defined(CH32F20x_D8W) || defined(CH32F20x_D6)
        RCC_ClocksTypeDef RCC_ClocksStatus = {0};
        RCC_GetClocksFreq(&RCC_ClocksStatus);

        if (RCC_ClocksStatus.SYSCLK_Frequency == 144000000)
        {
            RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div3);
        }
        else if (RCC_ClocksStatus.SYSCLK_Frequency == 96000000)
        {
            RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div2);
        }
        else if (RCC_ClocksStatus.SYSCLK_Frequency == 48000000)
        {
            RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div1);
        }
#endif
#if defined(CH32F20x_D8W)
        else if (RCC_ClocksStatus.SYSCLK_Frequency == 240000000)
        {
            RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div5);
        }
#endif
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_USBFS, ENABLE);

        /* Enable USBFS interrupt */
        NVIC_EnableIRQ(USBFS_IRQn);
        break;
    }

    default:
        return NULL;
    }

    switch (mode)
    {
#ifdef USB_DEVICE_DRIVER_EN
    case USB_MODE_DEVICE:
    {
        static const uint32_t usbd_base_addrs[] = {USBFSD_BASE_ADDR};
        usb_modes[index] = USB_MODE_DEVICE;
        memset(&usbfsd_ctx, 0, sizeof(usbfsd_ctx_t));
        usbfsd_ctx.base_addr = usbd_base_addrs[index];
        usbfsd_ctx.delay_us = Delay_Us;
        usbfsd_ctx.delay_ms = _Delay_Ms;
        usbfsd_handle_init(&usbd_handles[index], &usbfsd_ctx);
        return &usbd_handles[index];
    }
#endif

#ifdef USB_HOST_DRIVER_EN
    case USB_MODE_HOST:
    {
        static const uint32_t usbh_base_addrs[] = {USBFSH_BASE_ADDR};
        usb_modes[index] = USB_MODE_HOST;
        memset(&usbfsh_ctx, 0, sizeof(usbfsh_ctx_t));
        usbfsh_ctx.base_addr = usbh_base_addrs[index];
        usbfsh_ctx.delay_us = Delay_Us;
        usbfsh_ctx.delay_ms = _Delay_Ms;
        usbfsh_handle_init(&usbh_handles[index], &usbfsh_ctx);
        return &usbh_handles[index];
    }
#endif

    default:
        break;
    }

    return NULL;
}

void board_usb_deinit(uint8_t index)
{
    if (index >= USB_COUNT) return;

    switch (index)
    {
    case USBFS_INDEX:
        /* Disable USBFS interrupt */
        NVIC_DisableIRQ(USBFS_IRQn);

        /* Disable USBFS clock */
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_USBFS, DISABLE);
        break;
    }

    usb_modes[index] = USB_MODE_IDLE;
}

#if defined(CH32F20x_D6) || defined(CH32F20x_D8W)
#undef USBHD_IRQHandler
#define USBFS_IRQHandler USBHD_IRQHandler
#elif defined(CH32F20x_D8C)
#undef OTG_FS_IRQHandler
#define USBFS_IRQHandler OTG_FS_IRQHandler
#endif

void USBFS_IRQHandler(void)
{
    switch (usb_modes[USBFS_INDEX])
    {
#ifdef USB_DEVICE_DRIVER_EN
    case USB_MODE_DEVICE:
        usbfsd_event_handle(&usbd_handles[USBFS_INDEX]);
        break;
#endif

#ifdef USB_HOST_DRIVER_EN
    case USB_MODE_HOST:
        usbfsh_event_handle(&usbh_handles[USBFS_INDEX]);
        break;
#endif

    default:
        break;
    }
}
