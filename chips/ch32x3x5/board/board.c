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
#include "ch32x3x5.h"
#include "usb_driver.h"
#include "usbhs_port.h"

/* @define */
#define USBHSD_BASE_ADDR     0x40030000
#define USBHSH_BASE_ADDR     0x40030100

#define ROM_CONFIG_USER_ADDR 0x1FFFF7E8

/* @enum */
typedef enum
{
    USBHS_INDEX,
} usb_index_t;

/* @global */
static usb_mode_t usb_modes[1];

#ifdef USB_DEVICE_DRIVER_EN
static usbd_handle_t usbd_handles[USB_COUNT];
static usbhsd_ctx_t usbhsd_ctx;
#endif

#ifdef USB_HOST_DRIVER_EN
static usbh_handle_t usbh_handles[USB_COUNT];
static usbhsh_ctx_t usbhsh_ctx;
#endif

void board_init(void)
{
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(921600);

    printf("======== Startup Information ========\r\n");
    printf("Compiled Time: %s %s\n", __DATE__, __TIME__);
    printf("RISC-V Compiler: %s\r\n", __VERSION__);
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
    __asm volatile("fence.i");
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

void *board_usb_init(uint8_t index, usb_mode_t mode)
{
    if (index >= USB_COUNT || mode == USB_MODE_IDLE || usb_modes[index] != USB_MODE_IDLE) return NULL;

    switch (index)
    {
    case USBHS_INDEX:
        /* Enable UTMI Clock */
        RCC_UTMICmd(ENABLE);

        /* Enable USBHS Clock */
        RCC_HBPeriphClockCmd(RCC_HBPeriph_USBHS, ENABLE);
        if (!(RCC->CTLR & RCC_HSERDY))
        {
            USBHSI->HSI_CAL_CR |= USBHSI_CAL_RST;
            USBHSI->HSI_CAL_CR &= ~USBHSI_CAL_RST;
            USBHSI->HSI_CAL_CR |= USBHSI_CAL_EN | USBHSI_SOF_FREE;
        }

        /* Enable USBHS interrupt */
        NVIC_EnableIRQ(USBHS_IRQn);
        break;

    default:
        return NULL;
    }

    switch (mode)
    {
#ifdef USB_DEVICE_DRIVER_EN
    case USB_MODE_DEVICE:
    {
        static const uint32_t usbd_base_addrs[] = {USBHSD_BASE_ADDR};
        usb_modes[index] = USB_MODE_DEVICE;
        memset(&usbhsd_ctx, 0, sizeof(usbhsd_ctx_t));
        usbhsd_ctx.base_addr = usbd_base_addrs[index];
        usbhsd_handle_init(&usbd_handles[index], &usbhsd_ctx);
        return &usbd_handles[index];
    }
#endif

#ifdef USB_HOST_DRIVER_EN
    case USB_MODE_HOST:
    {
        static const uint32_t usbh_base_addrs[] = {USBHSH_BASE_ADDR};
        usb_modes[index] = USB_MODE_HOST;
        memset(&usbhsh_ctx, 0, sizeof(usbhsh_ctx_t));
        usbhsh_ctx.base_addr = usbh_base_addrs[index];
        usbhsh_handle_init(&usbh_handles[index], &usbhsh_ctx);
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
    case USBHS_INDEX:
        /* Disable USBHS interrupt */
        NVIC_DisableIRQ(USBHS_IRQn);

        USBHSI->HSI_CAL_CR = (USBHSI->HSI_CAL_CR & ~USBHSI_CAL_EN) | USBHSI_CAL_RST;
        RCC_HBPeriphClockCmd(RCC_HBPeriph_USBHS, DISABLE);
        RCC_UTMICmd(DISABLE);
        break;
    }

    usb_modes[index] = USB_MODE_IDLE;
}

__attribute__((interrupt("WCH-Interrupt-fast"))) void USBHS_IRQHandler(void)
{
    switch (usb_modes[USBHS_INDEX])
    {
#ifdef USB_DEVICE_DRIVER_EN
    case USB_MODE_DEVICE:
        usbhsd_event_handle(&usbd_handles[USBHS_INDEX]);
        break;
#endif

#ifdef USB_HOST_DRIVER_EN
    case USB_MODE_HOST:
        usbhsh_event_handle(&usbh_handles[USBHS_INDEX]);
        break;
#endif

    default:
        break;
    }
}
