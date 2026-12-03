/********************************** (C) COPYRIGHT *******************************
* File Name          : flash.c
* Author             : WCH
* Version            : V1.0.0
* Date               : 2026/10/20
* Description        : FLASH driver board support package
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/* @include */
#include <stdint.h>
#include <string.h>

#include "ch32h417.h"
#include "flash.h"

/* @define */
#define FLASH_START_ADDR 32768

/* @global */
static uint32_t sector_size = 8192;

void flash_init()
{
    sector_size = FLASH_GetCapacity() == FLASHCapacity_480K ? 4096 : 8192;
    FLASH_Unlock();
}

static uint32_t sector_addr_remap(uint32_t sector_num, uint32_t sector_size)
{
    return FLASH_BASE + FLASH_START_ADDR + sector_num * sector_size;
}

bool flash_erase(uint32_t sector)
{
    if (sector >= FLASH_SECTOR_COUNT) return false;
    return FLASH_ROM_ERASE(sector_addr_remap(sector, sector_size), sector_size) == FLASH_COMPLETE;
}

bool flash_read(uint32_t sector, void *buf)
{
    if (sector >= FLASH_SECTOR_COUNT || !buf) return false;
    memcpy(buf, (const void *)sector_addr_remap(sector, sector_size), 4096);
    return true;
}

bool flash_write(uint32_t sector, const void *buf)
{
    if (sector >= FLASH_SECTOR_COUNT || !buf) return false;
    return FLASH_ROM_WRITE(sector_addr_remap(sector, sector_size), (uint32_t *)buf, 4096) == FLASH_COMPLETE;
}
