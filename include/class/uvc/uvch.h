/********************************** (C) COPYRIGHT *******************************
* File Name          : uvch.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB UVC host class driver
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef UVCH_H
#define UVCH_H

/* @include */
#include "usb_define.h"
#include "class/uvc/uvc.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @typedef */
typedef struct uvch_handle uvch_handle_t;
typedef struct uvch_stream_handle uvch_stream_handle_t;

/* @function pointer */

/**
 * @brief Stream control completion callback (set alternate setting / set sample rate)
 * 
 * @param stream Stream handle
 * @param rst Operation result
 */
typedef void (*uvch_stream_ctrl_cb)(uvch_stream_handle_t *stream, bool rst);

/**
 * @brief Stream data transfer completion callback (capture / playback)
 * 
 * @param stream Stream handle
 * @param buf Buffer used by the transfer
 * @param len Actual transfer length
 */
typedef void (*uvch_stream_xfer_cb)(uvch_stream_handle_t *stream, void *buf, size_t len);

/* @struct */
typedef struct
{
    uint8_t itf_num;       // VideoStreaming interface number
    uint8_t terminal_link; // ID of the USB streaming terminal linked to the stream
    uint8_t alt_count;     // Number of usable non-zero alternate settings
    uint8_t cur_alt;       // Current alternate setting, 0 means idle (zero bandwidth)
} uvch_stream_info_t;

typedef struct
{
    uint8_t alt_setting;      // bAlternateSetting
    uint8_t endp_addr;        // Video data endpoint address
    uint8_t endp_type;        // Transfer type of the data endpoint, USB_ENDP_TYPE_ISOC or USB_ENDP_TYPE_BULK
    uint8_t interval;         // bInterval of the data endpoint
    uint16_t max_packet_size; // Max packet size of the data endpoint
} uvch_stream_alt_info_t;

/* @function declarations */

/**
 * @brief Handle the USB UVC host driver tasks
 * 
 */
void uvch_drv_task(void);

/**
 * @brief Open the USB UVC host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool uvch_drv_open(usbh_handle_t *h);

/**
 * @brief Close the USB UVC host driver
 * 
 * @param h USB host handle
 * 
 * @return Operation result
 */
bool uvch_drv_close(usbh_handle_t *h);

/**
 * @brief Get the number of USB UVC host driver instances
 * 
 * @return The number of USB UVC host driver instances
 */
size_t uvch_get_count(void);

/**
 * @brief Get the USB UVC host driver handle by index
 * 
 * @param index The index of the USB UVC host driver instance
 * 
 * @return UVC instance handle, or NULL if the index is invalid
 */
uvch_handle_t *uvch_get_handle(size_t index);

/**
 * @brief Get the number of AudioStreaming interfaces of the USB UVC host driver instance
 * 
 * @param uvc UVC instance handle
 * 
 * @return The number of stream interfaces
 */
size_t uvch_get_stream_count(uvch_handle_t *uvc);

/**
 * @brief Get the stream interface handle by index
 * 
 * @param uvc UVC instance handle
 * @param index The index of the stream interface
 * 
 * @return Stream handle, or NULL if the index is invalid
 */
uvch_stream_handle_t *uvch_get_stream_handle(uvch_handle_t *uvc, size_t index);

/**
 * @brief Get the stream interface information
 * 
 * @param stream Stream handle
 * @param info Pointer to store the stream interface information
 * 
 * @return Operation result
 */
bool uvch_stream_get_info(uvch_stream_handle_t *stream, uvch_stream_info_t *info);

/**
 * @brief Get the information of a non-zero alternate setting of the stream interface
 * 
 * @param stream Stream handle
 * @param index The index of the alternate setting, in range [0, uvch_stream_info_t.alt_count)
 * @param info Pointer to store the alternate setting information
 * 
 * @return Operation result
 */
bool uvch_stream_get_alt_info(uvch_stream_handle_t *stream, size_t index, uvch_stream_alt_info_t *info);

/**
 * @brief Select the alternate setting of the stream interface
 * 
 * @param stream Stream handle
 * @param alt_setting The alternate setting to select, 0 or bAlternateSetting of a usable alternate setting
 * @param cb Callback invoked when the request is complete, can be NULL
 * 
 * @return true if the request is accepted, false if the parameter is invalid or another request is pending
 */
bool uvch_stream_set_alt_setting(uvch_stream_handle_t *stream, uint8_t alt_setting, uvch_stream_ctrl_cb cb);

/**
 * @brief Capture one data packet from the stream
 * 
 * @param stream Stream handle
 * @param buf Buffer to store the captured data, its size shall not be less than the max packet size
 * @param size Size of the buffer
 * @param cb Callback invoked when the packet is received, can be NULL
 * 
 * @return true if the transfer is submitted, false if the stream is not capturing or the parameter is invalid
 */
bool uvch_stream_capture(uvch_stream_handle_t *stream, void *buf, size_t size, uvch_stream_xfer_cb cb);

#ifdef __cplusplus
}
#endif

#endif // UVCH_H
