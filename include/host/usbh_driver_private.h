/********************************** (C) COPYRIGHT *******************************
* File Name          : usbh_driver_private.h
* Author             : WCH
* Version            : V1.1.1
* Date               : 2026/12/23
* Description        : USB host core private header file
* Repository         : https://github.com/openwch/wch-usb-driver
* Document           : https://openwch.github.io/wch-usb-driver
*********************************************************************************
* Copyright (c) 2026 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

#ifndef USBH_DRIVER_PRIVATE_H
#define USBH_DRIVER_PRIVATE_H

/* @include */
#include "usb_define.h"
#include "host/usbh_driver_public.h"

#ifdef __cplusplus
extern "C" {
#endif

/* @define */
#ifndef USBH_DRIVER_MAX_COUNT
#define USBH_DRIVER_MAX_COUNT 4
#endif

#ifndef USBH_DESC_BUF_SIZE
#define USBH_DESC_BUF_SIZE 512
#endif

#define USBH_DRV_MATCH_ALL          0xFFFF
#define USBH_DRV_MATCH_VID          0x0001
#define USBH_DRV_MATCH_PID          0x0002
#define USBH_DRV_MATCH_DEV_CLASS    0x0004
#define USBH_DRV_MATCH_DEV_SUBCLASS 0x0008
#define USBH_DRV_MATCH_DEV_PROTOCOL 0x0010
#define USBH_DRV_MATCH_ITF_CLASS    0x0020
#define USBH_DRV_MATCH_ITF_SUBCLASS 0x0040
#define USBH_DRV_MATCH_ITF_PROTOCOL 0x0080

#define USBH_DRV_ALL_INTERFACE      0xFF

/* @enum */
typedef enum
{
    USBH_PORT_FEATURE_CONNECTION = 0x00,
    USBH_PORT_FEATURE_ENABLE = 0x01,
    USBH_PORT_FEATURE_SUSPEND = 0x02,
    USBH_PORT_FEATURE_OVER_CURRENT = 0x03,
    USBH_PORT_FEATURE_RESET = 0x04,
    USBH_PORT_FEATURE_POWER = 0x08,
    USBH_PORT_FEATURE_LOW_SPEED = 0x09,
    USBH_PORT_FEATURE_TEST = 0x15,
    USBH_PORT_FEATURE_INDICATOR = 0x16,
} usbh_port_feature_t;

typedef enum
{
    USBH_PID_OUT = 0x01,
    USBH_PID_IN = 0x09,
    USBH_PID_SOF = 0x05,
    USBH_PID_SETUP = 0x0D,

    USBH_PID_DATA0 = 0x03,
    USBH_PID_DATA1 = 0x0B,
    USBH_PID_DATA2 = 0x07,
    USBH_PID_MDATA = 0x0F,

    USBH_PID_ACK = 0x02,
    USBH_PID_NAK = 0x0A,
    USBH_PID_STALL = 0x0E,
    USBH_PID_NYET = 0x06,

    USBH_PID_PRE_ERR = 0x0C,
    USBH_PID_SPLIT = 0x08,
    USBH_PID_PING = 0x04,
    USBH_PID_RESERVED = 0x00,
} usbh_pid_t;

typedef enum
{
    USBH_TOGGLE_DATA0,
    USBH_TOGGLE_DATA1,
    USBH_TOGGLE_DATA2,
    USBH_TOGGLE_MDATA,
} usbh_toggle_t;

typedef enum
{
    USBH_ENDP_EVENT_STALL,
    USBH_ENDP_EVENT_CLEAR_STALL,
    USBH_ENDP_EVENT_OPERATION_FAILED,
} usbh_endp_event_t;

/* @function pointer */

/**
 * @brief USB host control transfer callback function
 * 
 * @param handle USB host driver handle
 * @param rst Transfer result
 * @param setup USB setup packet
 * @param buf Data buffer
 * @param len Actual Transfer length
 */
typedef void (*usbh_ctrl_xfer_cb)(void *handle, bool rst, const usb_setup_t *setup, const void *buf, uint16_t len);

/**
 * @brief USB host data transfer callback function
 * 
 * @param handle USB host driver handle
 * @param rst Transfer result
 * @param endp Endpoint number
 * @param buf Data buffer
 * @param len Actual Transfer length
 */
typedef void (*usbh_data_xfer_cb)(void *handle, bool rst, usb_endp_t endp, const void *buf, size_t len);

/**
 * @brief USB host driver bind callback function
 * 
 * @param dev USB host driver device handle
 * @param desc Descriptor buffer
 * @param len Length of the descriptor buffer
 * 
 * @return Bind result
 */
typedef bool (*usbh_drv_bind_cb)(usbh_device_t *dev, const void *desc, uint16_t len);

/**
 * @brief USB host driver unbind callback function
 * 
 * @param dev USB host driver device handle
 * @param itf_num Interface number
 * 
 * @return Unbind result
 */
typedef bool (*usbh_drv_unbind_cb)(usbh_device_t *dev, uint8_t itf_num);

/**
 * @brief USB host driver device wakeup callback function
 * 
 * @param dev USB host driver device handle
 */
typedef void (*usbh_drv_dev_wakeup_cb)(usbh_device_t *dev);

/**
 * @brief USB endpoint event callback function
 * 
 * @param handle USB device class driver handle
 * @param endp Endpoint number
 * @param event Endpoint event type
 */
typedef void (*usbh_endp_event_cb)(void *handle, usb_endp_t endp, usbh_endp_event_t event);

/* @typedef */
typedef struct usbh_endpoint usbh_endpoint_t;

/* @struct */
typedef struct __attribute__((packed))
{
    union
    {
        uint16_t status;

        struct
        {
            uint16_t connect : 1;
            uint16_t enable : 1;
            uint16_t suspend : 1;
            uint16_t over_current : 1;
            uint16_t reset : 1;
            uint16_t reserved1 : 3;
            uint16_t power : 1;
            uint16_t low_speed : 1;
            uint16_t high_speed : 1;
            uint16_t test_mode : 1;
            uint16_t port_indicator : 1;
            uint16_t reserved2 : 3;
        } status_bits;
    };
} usbh_port_status_t;

typedef struct
{
    union
    {
        uint32_t split_data;

        struct
        {
            uint32_t hub_addr : 7;
            uint32_t sc : 1;
            uint32_t port : 7;
            uint32_t s : 1;
            uint32_t e : 1;
            uint32_t et : 2;
            uint32_t reserved : 13;
        };
    };
} usbh_split_data_t;

typedef struct usbh_xfer_unit
{
    struct usbh_xfer_unit *next;

    /* Transfer unit context */
    uint32_t xfer_len;
    void *buf;
    bool pre;
    bool iso;
    uint8_t dev_addr;
    uint8_t token;
    uint8_t endp_num;
    uint8_t toggle;
    uint8_t rx_pid;

    /** Split transfer context */
    uint8_t split_retry;
    uint32_t split_tick;
    uint16_t split_iso_out_len;
    uint16_t split_iso_out_ofs;
    usbh_split_data_t split_data;

    /* Associated endpoint */
    usbh_endpoint_t *endpoint;
} usbh_xfer_unit_t;

typedef struct usbh_xfer_ctx
{
    bool is_busy;
    bool is_stalled;
    uint8_t toggle;
    uint8_t ctrl_stage;
    uint32_t tick;
    uint32_t len;
    uint32_t offset;
    uint32_t timestamp;
    uint32_t timeout;
    void *buf;
    const usb_setup_t *setup;
} usbh_xfer_ctx_t;

typedef struct usbh_endpoint
{
    struct usbh_endpoint *next;
    bool is_used;
    bool ping_en;
    uint8_t type;
    uint8_t addr;
    uint16_t mps;
    uint16_t interval;
    void *handle;
    void *xfer_cb;
    usbh_xfer_ctx_t xfer_ctx;
    usbh_xfer_unit_t xfer_unit;
    usbh_endp_event_cb event_cb;
} usbh_endpoint_t;

typedef struct usbh_device
{
    struct usbh_device *next;

    /* Device handle context */
    usbh_handle_t *host;
    bool self_powered;
    bool remote_wakeup;
    bool suspended;
    uint8_t address;
    uint8_t hub_addr;
    uint8_t hub_port;
    uint8_t enum_stage;
    uint8_t enum_retry;
    uint8_t speed;
    uint8_t suspend_stage;
    uint8_t stall_stage;
    usb_endp_t stall_endp;
    uint16_t language_id;
    uint32_t enum_tick;
    usbh_drv_dev_wakeup_cb wakeup_cb;

    /* Endpoint context */
    usbh_endpoint_t ctrl_endp;
    usbh_endpoint_t *data_endp[2][USB_MAX_ENDP_NUM - 1];

    /* Control transfer setup packet */
    __attribute__((aligned(4))) usb_setup_t ctrl_setup;

    /* Device descriptor */
    __attribute__((aligned(4))) usb_desc_device_t dev_desc;
    __attribute__((aligned(4))) uint8_t config_desc[USBH_DESC_BUF_SIZE];
} usbh_device_t;

typedef struct
{
    /* VID PID information */
    uint16_t vid;
    uint16_t pid;

    /* Device information */
    uint8_t dev_class;
    uint8_t dev_subclass;
    uint8_t dev_protocol;

    /* Interface information */
    uint8_t itf_class;
    uint8_t itf_subclass;
    uint8_t itf_protocol;

    /* Match criteria */
    uint16_t match_bitmap;

    /* Driver callbacks */
    usbh_drv_bind_cb bind;
    usbh_drv_unbind_cb unbind;
} usbh_drv_info_t;

typedef struct usbh_handle
{
    /* Port context */
    void *port_ctx;

    /* System context */
    bool root_port_change;
    bool xfer_busy;
    uint8_t speed;
    uint8_t microframe;
    uint32_t bus_address_bitmap[4];
    uint32_t tick;
    usbh_device_t *device_list;
    const usbh_drv_info_t *drv_info_list[USBH_DRIVER_MAX_COUNT];

    /* Transfer context */
    uint32_t xfer_tick;
    usbh_xfer_unit_t *xfer_unit_list;
    usbh_endpoint_t *endpoint_list[4];

    /* USB host port operations */
    bool (*open)(usbh_handle_t *h);
    bool (*close)(usbh_handle_t *h);
    void (*start_transfer)(usbh_handle_t *h);

    void (*root_get_status)(usbh_handle_t *h, usbh_port_status_t *status);
    void (*root_set_feature)(usbh_handle_t *h, usbh_port_feature_t feature);

    /* USB host hub operations */
    void (*port_get_status)(usbh_device_t *dev, usbh_port_status_t *status);
    void (*port_set_feature)(usbh_device_t *dev, usbh_port_feature_t feature);
} usbh_handle_t;

/* @function declarations */

/**
 * @brief Handle the insertion of a USB device into the host
 * 
 * @param h USB host driver handle
 * @param hub_addr Address of the hub to which the device is connected
 * @param hub_port Port number of the hub to which the device is connected
 */
void usbh_device_insert(usbh_handle_t *h, uint8_t hub_addr, uint8_t hub_port);

/**
 * @brief Handle the removal of a USB device from the host
 * 
 * @param h USB host driver handle
 * @param hub_addr Address of the hub from which the device is removed
 * @param hub_port Port number of the hub from which the device is removed
 */
void usbh_device_remove(usbh_handle_t *h, uint8_t hub_addr, uint8_t hub_port);

/**
 * @brief Reset a USB device
 * 
 * @param dev USB host driver device handle
 */
void usbh_device_reset(usbh_device_t *dev);

/**
 * @brief Suspend a USB device
 * 
 * @param dev USB host driver device handle
 * @param wakeup_cb Callback function for device wakeup
 */
void usbh_device_suspend(usbh_device_t *dev, usbh_drv_dev_wakeup_cb wakeup_cb);

/**
 * @brief Resume a suspended USB device
 * 
 * @param h USB host driver handle
 * @param hub_addr Address of the hub to which the device is connected
 * @param hub_port Port number of the hub to which the device is connected
 */
void usbh_device_resume(usbh_handle_t *h, uint8_t hub_addr, uint8_t hub_port);

/**
 * @brief Register a USB host driver
 * 
 * @param h USB host driver handle
 * @param drv_info USB class host driver information
 * 
 * @return Operation result
 */
bool usbh_register_driver(usbh_handle_t *h, const usbh_drv_info_t *drv_info);

/**
 * @brief Unregister a USB host driver
 * 
 * @param h USB host driver handle
 * @param drv_info USB class host driver information
 * 
 * @return Operation result
 */
bool usbh_unregister_driver(usbh_handle_t *h, const usbh_drv_info_t *drv_info);

/**
 * @brief Open a USB endpoint for data transfer
 * 
 * @param dev USB host driver device handle
 * @param handle Class driver handle
 * @param ep_desc Endpoint descriptor
 * @param cb Callback function for data transfer
 * 
 * @return Operation result
 */
bool usbh_endp_open(usbh_device_t *dev, void *handle, const usb_desc_endpoint_t *ep_desc, usbh_data_xfer_cb cb);

/**
 * @brief Close a USB endpoint
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint to be closed
 * 
 * @return Operation result
 */
bool usbh_endp_close(usbh_device_t *dev, usb_endp_t endp);

/**
 * @brief Register an event callback for a USB endpoint
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint number
 * @param cb Callback function for handling endpoint events
 * 
 * @return Operation result
 */
bool usbh_endp_event_register(usbh_device_t *dev, usb_endp_t endp, usbh_endp_event_cb cb);

/**
 * @brief Stall a USB endpoint
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint to stall
 * @param stall true to stall the endpoint, false to clear the stall
 * 
 * @return Operation result
 */
bool usbh_endp_stall(usbh_device_t *dev, usb_endp_t endp, bool stall);

/**
 * @brief Read data from a USB endpoint
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint to read from
 * @param buf Buffer to store the read data
 * @param len Length of the data to read
 * @param timeout Timeout for the read operation, in milliseconds (0 means forever)
 * 
 * @return Operation result
 */
bool usbh_endp_read(usbh_device_t *dev, usb_endp_t endp, void *buf, size_t len, uint32_t timeout);

/**
 * @brief Write data to a USB endpoint
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint to write to
 * @param buf Buffer containing the data to write
 * @param len Length of the data to write
 * @param timeout Timeout for the write operation, in milliseconds (0 means forever)
 * 
 * @return Operation result
 */
bool usbh_endp_write(usbh_device_t *dev, usb_endp_t endp, const void *buf, size_t len, uint32_t timeout);

/**
 * @brief Perform a control transfer on a USB device
 * 
 * @param dev USB host driver device handle
 * @param handle Class driver handle
 * @param setup Setup packet for the control transfer
 * @param buf Buffer for data stage
 * @param timeout Timeout for the control transfer, in milliseconds (0 means forever)
 * @param cb Callback function for the control transfer
 * 
 * @return Operation result
 */
bool usbh_ctrl_xfer(usbh_device_t *dev, void *handle, const usb_setup_t *setup, void *buf, uint32_t timeout,
                    usbh_ctrl_xfer_cb cb);

/**
 * @brief Check if a control transfer is in progress on a USB device
 * 
 * @param dev USB host driver device handle
 * @return true if a control transfer is in progress, false otherwise
 */
bool usbh_is_ctrl_xfering(usbh_device_t *dev);

/**
 * @brief Check if a data transfer is in progress on a USB endpoint
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint to check
 * @return true if a data transfer is in progress, false otherwise
 */
bool usbh_is_endp_xfering(usbh_device_t *dev, usb_endp_t endp);

/**
 * @brief Check if a USB endpoint is stalled
 * 
 * @param dev USB host driver device handle
 * @param endp Endpoint to check
 * @return true if the endpoint is stalled, false otherwise
 */
bool usbh_is_endp_stalled(usbh_device_t *dev, usb_endp_t endp);

/**
 * @brief Get the current timestamp from the USB host driver
 * 
 * @param h USB host driver handle
 * @return Current timestamp in milliseconds
 */
uint32_t usbh_drv_get_timestamp(usbh_handle_t *h);

#ifdef __cplusplus
}
#endif

#endif // USBH_DRIVER_PRIVATE_H
