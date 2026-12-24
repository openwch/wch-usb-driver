API 参考
============================

本章按设备（Device）与主机（Host）两类驱动，说明应用层可调用的公共 API。以下接口均声明于 ``include/`` 目录下的公共头文件中，``*_private.h`` 中的内部接口不对外开放。应用包含 ``usb_driver.h`` 即可获得全部公共声明。

驱动及相关功能通过 ``usb_config.h`` 中的 ``USB_DEVICE_DRIVER_EN``、``USB_HOST_DRIVER_EN`` 和 ``USB_CLASS_*_DRIVER_EN`` 等宏进行裁剪，未启用的驱动不参与编译，其接口也不可用。

设备
----------------------------

核心驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

设备核心驱动负责 USB 设备的枚举、标准请求处理与端点数据传输，并通过事件回调向应用层通知复位、挂起、SOF 和枚举完成等状态。应用通过板级函数 ``board_usb_init(index, USB_MODE_DEVICE)`` 获取设备句柄。

.. note::

   设备事件回调及端点完成回调均在 USB 中断上下文中执行，回调内应避免耗时操作，也不要调用可能阻塞的接口。

.. c:type:: usbd_handle_t

   设备驱动句柄，类型不透明。由 ``board_usb_init()`` 返回，应用无需了解其内部结构。

.. c:enum:: usbd_event_t

   设备事件类型，取值如下。

   .. list-table::

      * - 取值
        - 数值
        - 说明
      * - ``USBD_EVENT_RESET``
        - 0
        - 设备收到 USB 总线复位。
      * - ``USBD_EVENT_SUSPEND``
        - 1
        - 设备进入挂起状态。
      * - ``USBD_EVENT_SOF``
        - 2
        - 收到帧起始（SOF）事件。仅当 ``usbd_drv_open()`` 的 ``sof_en`` 为 ``true`` 时产生。
      * - ``USBD_EVENT_ENUM_COMPLETED``
        - 3
        - 枚举完成，即主机发送 ``SET_CONFIGURATION`` 请求之后。
      * - ``USBD_EVENT_COUNT``
        - 4
        - 事件数量标记，不对应实际事件。

.. c:struct:: usbd_event_ctx_t

   设备事件上下文。回调执行期间有效，回调返回后应用不应继续保存其指针。

   .. list-table::

      * - 成员
        - 类型
        - 适用事件
        - 说明
      * - ``e``
        - ``usbd_event_t``
        - 全部
        - 事件类型。
      * - ``sof.frame_num``
        - ``uint16_t``
        - ``USBD_EVENT_SOF``
        - 帧号。
      * - ``sof.mframe_num``
        - ``uint16_t``
        - ``USBD_EVENT_SOF``
        - 微帧号。
      * - ``enum_completed.config_num``
        - ``uint8_t``
        - ``USBD_EVENT_ENUM_COMPLETED``
        - 主机选择的配置值。
      * - ``enum_completed.link_speed``
        - ``uint8_t``
        - ``USBD_EVENT_ENUM_COMPLETED``
        - 实际链路速度，取值见 ``usb_speed_t``。

.. c:type:: usbd_event_cb

   设备事件回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 产生事件的设备句柄。
      * - ``ctx``
        - ``usbd_event_ctx_t *``
        - 事件上下文。

.. c:type:: usbd_get_desc_cb

   标准描述符获取回调函数类型。核心驱动收到标准 ``GET_DESCRIPTOR`` 请求时调用该回调。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 设备句柄。
      * - ``type``
        - ``uint8_t``
        - 描述符类型，取 ``usb_desc_type_t`` 中的值。
      * - ``index``
        - ``uint8_t``
        - 同类描述符的索引。
      * - ``speed``
        - ``usb_speed_t``
        - 当前 USB 速度。
      * - ``len``
        - ``size_t *``
        - 输出参数，回调需写入描述符长度。

   .. list-table::

      * - 返回值
        - 说明
      * - 描述符首地址
        - 回调成功时返回描述符的首地址。
      * - ``NULL``
        - 不支持该描述符。

.. c:function:: bool usbd_drv_open(usbd_handle_t *h, usb_speed_t speed, bool sof_en, usbd_get_desc_cb get_desc_cb)

   打开 USB 设备驱动，初始化 USB 控制器并响应主机枚举。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 设备驱动句柄，由 ``board_usb_init()`` 获取。
      * - ``speed``
        - ``usb_speed_t``
        - 期望的 USB 速度，支持 ``USB_SPEED_LOW``、``USB_SPEED_FULL`` 和 ``USB_SPEED_HIGH``，具体支持范围取决于所用的 USB 控制器。
      * - ``sof_en``
        - ``bool``
        - 是否使能 SOF 事件。为 ``true`` 时会触发 ``USBD_EVENT_SOF`` 回调。
      * - ``get_desc_cb``
        - ``usbd_get_desc_cb``
        - 标准描述符获取回调，不可为 ``NULL``。驱动会在打开时通过该回调读取设备描述符以确定端点 0 的最大包长。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法、速度不支持或描述符无效。

.. c:function:: bool usbd_drv_close(usbd_handle_t *h)

   关闭 USB 设备驱动，停止 USB 控制器工作。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 设备驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 关闭成功。
      * - ``false``
        - 关闭失败。

.. c:function:: bool usbd_drv_resume(usbd_handle_t *h)

   在设备挂起状态下发送恢复（Resume）信号，用于远程唤醒主机。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 设备驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 恢复信号发送成功。
      * - ``false``
        - 主机未通过 ``SET_FEATURE(DEVICE_REMOTE_WAKEUP)`` 使能远程唤醒。

.. c:function:: bool usbd_register_event_callback(usbd_handle_t *h, usbd_event_t event, usbd_event_cb cb)

   注册设备事件回调。同一事件只能注册一个回调，重复注册会替换原有回调。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 设备驱动句柄。
      * - ``event``
        - ``usbd_event_t``
        - 要注册的事件，不能为 ``USBD_EVENT_COUNT``。
      * - ``cb``
        - ``usbd_event_cb``
        - 事件回调函数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法。

.. c:function:: bool usbd_unregister_event_callback(usbd_handle_t *h, usbd_event_t event)

   注销设备事件回调。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbd_handle_t *``
        - 设备驱动句柄。
      * - ``event``
        - ``usbd_event_t``
        - 要注销的事件，不能为 ``USBD_EVENT_COUNT``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 参数非法。

HID类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

HID 设备类驱动在设备核心驱动之上实现 HID 类请求处理，并通过端点完成 HID 报表的收发。应用需填写 ``hidd_handle_t`` 后调用 ``hidd_drv_open()``；通常在 ``USBD_EVENT_ENUM_COMPLETED`` 回调中完成初始化。

.. c:struct:: hidd_handle_t

   HID 设备类驱动句柄。各成员由应用在调用 ``hidd_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``itf_num``
        - ``uint8_t``
        - 是
        - HID 接口号。
      * - ``in_ep``
        - ``const usb_desc_endpoint_t *``
        - 否
        - IN 端点描述符。设置后驱动打开该端点，用于发送输入报表。
      * - ``out_ep``
        - ``const usb_desc_endpoint_t *``
        - 否
        - OUT 端点描述符。设置后驱动打开该端点，用于接收输出报表。
      * - ``protocol``
        - ``uint8_t``
        - —
        - 当前 HID 协议，取值见 ``hid_protocol_t``。由驱动维护，应用无需初始化。
      * - ``idle_rate``
        - ``uint8_t[256]``
        - —
        - 各报表 ID 对应的空闲速率，由 ``SET_IDLE`` 请求更新，应用无需初始化。
      * - ``ctrl_req_buf``
        - ``uint32_t``
        - —
        - 控制请求响应缓冲区，驱动内部使用。
      * - ``report_buf``
        - ``void *``
        - 否
        - HID 类请求的数据缓冲区。当未提供 ``get_report_prev_cb`` / ``set_report_prev_cb`` 时，驱动使用该缓冲区处理 ``GET_REPORT`` / ``SET_REPORT``。
      * - ``report_buf_size``
        - ``size_t``
        - 否
        - ``report_buf`` 的字节数。
      * - ``get_desc_cb``
        - ``bool (*)(struct hidd_handle *, uint8_t, uint8_t, void **, size_t *)``
        - 是
        - HID 描述符获取回调。``desc_type`` 为 ``HID_DESC_HID``、``HID_DESC_REPORT`` 等，``desc_index`` 为索引。回调需设置 ``*desc`` 和 ``*len``，处理成功返回 ``true``。
      * - ``set_desc_cb``
        - ``bool (*)(struct hidd_handle *, uint8_t, uint8_t, void **, size_t *)``
        - 否
        - HID 描述符设置回调，处理 ``SET_DESCRIPTOR`` 请求。
      * - ``get_report_prev_cb``
        - ``bool (*)(struct hidd_handle *, uint8_t, uint8_t, size_t, size_t *)``
        - 否
        - ``GET_REPORT`` 请求的预处理回调，在建立阶段调用。``type`` 为报表类型，``id`` 为报表 ID，``xfer_len`` 为主机请求长度。回调需通过 ``*len`` 返回有效数据长度，处理成功返回 ``true``。
      * - ``set_report_prev_cb``
        - ``bool (*)(struct hidd_handle *, uint8_t, uint8_t, size_t, size_t *)``
        - 否
        - ``SET_REPORT`` 请求的预处理回调，在建立阶段调用，参数含义同上。
      * - ``get_report_comp_cb``
        - ``void (*)(struct hidd_handle *, uint8_t, uint8_t, void *, size_t)``
        - 否
        - ``GET_REPORT`` 请求完成回调，``buf`` / ``len`` 为发送的数据。
      * - ``set_report_comp_cb``
        - ``void (*)(struct hidd_handle *, uint8_t, uint8_t, void *, size_t)``
        - 否
        - ``SET_REPORT`` 请求完成回调，``buf`` / ``len`` 为接收的数据。
      * - ``set_idle_cb``
        - ``void (*)(struct hidd_handle *, uint8_t, uint8_t)``
        - 否
        - ``SET_IDLE`` 请求处理回调。
      * - ``set_protocol_cb``
        - ``void (*)(struct hidd_handle *, uint8_t)``
        - 否
        - ``SET_PROTOCOL`` 请求处理回调。
      * - ``read_comp_cb``
        - ``void (*)(struct hidd_handle *, void *, size_t)``
        - 否
        - OUT 端点接收完成回调，由 ``hidd_drv_read()`` 发起。
      * - ``write_comp_cb``
        - ``void (*)(struct hidd_handle *, const void *, size_t)``
        - 否
        - IN 端点发送完成回调，由 ``hidd_drv_write()`` 发起。

.. c:function:: bool hidd_drv_open(hidd_handle_t *hidd)

   打开 HID 设备类驱动。驱动注册 HID 接口的控制请求回调，并打开已配置的 IN / OUT 端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hidd``
        - ``hidd_handle_t *``
        - HID 类驱动句柄。``usbd_handle`` 和 ``get_desc_cb`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或端点打开失败。

.. c:function:: bool hidd_drv_read(hidd_handle_t *hidd, void *buf, size_t len)

   从 HID 的 OUT 端点发起一次异步读取。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hidd``
        - ``hidd_handle_t *``
        - HID 类驱动句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、未配置 ``out_ep`` 或端点忙。

   读取完成后驱动调用 ``read_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

.. c:function:: bool hidd_drv_write(hidd_handle_t *hidd, const void *buf, size_t len)

   向 HID 的 IN 端点发起一次异步写入。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hidd``
        - ``hidd_handle_t *``
        - HID 类驱动句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、未配置 ``in_ep`` 或端点忙。

   发送完成后驱动调用 ``write_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

CDC-ACM类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CDC-ACM 设备类驱动实现虚拟串口（ACM）的类请求处理和数据收发。应用需填写 ``cdcd_acm_handle_t`` 后调用 ``cdcd_acm_drv_open()``。

.. c:struct:: cdc_line_coding_t

   串口线路参数，对应 CDC ``SET_LINE_CODING`` / ``GET_LINE_CODING`` 请求。

   .. list-table::

      * - 成员
        - 类型
        - 说明
      * - ``bit_rate``
        - ``uint32_t``
        - 波特率，单位 bit/s。
      * - ``stop_bits``
        - ``uint8_t``
        - 停止位。
      * - ``parity``
        - ``uint8_t``
        - 校验方式。
      * - ``data_bits``
        - ``uint8_t``
        - 数据位。

.. c:struct:: cdcd_acm_handle_t

   CDC-ACM 设备类驱动句柄。各成员由应用在调用 ``cdcd_acm_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``ctrl_itf_num``
        - ``uint8_t``
        - 是
        - 通信控制接口号。
      * - ``data_itf_num``
        - ``uint8_t``
        - 是
        - 数据接口号。
      * - ``notify_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 通知端点描述符，驱动会打开该端点。
      * - ``in_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - IN 数据端点描述符，用于设备向主机发送数据。
      * - ``out_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - OUT 数据端点描述符，用于设备接收主机数据。
      * - ``line_coding``
        - ``cdc_line_coding_t``
        - —
        - 当前线路参数。收到 ``SET_LINE_CODING`` 请求后由驱动更新。
      * - ``set_line_coding_cb``
        - ``bool (*)(struct cdcd_acm_handle *, cdc_line_coding_t *)``
        - 否
        - ``SET_LINE_CODING`` 请求处理回调，在数据阶段调用。返回 ``true`` 表示接受该参数。
      * - ``set_control_line_state_cb``
        - ``void (*)(struct cdcd_acm_handle *, uint16_t)``
        - 否
        - ``SET_CONTROL_LINE_STATE`` 请求处理回调。``bitmap`` 的 bit0（``CDC_LINE_STATE_DTR_MASK``）和 bit1（``CDC_LINE_STATE_RTS_MASK``）分别表示 DTR / RTS 状态。
      * - ``send_break_cb``
        - ``void (*)(struct cdcd_acm_handle *, uint16_t)``
        - 否
        - ``SEND_BREAK`` 请求处理回调，``duration`` 为 break 持续时间。
      * - ``read_comp_cb``
        - ``void (*)(struct cdcd_acm_handle *, void *, size_t)``
        - 否
        - OUT 端点接收完成回调。
      * - ``write_comp_cb``
        - ``void (*)(struct cdcd_acm_handle *, const void *, size_t)``
        - 否
        - IN 端点发送完成回调。

.. c:function:: bool cdcd_acm_drv_open(cdcd_acm_handle_t *cdcd_acm)

   打开 CDC-ACM 设备类驱动。驱动注册接口控制请求回调，并打开通知端点和数据端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_acm``
        - ``cdcd_acm_handle_t *``
        - CDC-ACM 类驱动句柄。``usbd_handle``、``notify_ep``、``in_ep`` 和 ``out_ep`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或端点打开失败。

.. c:function:: bool cdcd_acm_drv_read(cdcd_acm_handle_t *cdcd_acm, void *buf, size_t len)

   从 CDC-ACM 的 OUT 数据端点发起一次异步读取。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_acm``
        - ``cdcd_acm_handle_t *``
        - CDC-ACM 类驱动句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   读取完成后驱动调用 ``read_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

.. c:function:: bool cdcd_acm_drv_write(cdcd_acm_handle_t *cdcd_acm, const void *buf, size_t len)

   向 CDC-ACM 的 IN 数据端点发起一次异步写入。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_acm``
        - ``cdcd_acm_handle_t *``
        - CDC-ACM 类驱动句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   发送完成后驱动调用 ``write_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

CDC-ECM类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CDC-ECM 设备类驱动实现以太网控制模型（Ethernet Control Model），处理数据接口的标准请求和控制接口的以太网类请求，并在数据端点上收发以太网帧。应用需填写 ``cdcd_ecm_handle_t`` 后调用 ``cdcd_ecm_drv_open()``。

驱动处理数据接口的 ``GET_INTERFACE`` / ``SET_INTERFACE`` 标准请求，以及控制接口的 ``SET_ETHERNET_PACKET_FILTER`` 类请求。数据端点不由 ``cdcd_ecm_drv_open()`` 打开，应用通常在 ``set_interface_cb`` 中根据备用设置调用 ``cdcd_ecm_drv_ctrl_data_endpoint()``。

.. c:struct:: cdcd_ecm_handle_t

   CDC-ECM 设备类驱动句柄。各成员由应用在调用 ``cdcd_ecm_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``ctrl_itf_num``
        - ``uint8_t``
        - 是
        - 通信控制接口号。
      * - ``data_itf_num``
        - ``uint8_t``
        - 是
        - 数据接口号。
      * - ``notify_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 通知端点描述符，驱动打开时会打开该端点。
      * - ``in_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - IN 数据端点描述符，用于设备向主机发送以太网帧。
      * - ``out_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - OUT 数据端点描述符，用于设备接收主机发来的以太网帧。
      * - ``alt_setting``
        - ``uint8_t``
        - —
        - 数据接口当前的备用设置，由驱动在 ``SET_INTERFACE`` 请求后更新。
      * - ``notify_buf``
        - ``uint8_t[16]``
        - —
        - 通知请求缓冲区，驱动内部使用。
      * - ``set_interface_cb``
        - ``void (*)(struct cdcd_ecm_handle *, uint8_t)``
        - 否
        - ``SET_INTERFACE`` 请求处理回调，``alt_setting`` 为新的备用设置。通常在此打开或关闭数据端点。
      * - ``set_ethernet_packet_filter_cb``
        - ``void (*)(struct cdcd_ecm_handle *, uint16_t)``
        - 否
        - ``SET_ETHERNET_PACKET_FILTER`` 请求处理回调，``bitmap`` 取值见 ``CDC_ECM_ETH_PACK_FILTER_*``。
      * - ``read_comp_cb``
        - ``void (*)(struct cdcd_ecm_handle *, void *, size_t)``
        - 否
        - OUT 数据端点接收完成回调。
      * - ``write_comp_cb``
        - ``void (*)(struct cdcd_ecm_handle *, const void *, size_t)``
        - 否
        - IN 数据端点发送完成回调。

.. c:function:: bool cdcd_ecm_drv_open(cdcd_ecm_handle_t *cdcd_ecm)

   打开 CDC-ECM 设备类驱动。驱动为控制接口和数据接口注册控制请求回调，并打开通知端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_ecm``
        - ``cdcd_ecm_handle_t *``
        - CDC-ECM 类驱动句柄。``usbd_handle``、``notify_ep``、``in_ep`` 和 ``out_ep`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或端点打开失败。

.. c:function:: bool cdcd_ecm_drv_ctrl_data_endpoint(cdcd_ecm_handle_t *cdcd_ecm, bool enable)

   打开或关闭 CDC-ECM 的数据端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_ecm``
        - ``cdcd_ecm_handle_t *``
        - CDC-ECM 类驱动句柄。
      * - ``enable``
        - ``bool``
        - 为 ``true`` 时打开 IN / OUT 数据端点，为 ``false`` 时关闭两个端点。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 操作成功。
      * - ``false``
        - 参数非法或端点打开失败。

   打开端点后，驱动通过 ``read_comp_cb`` / ``write_comp_cb`` 通知应用收发完成。回调在 USB 中断上下文中执行。

.. c:function:: bool cdcd_ecm_drv_connect_change_notify(cdcd_ecm_handle_t *cdcd_ecm, bool connected)

   通过通知端点发送网络连接状态变化通知（``CDC_NOTIF_NETWORK_CONNECTION``）。该函数为异步操作。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_ecm``
        - ``cdcd_ecm_handle_t *``
        - CDC-ECM 类驱动句柄。
      * - ``connected``
        - ``bool``
        - 为 ``true`` 表示网络已连接，为 ``false`` 表示已断开。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 通知提交成功。
      * - ``false``
        - 参数非法或通知端点忙。

.. c:function:: bool cdcd_ecm_drv_speed_change_notify(cdcd_ecm_handle_t *cdcd_ecm, uint32_t ul_bit_rate, uint32_t dl_bit_rate)

   通过通知端点发送连接速度变化通知（``CDC_NOTIF_CONNECTION_SPEED_CHANGE``）。该函数为异步操作。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_ecm``
        - ``cdcd_ecm_handle_t *``
        - CDC-ECM 类驱动句柄。
      * - ``ul_bit_rate``
        - ``uint32_t``
        - 上行速率，单位 bit/s。
      * - ``dl_bit_rate``
        - ``uint32_t``
        - 下行速率，单位 bit/s。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 通知提交成功。
      * - ``false``
        - 参数非法或通知端点忙。

.. c:function:: bool cdcd_ecm_drv_read(cdcd_ecm_handle_t *cdcd_ecm, void *buf, size_t len)

   从 CDC-ECM 的 OUT 数据端点发起一次异步读取。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_ecm``
        - ``cdcd_ecm_handle_t *``
        - CDC-ECM 类驱动句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   读取完成后驱动调用 ``read_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

.. c:function:: bool cdcd_ecm_drv_write(cdcd_ecm_handle_t *cdcd_ecm, const void *buf, size_t len)

   向 CDC-ECM 的 IN 数据端点发起一次异步写入。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``cdcd_ecm``
        - ``cdcd_ecm_handle_t *``
        - CDC-ECM 类驱动句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   发送完成后驱动调用 ``write_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

UAC类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

UAC 设备类驱动实现 USB 音频类（Audio Class）1.0 的控制请求处理与音频流端点收发。应用需填写 ``uacd_handle_t`` 后调用 ``uacd_drv_open()``，并通过 ``uacd_drv_stream_interface_append()``、``uacd_drv_stream_endpoint_append()`` 为音频流接口和端点补充注册控制请求回调。

驱动不解析音频描述符，也不主动打开流端点。应用通常在 ``SET_INTERFACE`` 回调中根据备用设置打开或关闭流端点，并启动音频数据的异步读写。

.. c:struct:: uacd_handle_t

   UAC 设备类驱动句柄。各成员由应用在调用 ``uacd_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``ctrl_itf_num``
        - ``uint8_t``
        - 是
        - 音频控制接口号。
      * - ``temp_buf``
        - ``uint8_t[64]``
        - —
        - 类请求数据阶段使用的临时缓冲区，驱动内部使用。
      * - ``set_itf_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t)``
        - 否
        - ``SET_INTERFACE`` 请求处理回调，参数为接口号和新的备用设置。
      * - ``get_itf_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t *)``
        - 否
        - ``GET_INTERFACE`` 请求处理回调，参数为接口号和用于返回当前备用设置的指针。
      * - ``set_cur_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void *, size_t)``
        - 否
        - ``SET_CUR`` 类请求状态阶段回调。
      * - ``set_min_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void *, size_t)``
        - 否
        - ``SET_MIN`` 类请求状态阶段回调。
      * - ``set_max_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void *, size_t)``
        - 否
        - ``SET_MAX`` 类请求状态阶段回调。
      * - ``set_res_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void *, size_t)``
        - 否
        - ``SET_RES`` 类请求状态阶段回调。
      * - ``get_cur_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_CUR`` 类请求建立阶段回调。
      * - ``get_min_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_MIN`` 类请求建立阶段回调。
      * - ``get_max_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_MAX`` 类请求建立阶段回调。
      * - ``get_res_cb``
        - ``void (*)(struct uacd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_RES`` 类请求建立阶段回调。
      * - ``read_comp_cb``
        - ``void (*)(struct uacd_handle *, usb_endp_t, void *, size_t)``
        - 否
        - OUT 流端点接收完成回调，``endp`` 为端点地址。
      * - ``write_comp_cb``
        - ``void (*)(struct uacd_handle *, usb_endp_t, const void *, size_t)``
        - 否
        - IN 流端点发送完成回调，``endp`` 为端点地址。

   ``SET_*`` / ``GET_*`` 回调的 ``rcpt`` 为请求接收方（``USB_REQ_RCPT_INTERFACE`` 或 ``USB_REQ_RCPT_ENDPOINT``）；``id_ep`` 在接收方为接口时是实体 ID（``wIndex`` 高字节），为端点时是端点地址（``wIndex`` 低字节）；``value`` 为 ``wValue``。``GET_*`` 回调需将响应数据指针和长度分别写入 ``*buf``、``*len``，否则驱动将以 STALL 结束请求。

.. c:function:: bool uacd_drv_open(uacd_handle_t *uacd)

   打开 UAC 设备类驱动。驱动为 ``ctrl_itf_num`` 对应的音频控制接口注册控制请求回调，不打开任何端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。``usbd_handle`` 和 ``ctrl_itf_num`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或回调注册失败。

.. c:function:: bool uacd_drv_stream_interface_append(uacd_handle_t *uacd, uint8_t itf_num)

   为音频流接口注册控制请求回调，使该接口的 ``GET_INTERFACE`` / ``SET_INTERFACE`` 请求也能由应用处理。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。
      * - ``itf_num``
        - ``uint8_t``
        - 音频流接口号。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool uacd_drv_stream_endpoint_append(uacd_handle_t *uacd, const uac_desc_audio_endpoint_t *desc)

   为音频流端点注册控制请求回调，用于处理以端点为接收方的类请求，例如设置采样频率。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。
      * - ``desc``
        - ``const uac_desc_audio_endpoint_t *``
        - 音频流端点描述符，驱动使用其中的 ``bEndpointAddress``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool uacd_drv_open_stream_endpoint(uacd_handle_t *uacd, const uac_desc_audio_endpoint_t *desc)

   打开音频流端点。IN 端点的发送完成回调为 ``write_comp_cb``，OUT 端点的接收完成回调为 ``read_comp_cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。
      * - ``desc``
        - ``const uac_desc_audio_endpoint_t *``
        - 待打开的音频流端点描述符。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或端点打开失败。

.. c:function:: bool uacd_drv_close_stream_endpoint(uacd_handle_t *uacd, const uac_desc_audio_endpoint_t *desc)

   关闭音频流端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。
      * - ``desc``
        - ``const uac_desc_audio_endpoint_t *``
        - 音频流端点描述符。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 关闭成功。
      * - ``false``
        - 参数非法或端点关闭失败。

.. c:function:: bool uacd_drv_read(uacd_handle_t *uacd, const uac_desc_audio_endpoint_t *desc, void *buf, size_t len)

   从 OUT 音频流端点发起一次异步读取，接收主机发来的音频数据。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。
      * - ``desc``
        - ``const uac_desc_audio_endpoint_t *``
        - 音频流端点描述符。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   读取完成后驱动调用 ``read_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

.. c:function:: bool uacd_drv_write(uacd_handle_t *uacd, const uac_desc_audio_endpoint_t *desc, const void *buf, size_t len)

   向 IN 音频流端点发起一次异步写入，向主机发送音频数据。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uacd``
        - ``uacd_handle_t *``
        - UAC 类驱动句柄。
      * - ``desc``
        - ``const uac_desc_audio_endpoint_t *``
        - 音频流端点描述符。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

UVC类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

UVC 设备类驱动实现 USB 视频类（Video Class）的控制请求分发与视频流端点收发。应用需填写 ``uvcd_handle_t`` 后调用 ``uvcd_drv_open()``，并通过 ``uvcd_drv_stream_interface_append()``、``uvcd_drv_stream_endpoint_append()`` 为视频流接口和端点补充注册控制请求回调。

驱动不解析视频描述符，也不主动打开视频流端点。应用通常在 ``set_itf_cb`` 中根据备用设置打开或关闭流端点，并启动视频数据的异步写入；VideoControl 实体控制请求与 VideoStreaming 的 probe / commit 请求由应用提供的 ``SET_*`` / ``GET_*`` 回调处理。

.. c:struct:: uvcd_handle_t

   UVC 设备类驱动句柄。各成员由应用在调用 ``uvcd_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``ctrl_itf_num``
        - ``uint8_t``
        - 是
        - 视频控制（VideoControl）接口号。
      * - ``temp_buf``
        - ``uint8_t[64]``
        - —
        - 类请求数据阶段使用的临时缓冲区，驱动内部使用。
      * - ``set_itf_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t)``
        - 否
        - ``SET_INTERFACE`` 请求处理回调，参数为接口号和新的备用设置。
      * - ``get_itf_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t *)``
        - 否
        - ``GET_INTERFACE`` 请求处理回调，参数为接口号和用于返回当前备用设置的指针。
      * - ``set_cur_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void *, size_t)``
        - 否
        - ``SET_CUR`` 类请求状态阶段回调，``buf`` 为数据阶段收到的数据。
      * - ``set_cur_all``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void *, size_t)``
        - 否
        - ``SET_CUR_ALL`` 类请求状态阶段回调。
      * - ``get_cur_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_CUR`` 类请求建立阶段回调。
      * - ``get_min_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_MIN`` 类请求建立阶段回调。
      * - ``get_max_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_MAX`` 类请求建立阶段回调。
      * - ``get_res_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_RES`` 类请求建立阶段回调。
      * - ``get_len_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_LEN`` 类请求建立阶段回调。
      * - ``get_info_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_INFO`` 类请求建立阶段回调。
      * - ``get_def_cb``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_DEF`` 类请求建立阶段回调。
      * - ``get_cur_all``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_CUR_ALL`` 类请求建立阶段回调。
      * - ``get_min_all``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_MIN_ALL`` 类请求建立阶段回调。
      * - ``get_max_all``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_MAX_ALL`` 类请求建立阶段回调。
      * - ``get_res_all``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_RES_ALL`` 类请求建立阶段回调。
      * - ``get_def_all``
        - ``void (*)(struct uvcd_handle *, uint8_t, uint8_t, uint16_t, void **, size_t *)``
        - 否
        - ``GET_DEF_ALL`` 类请求建立阶段回调。
      * - ``read_comp_cb``
        - ``void (*)(struct uvcd_handle *, usb_endp_t, void *, size_t)``
        - 否
        - OUT 流端点接收完成回调，``endp`` 为端点地址。
      * - ``write_comp_cb``
        - ``void (*)(struct uvcd_handle *, usb_endp_t, const void *, size_t)``
        - 否
        - IN 流端点发送完成回调，``endp`` 为端点地址。

   ``SET_*`` / ``GET_*`` 回调的 ``rcpt`` 为请求接收方（``USB_REQ_RCPT_INTERFACE`` 或 ``USB_REQ_RCPT_ENDPOINT``）；``id_ep`` 在接收方为接口时是实体 ID（``wIndex`` 高字节），为端点时是端点地址（``wIndex`` 低字节）；``value`` 为 ``wValue``。``SET_*`` 回调的 ``buf`` 和 ``len`` 为数据阶段实际收到的数据及其长度，数据经 ``temp_buf`` 中转，单次请求最多 64 字节；``GET_*`` 回调需将响应数据指针和长度分别写入 ``*buf``、``*len``，否则驱动将以 STALL 结束请求。

.. c:function:: bool uvcd_drv_open(uvcd_handle_t *uvcd)

   打开 UVC 设备类驱动。驱动为 ``ctrl_itf_num`` 对应的视频控制接口注册控制请求回调，不打开任何端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。``usbd_handle`` 和 ``ctrl_itf_num`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或回调注册失败。

.. c:function:: bool uvcd_drv_stream_interface_append(uvcd_handle_t *uvcd, uint8_t itf_num)

   为视频流接口注册控制请求回调，使该接口的 ``GET_INTERFACE`` / ``SET_INTERFACE`` 请求也由应用处理。应用通常为每个 VideoStreaming 接口调用一次，以便在主机切换备用设置时打开或关闭数据端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。
      * - ``itf_num``
        - ``uint8_t``
        - 视频流接口号。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool uvcd_drv_stream_endpoint_append(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc)

   为视频流端点注册类请求回调，用于处理以端点为接收方的类请求。驱动使用 ``desc->bEndpointAddress`` 匹配请求 ``wIndex`` 的低字节。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - 视频流端点描述符，驱动使用其中的 ``bEndpointAddress``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool uvcd_drv_open_stream_endpoint(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc)

   打开视频流端点。端点为 IN 方向时发送完成回调为 ``write_comp_cb``，为 OUT 方向时接收完成回调为 ``read_comp_cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - 待打开的视频流端点描述符。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或端点打开失败。

.. c:function:: bool uvcd_drv_close_stream_endpoint(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc)

   关闭视频流端点。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - 视频流端点描述符。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 关闭成功。
      * - ``false``
        - 参数非法或端点关闭失败。

.. c:function:: bool uvcd_drv_read(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc, void *buf, size_t len)

   从 OUT 视频流端点发起一次异步读取，接收主机发来的视频数据。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - 视频流端点描述符。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   读取完成后驱动调用 ``read_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

.. c:function:: bool uvcd_drv_write(uvcd_handle_t *uvcd, const usb_desc_endpoint_t *desc, const void *buf, size_t len)

   向 IN 视频流端点发起一次异步写入，向主机发送视频帧数据。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvcd``
        - ``uvcd_handle_t *``
        - UVC 类驱动句柄。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - 视频流端点描述符。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败。

   发送完成后驱动调用 ``write_comp_cb`` 通知应用。回调在 USB 中断上下文中执行，应用可在回调中继续调用本接口，实现视频数据的连续发送。

   发送完成后驱动调用 ``write_comp_cb`` 通知应用。回调在 USB 中断上下文中执行。

MSC类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

MSC 设备类驱动实现 USB 大容量存储类（Mass Storage Class）的 Bulk-Only 传输，处理 SCSI 命令并通过回调访问应用提供的存储介质。应用需填写 ``mscd_handle_t`` 后调用 ``mscd_drv_open()``，通常在 ``USBD_EVENT_ENUM_COMPLETED`` 回调中完成初始化。

驱动仅支持子类 ``MSC_SUBCLASS_SCSI``、协议 ``MSC_PROTOCOL_BULK_ONLY`` 和批量端点，处理 ``GET_MAX_LUN`` 与 ``BULK_ONLY_RESET`` 类请求。支持 ``TEST UNIT READY``、``REQUEST SENSE``、``INQUIRY``、``START STOP UNIT``、``READ CAPACITY(10)``、``READ(10)`` 和 ``WRITE(10)`` 命令，其他命令以 ``ILLEGAL REQUEST`` 结束；读写按单扇区流式进行：驱动在发送每个扇区前调用 ``read_sector``，在接收每个扇区后调用 ``write_sector``，数据经 ``sector_buf`` 中转。

.. c:struct:: mscd_handle_t

   MSC 设备类驱动句柄。各成员由应用在调用 ``mscd_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``itf_num``
        - ``uint8_t``
        - 是
        - MSC 接口号。
      * - ``subclass``
        - ``uint8_t``
        - 是
        - 接口子类，必须为 ``MSC_SUBCLASS_SCSI``。
      * - ``protocol``
        - ``uint8_t``
        - 是
        - 接口协议，必须为 ``MSC_PROTOCOL_BULK_ONLY``。
      * - ``device_type``
        - ``scsi_device_type_t``
        - 是
        - ``INQUIRY`` 响应中的外设类型，通常为 ``SCSI_DEVICE_TYPE_DIRECT_ACCESS``。
      * - ``max_lun``
        - ``uint8_t``
        - 是
        - 支持的最大逻辑单元号，``0`` 表示仅逻辑单元 0；不能大于 7。``GET_MAX_LUN`` 请求返回该值。
      * - ``vendor_id``
        - ``char[8]``
        - 否
        - ``INQUIRY`` 响应中的厂商识别字符串，驱动按原样复制 8 字节，不要求以 ``'\0'`` 结尾。
      * - ``product_id``
        - ``char[16]``
        - 否
        - ``INQUIRY`` 响应中的产品识别字符串，驱动按原样复制 16 字节，不要求以 ``'\0'`` 结尾。
      * - ``sector_buf``
        - ``void *``
        - 是
        - 单扇区数据缓冲区，长度至少为 ``sector_size``；``read_sector`` / ``write_sector`` 通过该缓冲区读写扇区数据。
      * - ``sector_size``
        - ``uint32_t``
        - 是
        - 扇区大小，单位字节。
      * - ``sector_count``
        - ``uint32_t``
        - 是
        - 扇区数量。
      * - ``in_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 批量 IN 端点描述符，驱动会打开该端点用于发送数据。
      * - ``out_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 批量 OUT 端点描述符，驱动会打开该端点用于接收数据。
      * - ``bulk_only_reset_cb``
        - ``void (*)(struct mscd_handle *)``
        - 否
        - ``BULK_ONLY_RESET`` 请求处理回调。驱动在复位传输状态、清除 sense 数据后调用该回调，随后重新开始接收 CBW。
      * - ``read_sector``
        - ``bool (*)(struct mscd_handle *, uint8_t, uint32_t)``
        - 否
        - ``READ(10)`` 发送每个扇区前调用，参数为逻辑单元号和当前扇区地址。回调需将扇区数据写入 ``sector_buf`` 并返回 ``true``；返回 ``false`` 时命令以 ``MEDIUM ERROR`` 结束。未设置时 ``READ(10)`` 以 ``HARDWARE ERROR`` 失败。
      * - ``write_sector``
        - ``bool (*)(struct mscd_handle *, uint8_t, uint32_t)``
        - 否
        - ``WRITE(10)`` 接收每个扇区后调用，参数含义同上。回调需处理 ``sector_buf`` 中的数据并返回 ``true``；返回 ``false`` 时命令以 ``MEDIUM ERROR`` 结束。未设置时 ``WRITE(10)`` 以 ``DATA PROTECT`` / ``WRITE PROTECTED`` 失败。
      * - ``bulk_only_stage`` 等
        - —
        - —
        - ``bulk_only_stage``、``sector_offset``、``sector_length``、``sector_start``、``actual_xfer_len``、``cbw``、``csw``、``temp_data`` 和 ``sense`` 为 Bulk-Only 传输的运行时上下文，驱动内部使用，应用无需初始化。

.. c:function:: bool mscd_drv_open(mscd_handle_t *msc)

   打开 MSC 设备类驱动。驱动注册接口控制请求回调，打开 IN / OUT 批量端点，并开始等待主机发送 CBW。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``mscd_handle_t *``
        - MSC 类驱动句柄。``usbd_handle``、``in_ep``、``out_ep``、``sector_buf``、``sector_size`` 和 ``sector_count`` 必须有效，``subclass`` 必须为 ``MSC_SUBCLASS_SCSI``，``protocol`` 必须为 ``MSC_PROTOCOL_BULK_ONLY``，``max_lun`` 不能大于 7。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法，或端点打开、回调注册失败。失败时驱动会关闭已打开的端点并注销接口控制请求回调。

   端点传输完成回调、类请求回调和 ``read_sector`` / ``write_sector`` 均在 USB 中断上下文中执行，回调内应避免耗时操作。

DFU类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

DFU 设备类驱动实现 USB 设备固件升级（Device Firmware Upgrade）类请求处理，支持 Runtime 与 DFU 两种工作模式。应用需填写 ``dfud_handle_t`` 后调用 ``dfud_drv_open()``，通常在 ``USBD_EVENT_ENUM_COMPLETED`` 回调中完成初始化；从 Runtime 模式切换到 DFU 模式后，需使用 DFU 描述符重新枚举并重新打开驱动。

驱动的接口描述符由应用提供：接口类为 ``USB_CLASS_APPLICATION_SPECIFIC``，子类为 ``DFU_SUBCLASS``，协议为 ``DFU_PROTOCOL_RUNTIME`` 或 ``DFU_PROTOCOL_DFU``，不带端点，并包含一个 ``dfu_desc_functional_t`` 功能描述符。驱动仅处理接收者为接口、请求类型为类（Class）的请求：

- Runtime 模式（``is_dfu_mode`` 为 ``false``）只接受 ``DETACH`` 请求。收到请求后，驱动在状态阶段调用 ``jump_dfu_cb``，由应用切换为 DFU 描述符并重新初始化 USB 设备。
- DFU 模式（``is_dfu_mode`` 为 ``true``）处理 ``DNLOAD``、``UPLOAD``、``CLRSTATUS`` 和 ``ABORT`` 请求。``DNLOAD`` 的 ``wLength`` 为 0 时表示 Manifest，驱动调用 ``jump_app_cb`` 通知应用跳转到新固件。
- ``GETSTATUS`` 和 ``GETSTATE`` 在两种模式下均可用。

下载与上传数据均经 ``sector_buf`` 中转。``DNLOAD`` 与 ``UPLOAD`` 的 ``wValue`` 为主机指定的块号（扇区号），驱动将其原样传给 ``write_sector`` / ``read_sector``。

.. c:struct:: dfud_handle_t

   DFU 设备类驱动句柄。各成员由应用在调用 ``dfud_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``itf_num``
        - ``uint8_t``
        - 是
        - DFU 接口号。
      * - ``is_dfu_mode``
        - ``bool``
        - 是
        - 工作模式。``false`` 为 Runtime 模式，``true`` 为 DFU 模式，决定驱动的初始状态和可接受的请求。
      * - ``sector_buf``
        - ``void *``
        - 是
        - 单扇区数据缓冲区，长度至少为 ``sector_size``。``DNLOAD`` 接收和 ``UPLOAD`` 发送的数据均存放于该缓冲区。
      * - ``sector_size``
        - ``uint32_t``
        - 是
        - 单次下载 / 上传的最大数据长度，单位字节，通常等于 Flash 扇区大小。
      * - ``poll_timeout``
        - ``uint32_t``
        - 否
        - ``GETSTATUS`` 响应中的 ``bwPollTimeout``，单位毫秒；驱动取该值的低 3 字节写入响应。
      * - ``jump_dfu_cb``
        - ``void (*)(struct dfud_handle *, uint16_t)``
        - 否
        - Runtime 模式收到 ``DETACH`` 请求后调用，``timeout`` 为请求的 ``wValue``，即主机指定的分离超时（毫秒）。应用通常在回调中切换为 DFU 描述符并重新初始化 USB 设备。
      * - ``clear_error_cb``
        - ``void (*)(struct dfud_handle *)``
        - 否
        - 收到 ``CLRSTATUS`` 请求后调用。驱动已在此之前将 ``status`` 置为 ``DFU_STATUS_OK``。
      * - ``reset_state_cb``
        - ``void (*)(struct dfud_handle *)``
        - 否
        - 收到 ``ABORT`` 请求后调用。驱动已在此之前将状态复位为 ``DFU_STATE_DFU_IDLE``。
      * - ``read_sector``
        - ``uint16_t (*)(struct dfud_handle *, uint16_t, uint16_t)``
        - 否
        - ``UPLOAD`` 请求处理回调。``sector`` 为块号（请求的 ``wValue``），``len`` 为请求的 ``wLength``。回调需将数据写入 ``sector_buf`` 并返回实际长度；返回 ``0`` 时发送零长度包。未设置时驱动发送零长度响应。
      * - ``write_sector``
        - ``dfu_status_t (*)(struct dfud_handle *, uint16_t, uint16_t)``
        - 否
        - ``DNLOAD`` 数据阶段完成后调用。``sector`` 为块号（请求的 ``wValue``），``len`` 为实际接收长度。回调需将 ``sector_buf`` 中的数据写入存储介质，并返回 ``dfu_status_t`` 状态。未设置时驱动不更新 ``status``。
      * - ``jump_app_cb``
        - ``dfu_status_t (*)(struct dfud_handle *)``
        - 否
        - 收到表示 Manifest 的零长度 ``DNLOAD`` 请求时调用。应用在此完成校验并跳转到新固件；返回 ``DFU_STATUS_OK`` 时驱动进入 ``DFU_STATE_DFU_MANIFEST_WAIT_RESET``，否则进入 ``DFU_STATE_DFU_ERROR``。
      * - ``state``、``status``、``temp_data``
        - —
        - —
        - DFU 状态机的运行时上下文，由驱动维护，应用无需初始化。``state`` 取值见 ``dfu_state_t``，``status`` 取值见 ``dfu_status_t``。

.. c:function:: bool dfud_drv_open(dfud_handle_t *dfud)

   打开 DFU 设备类驱动。驱动按 ``itf_num`` 注册接口控制请求回调，并根据 ``is_dfu_mode`` 将状态初始化为 ``DFU_STATE_APP_IDLE`` 或 ``DFU_STATE_DFU_IDLE``，将 ``status`` 置为 ``DFU_STATUS_OK``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfud``
        - ``dfud_handle_t *``
        - DFU 类驱动句柄。``usbd_handle``、``sector_buf`` 和 ``sector_size`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法或接口控制请求回调注册失败。失败时驱动会注销该接口的回调。

   类请求回调以及 ``read_sector`` / ``write_sector`` 等回调均在 USB 中断上下文中执行，回调内应避免耗时操作。

RNDIS类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

RNDIS 设备类驱动实现远程 NDIS（Remote NDIS）设备端，通过控制接口的封装命令处理 RNDIS 控制消息，并在数据端点上收发以太网帧。应用需填写 ``rndisd_handle_t`` 后调用 ``rndisd_drv_open()``，通常在 ``USBD_EVENT_ENUM_COMPLETED`` 回调中完成初始化。数据端点直接收发完整的 RNDIS 数据包，驱动不构造或解析数据包头，应用使用 ``rndis_oob_build()`` 构造发送数据包、使用 ``rndis_oob_parse()`` 解析接收数据包。

驱动要求控制接口类为 ``USB_CLASS_WIRELESS_CONTROLLER``、子类为 ``RNDIS_SUBCLASS``、协议为 ``RNDIS_PROTOCOL``，数据接口类为 ``USB_CLASS_CDC_DATA``。应用需填写控制接口号 ``ctrl_itf_num`` 与数据接口号 ``data_itf_num``，驱动使用 ``ctrl_itf_num`` 注册接口控制请求回调。头文件定义 ``RNDISD_DATA_BUF_SIZE`` （1580），驱动将其用于 ``INITIALIZE_CMPLT`` 的 ``MaxTransferSize`` 与 ``OID_GEN_MAXIMUM_TOTAL_SIZE`` 的响应值，示例按该大小分配收发缓冲区。

驱动在控制接口上处理以下类请求：

- ``SEND_ENCAPSULATED_COMMAND``：将主机下发的 RNDIS 控制消息接收到 ``message_buf`` （最多 256 字节），在状态阶段解析并处理：

  - ``INITIALIZE_MSG``：先调用 ``eth_deinit_cb``，再调用 ``eth_init_cb``，返回 ``INITIALIZE_CMPLT``；响应版本为 1.0、连接无关（``RNDIS_DF_CONNECTIONLESS``）、介质为 802.3，``MaxPacketsPerTransfer`` 为 1，``MaxTransferSize`` 为 ``RNDISD_DATA_BUF_SIZE``，``PacketAlignmentFactor`` 为 2。``eth_init_cb`` 未设置或返回 ``false`` 时响应状态为失败。
  - ``HALT_MSG``：调用 ``eth_deinit_cb``，不返回完成消息。
  - ``QUERY_MSG``：按 OID 查询并返回 ``QUERY_CMPLT``；不支持的 OID 返回 ``RNDIS_STATUS_NOT_SUPPORTED``。
  - ``SET_MSG``：返回 ``SET_CMPLT``。``OID_GEN_CURRENT_PACKET_FILTER`` 更新包过滤器状态，其余可由 ``QUERY_MSG`` 查询的 OID 直接返回成功但不生效，不支持的 OID 返回 ``RNDIS_STATUS_NOT_SUPPORTED``。
  - ``RESET_MSG``：与 ``INITIALIZE_MSG`` 相同地调用 ``eth_deinit_cb`` 和 ``eth_init_cb``，返回 ``RESET_CMPLT``，``AddressingReset`` 为 0。
  - ``KEEPALIVE_MSG``：返回状态为成功的 ``KEEPALIVE_CMPLT``。

  需要响应的控制消息填写在 ``complete_buf`` （最多 256 字节），随后驱动通过通知端点发送 ``RNDIS_RESPONSE_AVAILABLE`` 通知主机读取。

- ``GET_ENCAPSULATED_RESPONSE``：将 ``complete_buf`` 中的完成消息返回主机，消息长度取自其中的 ``MessageLength`` 字段。

``QUERY_MSG`` 支持的 OID 及响应值如下：

- ``OID_GEN_SUPPORTED_LIST``：返回驱动支持的 OID 列表。
- ``OID_GEN_HARDWARE_STATUS``：``NDIS_HARDWARE_STATUS_READY``。
- ``OID_GEN_MEDIA_SUPPORTED``、``OID_GEN_MEDIA_IN_USE``：``NDIS_MEDIUM_802_3``。
- ``OID_GEN_MAXIMUM_FRAME_SIZE``、``OID_GEN_TRANSMIT_BLOCK_SIZE``、``OID_GEN_RECEIVE_BLOCK_SIZE``：1500。
- ``OID_GEN_LINK_SPEED``：``eth_get_link_speed()`` 返回值除以 100，单位 100 bit/s；未设置回调时为 0。
- ``OID_GEN_VENDOR_ID``：``0x00FFFFFF``。
- ``OID_GEN_VENDOR_DESCRIPTION``：``vendor_description`` 字符串，长度为 ``strlen() + 1``。
- ``OID_GEN_VENDOR_DRIVER_VERSION``：``USB_DRIVER_VERSION_NUMBER``。
- ``OID_GEN_CURRENT_PACKET_FILTER``：当前包过滤器值。
- ``OID_GEN_MAXIMUM_TOTAL_SIZE``：``RNDISD_DATA_BUF_SIZE``。
- ``OID_GEN_MEDIA_CONNECT_STATUS``：``eth_is_connected()`` 返回 ``true`` 时为 ``NDIS_MEDIA_STATE_CONNECTED``，否则为 ``NDIS_MEDIA_STATE_DISCONNECTED``；未设置回调时为未连接。
- ``OID_GEN_XMIT_OK``、``OID_GEN_RCV_OK``、``OID_GEN_XMIT_ERROR``、``OID_GEN_RCV_ERROR``：``tx_ok``、``rx_ok``、``tx_err``、``rx_err`` 统计值。
- ``OID_GEN_RCV_NO_BUFFER``：0。
- ``OID_802_3_PERMANENT_ADDRESS``、``OID_802_3_CURRENT_ADDRESS``：``mac_addr``。
- ``OID_802_3_MULTICAST_LIST``：0。
- ``OID_802_3_MAXIMUM_LIST_SIZE``：1。

.. c:struct:: rndisd_handle_t

   RNDIS 设备类驱动句柄。各成员由应用在调用 ``rndisd_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``ctrl_itf_num``
        - ``uint8_t``
        - 是
        - RNDIS 控制接口号，驱动为该接口注册控制请求回调。
      * - ``data_itf_num``
        - ``uint8_t``
        - 是
        - RNDIS 数据接口号。
      * - ``notify_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 中断 IN 通知端点描述符，驱动打开该端点用于发送响应可用通知。
      * - ``in_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 批量 IN 端点描述符，设备通过该端点向主机发送以太网帧。
      * - ``out_ep``
        - ``const usb_desc_endpoint_t *``
        - 是
        - 批量 OUT 端点描述符，设备通过该端点接收主机发来的以太网帧。
      * - ``mac_addr``
        - ``uint8_t[6]``
        - 是
        - 本机 MAC 地址，用于响应 ``OID_802_3_PERMANENT_ADDRESS`` 与 ``OID_802_3_CURRENT_ADDRESS`` 查询。
      * - ``vendor_description``
        - ``char[16]``
        - 否
        - 厂商描述字符串，需在 16 字节内以 ``'\0'`` 结尾，用于响应 ``OID_GEN_VENDOR_DESCRIPTION``；未设置时为空字符串。
      * - ``eth_init_cb``
        - ``bool (*)(struct rndisd_handle *)``
        - 否
        - 以太网初始化回调，收到 ``INITIALIZE_MSG`` 或 ``RESET_MSG`` 时在 ``eth_deinit_cb`` 之后调用；返回 ``true`` 表示成功，未设置时初始化响应状态为失败。
      * - ``eth_deinit_cb``
        - ``bool (*)(struct rndisd_handle *)``
        - 否
        - 以太网反初始化回调，收到 ``INITIALIZE_MSG``、``HALT_MSG`` 或 ``RESET_MSG`` 时调用，返回值被忽略。
      * - ``eth_is_connected``
        - ``bool (*)(struct rndisd_handle *)``
        - 否
        - 查询物理链路是否连接，用于响应 ``OID_GEN_MEDIA_CONNECT_STATUS``；未设置时视为未连接。
      * - ``eth_get_link_speed``
        - ``uint32_t (*)(struct rndisd_handle *)``
        - 否
        - 查询链路速率，单位 bit/s；驱动将其除以 100 后作为 ``OID_GEN_LINK_SPEED`` 的响应值。未设置时返回 0。
      * - ``read_comp_cb``
        - ``void (*)(struct rndisd_handle *, void *, size_t)``
        - 否
        - OUT 端点接收完成回调。``buf`` 指向接收缓冲区起始处保存的完整 RNDIS 数据包，``len`` 为包含 RNDIS 数据包头的总长度；应用可使用 ``rndis_oob_parse()`` 提取以太网帧。
      * - ``write_comp_cb``
        - ``void (*)(struct rndisd_handle *, const void *, size_t)``
        - 否
        - IN 端点发送完成回调。``buf`` 为发送缓冲区起始地址，``len`` 为包含 RNDIS 数据包头的总长度。
      * - ``comm_busy`` 等
        - —
        - —
        - ``comm_busy``、``tx_ok``、``tx_err``、``rx_ok``、``rx_err``、``packet_filter``、``message_buf`` 和 ``complete_buf`` 为控制消息与收发统计的运行时上下文，驱动内部使用，应用无需初始化。

.. c:function:: bool rndisd_drv_open(rndisd_handle_t *rndisd)

   打开 RNDIS 设备类驱动。驱动为 ``ctrl_itf_num`` 对应的控制接口注册类请求回调，打开通知端点、IN 端点和 OUT 端点，并清零收发统计与包过滤器状态。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndisd``
        - ``rndisd_handle_t *``
        - RNDIS 类驱动句柄。``usbd_handle``、``notify_ep``、``in_ep`` 和 ``out_ep`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 参数非法、接口回调注册失败或端点打开失败。失败时驱动会关闭已打开的端点并注销接口回调。

.. c:function:: bool rndisd_drv_connection_changed(rndisd_handle_t *rndisd, bool is_connected)

   更新网络连接状态并向主机发送状态变化通知。驱动在 ``complete_buf`` 中构造 ``RNDIS_INDICATE_STATUS_MSG`` （连接状态为 ``RNDIS_STATUS_MEDIA_CONNECT`` 或 ``RNDIS_STATUS_MEDIA_DISCONNECT``），再通过通知端点发送响应可用通知，主机随后通过 ``GET_ENCAPSULATED_RESPONSE`` 读取该消息。该函数为异步操作。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndisd``
        - ``rndisd_handle_t *``
        - RNDIS 类驱动句柄。
      * - ``is_connected``
        - ``bool``
        - 为 ``true`` 表示网络已连接，为 ``false`` 表示已断开。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 通知提交成功。
      * - ``false``
        - 句柄为空、正在处理控制命令或通知端点忙。

.. c:function:: bool rndisd_drv_read(rndisd_handle_t *rndisd, void *buf, size_t len)

   从 RNDIS 数据 OUT 端点发起一次异步读取，接收主机发来的以太网帧。数据以完整 RNDIS 数据包形式读入 ``buf``，驱动不解析或校验数据包头，接收完成后直接调用 ``read_comp_cb`` 通知应用，由应用使用 ``rndis_oob_parse()`` 提取以太网帧。回调在 USB 中断上下文中执行。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndisd``
        - ``rndisd_handle_t *``
        - RNDIS 类驱动句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区，需容纳 RNDIS 数据包头与以太网帧。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数（包含 RNDIS 数据包头），不能为 0。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败，如参数非法、端点忙或被 stall。

.. c:function:: bool rndisd_drv_write(rndisd_handle_t *rndisd, const void *buf, size_t len)

   向 RNDIS 数据 IN 端点发起一次异步写入，向主机发送以太网帧。``buf`` 需包含已构造好的完整 RNDIS 数据包，驱动不填写 ``rndis_data_packet_t`` 数据包头，直接按 ``len`` 发送；应用可使用 ``rndis_oob_build()`` 在缓冲区起始处构造数据包头。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndisd``
        - ``rndisd_handle_t *``
        - RNDIS 类驱动句柄。
      * - ``buf``
        - ``const void *``
        - 发送数据的缓冲区，起始处为 ``rndis_data_packet_t`` 数据包头，其后为以太网帧，由应用预先构造。缓冲区在操作完成前必须保持有效。
      * - ``len``
        - ``size_t``
        - RNDIS 数据包总长度，包含 RNDIS 数据包头，不能为 0。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、端点忙或被 stall。

   发送完成后驱动调用 ``write_comp_cb`` 通知应用，回调中的 ``buf`` 为发送缓冲区首地址，``len`` 为发送的总长度。回调在 USB 中断上下文中执行。

CH372厂商驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CH372 设备厂商驱动用于实现 CH372 厂商自定义设备。设备类为厂商特定类（``USB_CLASS_VENDOR_SPECIFIC``），子类与协议均为 ``0xFF``，VID/PID 为 ``CH372_VID``（``0x1A86``）/ ``CH372_PID``（``0x5537``）；相关常量定义于 ``include/vendor/wch/ch372/ch372.h``。典型使用流程如下：

1. 在 ``USBD_EVENT_ENUM_COMPLETED`` 事件回调中填写 ``ch372d_handle_t``，设置 ``usbd_handle``、``itf_num`` 和收发完成回调；
2. 调用 ``ch372d_drv_open()`` 打开驱动；
3. 为每个需要使用的端点调用 ``ch372d_drv_endp_append()``；
4. 通过 ``ch372d_drv_read()`` / ``ch372d_drv_write()`` 异步收发数据。

.. c:struct:: ch372d_handle_t

   CH372 设备厂商驱动句柄。各成员由应用在调用 ``ch372d_drv_open()`` 前填写。

   .. list-table::

      * - 成员
        - 类型
        - 必选
        - 说明
      * - ``usbd_handle``
        - ``usbd_handle_t *``
        - 是
        - 关联的设备核心驱动句柄。
      * - ``itf_num``
        - ``uint8_t``
        - 是
        - CH372 接口号。当前驱动仅保存该字段，不注册接口控制请求回调。
      * - ``read_comp_cb``
        - ``void (*)(struct ch372d_handle *, usb_endp_t, void *, size_t)``
        - 否
        - OUT 端点接收完成回调。``endp`` 为完成传输的端点地址，``buf`` 为接收缓冲区起始地址，``len`` 为实际接收字节数。回调在 USB 中断上下文中执行。
      * - ``write_comp_cb``
        - ``void (*)(struct ch372d_handle *, usb_endp_t, const void *, size_t)``
        - 否
        - IN 端点发送完成回调。``endp`` 为完成传输的端点地址，``buf`` 为发送缓冲区起始地址，``len`` 为实际发送字节数。回调在 USB 中断上下文中执行。

.. c:function:: bool ch372d_drv_open(ch372d_handle_t *ch372d)

   打开 CH372 设备厂商驱动。该函数检查句柄与关联的设备核心驱动句柄是否有效，不打开端点，也不注册接口请求回调；端点需在之后通过 ``ch372d_drv_endp_append()`` 逐个追加。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372d``
        - ``ch372d_handle_t *``
        - CH372 厂商驱动句柄。``usbd_handle`` 必须有效。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - ``ch372d`` 为空或 ``usbd_handle`` 为空。

.. c:function:: bool ch372d_drv_endp_append(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc)

   按端点描述符打开一个 CH372 端点并关联到驱动实例。驱动根据 ``bEndpointAddress`` 的方向选择完成回调：IN 端点使用 ``write_comp_cb``，OUT 端点使用 ``read_comp_cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372d``
        - ``ch372d_handle_t *``
        - CH372 厂商驱动句柄。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - 端点描述符，``bEndpointAddress`` 的端点号不能为 0。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 端点打开成功。
      * - ``false``
        - 参数非法或端点打开失败。

.. c:function:: bool ch372d_drv_read(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc, void *buf, size_t len)

   从指定 OUT 端点发起一次异步读取，等待主机下发数据。接收完成后由驱动调用 ``read_comp_cb`` 通知应用。``buf`` 在操作完成前必须保持有效。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372d``
        - ``ch372d_handle_t *``
        - CH372 厂商驱动句柄，必须有效。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - OUT 端点描述符，驱动使用其中的 ``bEndpointAddress``，必须有效。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败，如句柄为空或端点号为 0。

.. c:function:: bool ch372d_drv_write(ch372d_handle_t *ch372d, const usb_desc_endpoint_t *desc, const void *buf, size_t len)

   向指定 IN 端点发起一次异步写入，向主机发送数据。发送完成后由驱动调用 ``write_comp_cb`` 通知应用。``buf`` 在操作完成前必须保持有效。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372d``
        - ``ch372d_handle_t *``
        - CH372 厂商驱动句柄，必须有效。
      * - ``desc``
        - ``const usb_desc_endpoint_t *``
        - IN 端点描述符，驱动使用其中的 ``bEndpointAddress``，必须有效。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送数据的字节数。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 请求提交失败，如参数非法或端点忙（上一次发送尚未完成）。

.. note::

   ``read_comp_cb`` 与 ``write_comp_cb`` 在 USB 中断上下文中执行，回调内应避免耗时操作；回调中可继续调用 ``ch372d_drv_read()`` / ``ch372d_drv_write()`` 发起下一轮传输。

主机
----------------------------

核心驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

主机核心驱动负责主机端口状态检测、设备枚举、设备挂起 / 恢复以及传输调度。应用通过板级函数 ``board_usb_init(index, USB_MODE_HOST)`` 获取主机句柄。

.. c:type:: usbh_handle_t

   主机驱动句柄，类型不透明。由 ``board_usb_init()`` 返回。

.. c:type:: usbh_device_t

   已枚举 USB 设备的句柄，类型不透明。该句柄由主机核心驱动内部管理，类驱动通过回调使用，应用无需直接操作。

.. c:function:: bool usbh_drv_open(usbh_handle_t *h)

   打开 USB 主机驱动，使能主机端口。一般调用顺序为：先 ``usbh_drv_open()``，再打开所需的类驱动（``hubh_drv_open()``、``hidh_drv_open()``、``cdch_acm_drv_open()``、``msch_drv_open()``）。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 打开成功。
      * - ``false``
        - 打开失败。

.. c:function:: void usbh_drv_task(usbh_handle_t *h)

   主机核心驱动任务处理函数，处理端口状态变化、设备枚举、挂起 / 恢复和传输调度。应用需在主循环中周期性调用，且在调用前不要长时间阻塞。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

.. c:function:: bool usbh_drv_close(usbh_handle_t *h)

   关闭 USB 主机驱动，移除已连接设备并关闭主机端口。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 关闭成功。
      * - ``false``
        - 关闭失败。

HUB类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

HUB 类驱动用于支持外部 USB HUB，使主机能够通过 HUB 端口连接多级设备。

.. c:function:: bool hubh_drv_open(usbh_handle_t *h)

   向主机注册 HUB 类驱动。主机枚举到 HUB 设备后，由该驱动管理其下行端口。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: void hubh_drv_task(void)

   HUB 类驱动任务处理函数，处理 HUB 枚举和下行端口状态。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool hubh_drv_close(usbh_handle_t *h)

   注销 HUB 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

HID类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

HID 主机类驱动完成 HID 设备的枚举、报告描述符读取以及输入 / 输出报告的传输，不包含键盘、鼠标等具体设备类型的解析。应用通过 ``hidh_drv_open()`` 注册驱动，在主循环中调用 ``hidh_drv_task()``，然后使用 ``hidh_get_count()`` / ``hidh_get_handle()`` 获取已枚举的 HID 实例，并通过 ``hidh_get_report()`` / ``hidh_set_report()`` 发起异步报告传输。报告描述符可通过 ``hidh_get_report_desc()`` 获取，由应用自行解析。典型使用流程如下：

1. 调用 ``hidh_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``hidh_drv_task()``；
3. 通过 ``hidh_get_count()`` / ``hidh_get_handle()`` 获取已枚举的 HID 实例；
4. 对每个实例调用 ``hidh_get_report()`` 读取输入报告，需要输出报告时调用 ``hidh_set_report()``。

.. c:type:: hidh_handle_t

   HID 主机实例句柄，类型不透明。由类驱动在设备绑定后创建，设备枚举完成后可通过 ``hidh_get_handle()`` 获取。

.. c:type:: hidh_get_report_cb

   读取报告完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hid``
        - ``hidh_handle_t *``
        - HID 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示读取成功；为 ``false`` 表示传输失败、超时或端点返回 STALL。
      * - ``buf``
        - ``void *``
        - 接收报告数据的缓冲区，即调用 ``hidh_get_report()`` 时传入的缓冲区。
      * - ``len``
        - ``size_t``
        - 实际读取的字节数；读取失败时无意义。

.. c:type:: hidh_set_report_cb

   设置报告完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hid``
        - ``hidh_handle_t *``
        - HID 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示发送成功；为 ``false`` 表示传输失败、超时或端点返回 STALL。
      * - ``buf``
        - ``void *``
        - 发送报告数据的缓冲区，即调用 ``hidh_set_report()`` 时传入的缓冲区。
      * - ``len``
        - ``size_t``
        - 实际发送的字节数；发送失败时无意义。

.. c:function:: bool hidh_drv_open(usbh_handle_t *h)

   向主机注册 HID 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: void hidh_drv_task(void)

   HID 类驱动任务处理函数，完成 HID 设备的 ``SET_IDLE`` 请求、报告描述符读取和端点打开，枚举失败时解除设备绑定。驱动不会主动读取输入报告，也不解析键盘、鼠标等设备数据，报告传输由应用调用 ``hidh_get_report()`` / ``hidh_set_report()`` 发起。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool hidh_drv_close(usbh_handle_t *h)

   注销 HID 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

.. c:function:: size_t hidh_get_count(void)

   获取已完成枚举的 HID 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 HID 实例数量。
      * - ``0``
        - 未连接 HID 设备。

.. c:function:: hidh_handle_t *hidh_get_handle(size_t index)

   按索引获取已枚举的 HID 实例句柄。索引按设备枚举完成顺序从 0 开始编号，设备断开或重新枚举后索引可能变化。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``hidh_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: const uint8_t *hidh_get_report_desc(hidh_handle_t *hid, size_t *len)

   获取 HID 实例在枚举时读取的报告描述符。驱动仅保存报告描述符原始数据，不进行解析，应用可自行解析。返回的指针指向驱动内部缓冲区，在设备解绑前有效。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hid``
        - ``hidh_handle_t *``
        - HID 实例句柄。
      * - ``len``
        - ``size_t *``
        - 用于返回报告描述符长度，不能为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - 报告描述符指针
        - 参数有效时返回指向报告描述符数据的指针。
      * - ``NULL``
        - 参数非法。

.. c:function:: bool hidh_get_report(hidh_handle_t *hid, uint8_t report_id, void *buf, size_t len, uint32_t timeout, hidh_get_report_cb cb)

   从 HID 实例发起一次异步输入报告读取。若实例带中断 IN 端点，则通过该端点读取，此时忽略 ``report_id``，报告数据按设备发送的原始内容写入 ``buf``；否则通过控制传输发送 ``GET_REPORT`` 请求（报告类型为 Input），``report_id`` 写入请求的 ``wValue`` 低字节。完成后调用 ``cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hid``
        - ``hidh_handle_t *``
        - HID 实例句柄。
      * - ``report_id``
        - ``uint8_t``
        - 报告 ID，仅在使用控制传输读取时使用。
      * - ``buf``
        - ``void *``
        - 接收报告数据的缓冲区，在传输完成前须保持有效。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``hidh_get_report_cb``
        - 读取完成回调；可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 参数非法，或对应端点 / 控制传输正忙。

.. c:function:: bool hidh_set_report(hidh_handle_t *hid, uint8_t report_id, const void *buf, size_t len, uint32_t timeout, hidh_set_report_cb cb)

   向 HID 实例发起一次异步输出报告发送。若实例带中断 OUT 端点，则通过该端点发送，此时忽略 ``report_id``，``buf`` 中的数据按原始内容发送；否则通过控制传输发送 ``SET_REPORT`` 请求（报告类型为 Output），``report_id`` 写入请求的 ``wValue`` 低字节。完成后调用 ``cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``hid``
        - ``hidh_handle_t *``
        - HID 实例句柄。
      * - ``report_id``
        - ``uint8_t``
        - 报告 ID，仅在使用控制传输发送时使用。
      * - ``buf``
        - ``const void *``
        - 待发送报告数据的缓冲区，在传输完成前须保持有效。
      * - ``len``
        - ``size_t``
        - 待发送的字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``hidh_set_report_cb``
        - 发送完成回调；可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 参数非法，或对应端点 / 控制传输正忙。

CDC-ACM类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CDC-ACM 主机类驱动实现 USB 虚拟串口主机端。典型使用流程如下：

1. 调用 ``cdch_acm_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``cdch_acm_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``cdch_acm_get_count()`` / ``cdch_acm_get_handle()`` 获取已枚举的 CDC-ACM 实例；
4. 使用 ``cdch_acm_open()`` 配置线路参数并打开实例，然后进行异步读写。

.. c:type:: cdch_acm_handle_t

   CDC-ACM 主机实例句柄，类型不透明。由类驱动在设备枚举完成后创建，应用通过 ``cdch_acm_get_handle()`` 获取。

.. c:type:: cdch_acm_open_cb

   实例打开完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示线路参数设置成功、实例已打开。

.. c:type:: cdch_acm_read_cb

   读取完成回调函数类型。回调在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``buf``
        - ``const void *``
        - 本次接收到的数据。
      * - ``len``
        - ``size_t``
        - 本次接收到的字节数。

.. c:type:: cdch_acm_write_cb

   写入完成回调函数类型。回调在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``buf``
        - ``const void *``
        - 本次发送的数据。
      * - ``len``
        - ``size_t``
        - 本次发送的字节数。

.. c:function:: bool cdch_acm_drv_open(usbh_handle_t *h)

   向主机注册 CDC-ACM 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::
      :widths: 16 84
      :header-rows: 1

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: void cdch_acm_drv_task(void)

   CDC-ACM 类驱动任务处理函数，处理实例枚举、线路参数设置、控制信号和读写传输。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool cdch_acm_drv_close(usbh_handle_t *h)

   注销 CDC-ACM 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

.. c:function:: size_t cdch_acm_get_count(void)

   获取已完成枚举的 CDC-ACM 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 CDC-ACM 实例数量。
      * - ``0``
        - 未连接设备。

.. c:function:: cdch_acm_handle_t *cdch_acm_get_handle(size_t index)

   按索引获取 CDC-ACM 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``cdch_acm_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: void cdch_acm_open(cdch_acm_handle_t *acm, const cdc_line_coding_t *line_coding, cdch_acm_open_cb cb)

   以指定线路参数打开 CDC-ACM 实例。该函数仅记录请求，实际 ``SET_LINE_CODING`` 请求由 ``cdch_acm_drv_task()`` 异步完成，完成后调用 ``cb``。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``line_coding``
        - ``const cdc_line_coding_t *``
        - 线路参数，函数内部会复制该结构。
      * - ``cb``
        - ``cdch_acm_open_cb``
        - 打开完成回调；参数非法时以 ``rst = false`` 调用。

.. c:function:: void cdch_acm_close(cdch_acm_handle_t *acm)

   关闭 CDC-ACM 实例。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。

.. c:function:: bool cdch_acm_is_open(cdch_acm_handle_t *acm)

   查询 CDC-ACM 实例是否已打开。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 实例已打开。
      * - ``false``
        - 实例未打开。

.. c:function:: bool cdch_acm_read(cdch_acm_handle_t *acm, void *buf, size_t len, uint32_t timeout, cdch_acm_read_cb cb)

   从 CDC-ACM 实例发起一次异步读取。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``cdch_acm_read_cb``
        - 读取完成回调。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 实例未打开、参数非法或端点忙。

   ``cb`` 在传输成功时由类驱动调用。

.. c:function:: bool cdch_acm_write(cdch_acm_handle_t *acm, const void *buf, size_t len, uint32_t timeout, cdch_acm_write_cb cb)

   向 CDC-ACM 实例发起一次异步写入。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``cdch_acm_write_cb``
        - 写入完成回调。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 实例未打开、参数非法或端点忙。

   ``cb`` 在传输成功时由类驱动调用。

.. c:function:: void cdch_acm_set_dtr(cdch_acm_handle_t *acm, bool dtr)

   设置 DTR 信号。该状态与 RTS 一起在下一次 ``cdch_acm_drv_task()`` 中通过 ``SET_CONTROL_LINE_STATE`` 请求发送。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``dtr``
        - ``bool``
        - 为 ``true`` 时置位 DTR，为 ``false`` 时清除。

.. c:function:: void cdch_acm_set_rts(cdch_acm_handle_t *acm, bool rts)

   设置 RTS 信号。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``rts``
        - ``bool``
        - 为 ``true`` 时置位 RTS，为 ``false`` 时清除。

.. c:function:: void cdch_acm_set_break(cdch_acm_handle_t *acm, bool brk)

   设置 break 状态。为 ``true`` 时发送持续时间为 ``0xFFFF`` 的 break，为 ``false`` 时发送持续时间为 0 的 break。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``brk``
        - ``bool``
        - break 状态。

.. c:function:: void cdch_acm_send_break(cdch_acm_handle_t *acm, uint16_t duration)

   发送指定持续时间的 break 信号。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。
      * - ``duration``
        - ``uint16_t``
        - break 持续时间。

.. c:function:: bool cdch_acm_get_dtr(cdch_acm_handle_t *acm)

   获取当前 DTR 状态。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - DTR 已置位。
      * - ``false``
        - DTR 未置位。

.. c:function:: bool cdch_acm_get_rts(cdch_acm_handle_t *acm)

   获取当前 RTS 状态。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``acm``
        - ``cdch_acm_handle_t *``
        - CDC-ACM 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - RTS 已置位。
      * - ``false``
        - RTS 未置位。

CDC-ECM类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CDC-ECM 主机类驱动实现以太网控制模型的主机端。典型使用流程如下：

1. 调用 ``cdch_ecm_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``cdch_ecm_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``cdch_ecm_get_count()`` / ``cdch_ecm_get_handle()`` 获取已枚举的 CDC-ECM 实例；
4. 调用 ``cdch_ecm_open()`` 打开实例，然后进行异步读写。

驱动按接口类 ``USB_CLASS_CDC`` 和子类 ``CDC_SUBCLASS_ETHERNET_CONTROL_MODEL`` 匹配设备。绑定后驱动依次读取 MAC 地址字符串描述符、将数据接口切换到关闭状态并设置以太网包过滤器；打开实例时再切换到数据接口的启用设置并打开通知、IN 和 OUT 端点。

.. c:type:: cdch_ecm_handle_t

   CDC-ECM 主机实例句柄，类型不透明。由类驱动在设备枚举完成后创建，应用通过 ``cdch_ecm_get_handle()`` 获取。

.. c:type:: cdch_ecm_open_cb

   实例打开完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示数据接口切换和端点打开成功、实例已打开。

.. c:type:: cdch_ecm_connect_change_cb

   网络连接状态变化回调函数类型，由设备的网络连接状态通知触发。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``connected``
        - ``bool``
        - 为 ``true`` 表示网络已连接。

.. c:type:: cdch_ecm_speed_change_cb

   连接速度变化回调函数类型，由设备的连接速度变化通知触发。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``upload_speed``
        - ``uint32_t``
        - 上行速率，单位 bit/s。
      * - ``download_speed``
        - ``uint32_t``
        - 下行速率，单位 bit/s。

.. c:type:: cdch_ecm_read_cb

   读取完成回调函数类型。回调在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``buf``
        - ``const void *``
        - 本次接收到的以太网帧。
      * - ``len``
        - ``size_t``
        - 本次接收到的字节数。

.. c:type:: cdch_ecm_write_cb

   写入完成回调函数类型。回调在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``buf``
        - ``const void *``
        - 本次发送的以太网帧。
      * - ``len``
        - ``size_t``
        - 本次发送的字节数。

.. c:function:: bool cdch_ecm_drv_open(usbh_handle_t *h)

   向主机注册 CDC-ECM 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: void cdch_ecm_drv_task(void)

   CDC-ECM 类驱动任务处理函数，处理设备枚举、实例打开 / 关闭、通知读取和数据传输。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool cdch_ecm_drv_close(usbh_handle_t *h)

   注销 CDC-ECM 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

.. c:function:: size_t cdch_ecm_get_count(void)

   获取已完成枚举的 CDC-ECM 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 CDC-ECM 实例数量。
      * - ``0``
        - 未连接设备。

.. c:function:: cdch_ecm_handle_t *cdch_ecm_get_handle(size_t index)

   按索引获取 CDC-ECM 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``cdch_ecm_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: void cdch_ecm_open(cdch_ecm_handle_t *ecm, cdch_ecm_open_cb open_cb, cdch_ecm_connect_change_cb connect_cb, cdch_ecm_speed_change_cb speed_cb)

   打开 CDC-ECM 实例。该函数仅记录目标状态和回调，实际数据接口切换与端点打开由 ``cdch_ecm_drv_task()`` 异步完成，完成后调用 ``open_cb``。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``open_cb``
        - ``cdch_ecm_open_cb``
        - 打开完成回调；``ecm`` 为空时以 ``rst = false`` 调用。
      * - ``connect_cb``
        - ``cdch_ecm_connect_change_cb``
        - 网络连接状态变化回调。
      * - ``speed_cb``
        - ``cdch_ecm_speed_change_cb``
        - 连接速度变化回调。

.. c:function:: void cdch_ecm_close(cdch_ecm_handle_t *ecm)

   关闭 CDC-ECM 实例。该函数仅记录目标状态，实际接口切换和端点关闭由 ``cdch_ecm_drv_task()`` 异步完成。该函数无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。

.. c:function:: const uint8_t *cdch_ecm_get_mac_addr(cdch_ecm_handle_t *ecm)

   获取实例的 MAC 地址。该地址由设备提供的 MAC 地址字符串描述符解析得到。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - MAC 地址指针
        - 指向 6 字节 MAC 地址的指针。
      * - ``NULL``
        - 句柄为空。

.. c:function:: bool cdch_ecm_is_open(cdch_ecm_handle_t *ecm)

   查询 CDC-ECM 实例是否已打开。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 实例已打开。
      * - ``false``
        - 实例未打开。

.. c:function:: bool cdch_ecm_is_connected(cdch_ecm_handle_t *ecm)

   查询 CDC-ECM 实例的网络连接状态。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 网络已连接。
      * - ``false``
        - 网络未连接。

.. c:function:: bool cdch_ecm_get_speed(cdch_ecm_handle_t *ecm, uint32_t *upload_speed, uint32_t *download_speed)

   获取最近一次连接速度变化通知中的速率。未收到通知前，速率为 0。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``upload_speed``
        - ``uint32_t *``
        - 输出参数，上行速率，单位 bit/s。
      * - ``download_speed``
        - ``uint32_t *``
        - 输出参数，下行速率，单位 bit/s。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 获取成功。
      * - ``false``
        - 参数为空。

.. c:function:: bool cdch_ecm_read(cdch_ecm_handle_t *ecm, void *buf, size_t len, uint32_t timeout, cdch_ecm_read_cb cb)

   从 CDC-ECM 实例发起一次异步读取，接收设备发来的以太网帧。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``cdch_ecm_read_cb``
        - 读取完成回调。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 实例未打开、网络未连接、参数非法或端点忙。

   ``cb`` 在传输成功时由类驱动调用。

.. c:function:: bool cdch_ecm_write(cdch_ecm_handle_t *ecm, const void *buf, size_t len, uint32_t timeout, cdch_ecm_write_cb cb)

   向 CDC-ECM 实例发起一次异步写入，发送以太网帧。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ecm``
        - ``cdch_ecm_handle_t *``
        - CDC-ECM 实例句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``len``
        - ``size_t``
        - 待发送的字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``cdch_ecm_write_cb``
        - 写入完成回调。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 实例未打开、网络未连接、参数非法或端点忙。

   ``cb`` 在传输成功时由类驱动调用。若发送长度恰为端点最大包长的整数倍，驱动会自动追加零长度包，回调中的 ``len`` 仍为原始长度。

UAC类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

UAC 主机类驱动实现 USB 音频类设备的主机端，完成音频控制接口和音频流接口的枚举与解析，并提供音频流的异步打开、关闭和数据传输。典型使用流程如下：

1. 调用 ``uach_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``uach_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``uach_get_count()`` / ``uach_get_handle()`` 获取已枚举的 UAC 实例；
4. 通过 ``uach_get_stream_count()`` / ``uach_get_stream_handle()`` 遍历音频流接口，调用 ``uach_stream_get_info()`` 查询流的当前状态，调用 ``uach_stream_get_alt_info()`` 遍历各备用设置的格式与端点信息；
5. 调用 ``uach_stream_set_alt_setting()`` 切换到选中的备用设置，端点支持频率控制时再调用 ``uach_stream_set_sample_rate()`` 设置采样率；
6. 流就绪后调用 ``uach_stream_capture()`` / ``uach_stream_playback()`` 按包收发音频数据；关闭流时将备用设置切换回 0。

驱动按接口类 ``USB_CLASS_AUDIO`` 和子类 ``UAC_SUBCLASS_AUDIO_CONTROL`` 匹配设备，仅支持全速和高速设备以及 UAC 1.0（``bcdADC`` 为 ``0x0100``）。绑定设备时驱动解析并校验 AudioControl 拓扑与各音频流接口的描述符：音频流接口必须提供无端点的备用设置 0；非零备用设置必须包含等时数据端点及 AS 通用描述符、格式类型描述符和类特定端点描述符，可选的同步端点必须为等时端点并被数据端点的 ``bSynchAddress`` 引用。驱动仅支持 Type I 和 Type III 格式，Type II 备用设置会被跳过。流方向由 ``bTerminalLink`` 关联的 USB Streaming 端子决定。绑定完成后，驱动在任务中依次将各音频流接口切换到备用设置 0，此后实例才可通过 ``uach_get_count()`` / ``uach_get_handle()`` 获取；描述符校验失败时驱动放弃绑定，枚举控制传输失败时自动解除绑定。

.. note::

   切换备用设置、设置采样率以及数据包传输均为异步操作：接口调用仅提交请求，由 ``uach_drv_task()`` 推进，完成时在主机任务上下文中调用回调。同一音频流同一时间只允许一个控制请求，请求处理期间再次调用 ``uach_stream_set_alt_setting()`` 或 ``uach_stream_set_sample_rate()`` 会返回 ``false``。

.. c:type:: uach_handle_t

   UAC 主机实例句柄，类型不透明。由类驱动在设备枚举完成后创建，应用通过 ``uach_get_handle()`` 获取。

.. c:type:: uach_stream_handle_t

   音频流接口句柄，类型不透明。由类驱动在绑定设备时创建，应用通过 ``uach_get_stream_handle()`` 获取；对应 UAC 实例解除绑定后该句柄失效。

.. c:enum:: uach_stream_dir_t

   音频流方向。

   .. list-table::

      * - 取值
        - 数值
        - 说明
      * - ``UACH_STREAM_DIR_CAPTURE``
        - 0
        - 采集流，数据从设备发往主机。
      * - ``UACH_STREAM_DIR_PLAYBACK``
        - 1
        - 播放流，数据从主机发往设备。

.. c:struct:: uach_stream_info_t

   音频流接口的当前信息，由 ``uach_stream_get_info()`` 填充。

   .. list-table::

      * - 成员
        - 类型
        - 说明
      * - ``itf_num``
        - ``uint8_t``
        - 音频流接口号。
      * - ``dir``
        - ``uint8_t``
        - 流方向，取值见 ``uach_stream_dir_t``。
      * - ``terminal_link``
        - ``uint8_t``
        - 流关联的 USB Streaming 端子 ID。
      * - ``alt_count``
        - ``uint8_t``
        - 可用的非零备用设置数量，受 ``UACH_MAX_STREAM_ALT_SETTING_COUNT`` 限制，也是 ``uach_stream_get_alt_info()`` 的索引上限。
      * - ``cur_alt``
        - ``uint8_t``
        - 当前生效的备用设置；为 0 表示流处于空闲（零带宽）状态。
      * - ``channel_config``
        - ``uint16_t``
        - 关联端子的声道空间位置位图。
      * - ``cur_sample_freq``
        - ``uint32_t``
        - 当前采样率，单位 Hz；为 0 表示未知。

.. c:struct:: uach_stream_alt_info_t

   音频流接口某个非零备用设置的详细信息，由 ``uach_stream_get_alt_info()`` 填充。

   .. list-table::

      * - 成员
        - 类型
        - 说明
      * - ``alt_setting``
        - ``uint8_t``
        - 该备用设置的 ``bAlternateSetting``，用于调用 ``uach_stream_set_alt_setting()``。
      * - ``delay``
        - ``uint8_t``
        - AS 通用描述符中的 ``bDelay``，单位帧。
      * - ``format_type``
        - ``uint8_t``
        - 格式类型，取值见 ``uac_format_type_t``。驱动仅接受 ``UAC_FORMAT_TYPE_I`` 和 ``UAC_FORMAT_TYPE_III``。
      * - ``channels``
        - ``uint8_t``
        - 声道数，即 ``bNrChannels``。
      * - ``sub_frame_size``
        - ``uint8_t``
        - 每个声道每个采样的字节数，即 ``bSubframeSize``。
      * - ``bit_resolution``
        - ``uint8_t``
        - 采样位深，单位 bit。
      * - ``sample_freq_type``
        - ``uint8_t``
        - 采样率类型，即 ``bSamFreqType``。为 0 表示连续范围，此时使用 ``min_sample_freq`` / ``max_sample_freq``；大于 0 表示离散采样率的个数，此时使用 ``sample_freq``。
      * - ``sample_freq_count``
        - ``uint8_t``
        - ``sample_freq`` 中的有效条目数，不超过 ``UACH_MAX_SAMPLE_FREQ`` （8）。
      * - ``endp_addr``
        - ``uint8_t``
        - 等时数据端点的地址。
      * - ``sync_endp_addr``
        - ``uint8_t``
        - 等时同步端点的地址，没有同步端点时为 0。
      * - ``sync_type``
        - ``uint8_t``
        - 数据端点的同步类型，取自端点 ``bmAttributes`` 的同步类型位，取值见 ``UAC_ENDP_ATTR_SYNC_TYPE_*``。
      * - ``interval``
        - ``uint8_t``
        - 数据端点的 ``bInterval``。
      * - ``lock_delay_units``
        - ``uint8_t``
        - 类特定端点描述符中的 ``bLockDelayUnits``。
      * - ``lock_delay``
        - ``uint16_t``
        - 类特定端点描述符中的 ``wLockDelay``。
      * - ``max_packet_size``
        - ``uint16_t``
        - 数据端点的最大包长，取自 ``wMaxPacketSize``。
      * - ``format_tag``
        - ``uint16_t``
        - 音频格式标签，PCM 为 ``UAC_FORMAT_TAG_TYPE_I_PCM`` （``0x0001``）。
      * - ``freq_ctrl``
        - ``bool``
        - 数据端点是否支持采样率控制。
      * - ``pitch_ctrl``
        - ``bool``
        - 数据端点是否支持音高控制。
      * - ``max_packets_only``
        - ``bool``
        - 数据端点是否只接受最大包长的数据包。
      * - ``min_sample_freq``
        - ``uint32_t``
        - 最小采样率，仅 ``sample_freq_type`` 为 0 时有效。
      * - ``max_sample_freq``
        - ``uint32_t``
        - 最大采样率，仅 ``sample_freq_type`` 为 0 时有效。
      * - ``sample_freq``
        - ``uint32_t[UACH_MAX_SAMPLE_FREQ]``
        - 离散采样率列表，仅 ``sample_freq_type`` 大于 0 时有效。

.. c:type:: uach_stream_ctrl_cb

   流控制完成回调函数类型，切换备用设置或设置采样率完成后调用，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示请求成功完成。

.. c:type:: uach_stream_xfer_cb

   流数据包传输完成回调函数类型，仅在传输成功时调用，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``buf``
        - ``void *``
        - 本次传输使用的缓冲区。
      * - ``len``
        - ``size_t``
        - 本次传输的字节数。

.. c:function:: void uach_drv_task(void)

   UAC 类驱动任务处理函数，处理音频流接口的初始切换、备用设置切换和采样率设置。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool uach_drv_open(usbh_handle_t *h)

   向主机注册 UAC 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: bool uach_drv_close(usbh_handle_t *h)

   注销 UAC 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

.. c:function:: size_t uach_get_count(void)

   获取已完成枚举的 UAC 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 UAC 实例数量。
      * - ``0``
        - 未连接设备。

.. c:function:: uach_handle_t *uach_get_handle(size_t index)

   按索引获取 UAC 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``uach_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: size_t uach_get_stream_count(uach_handle_t *uac)

   获取 UAC 实例中可用音频流接口的数量。缺少受支持格式的音频流接口已被驱动在绑定阶段跳过，不计入其中。数量受 ``UACH_MAX_STREAM_ITF_COUNT`` 限制。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uac``
        - ``uach_handle_t *``
        - UAC 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - 数量
        - 可用的音频流接口数量。
      * - ``0``
        - 句柄为空或实例尚未完成枚举。

.. c:function:: uach_stream_handle_t *uach_get_stream_handle(uach_handle_t *uac, size_t index)

   按索引获取音频流接口句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uac``
        - ``uach_handle_t *``
        - UAC 实例句柄。
      * - ``index``
        - ``size_t``
        - 音频流接口索引，从 0 开始，应小于 ``uach_get_stream_count()`` 的返回值。

   .. list-table::

      * - 返回值
        - 说明
      * - 句柄
        - 索引有效时返回对应的 ``uach_stream_handle_t *``。
      * - ``NULL``
        - 句柄为空、实例尚未完成枚举或索引无效。

.. c:function:: bool uach_stream_get_info(uach_stream_handle_t *stream, uach_stream_info_t *info)

   获取音频流接口的当前信息，包括当前生效的备用设置和采样率。驱动先清空 ``info`` 再填充；应用可通过 ``cur_alt`` 是否为 0 判断流是否已打开。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``info``
        - ``uach_stream_info_t *``
        - 用于接收音频流信息的结构体。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 获取成功。
      * - ``false``
        - 参数为空。

.. c:function:: bool uach_stream_get_alt_info(uach_stream_handle_t *stream, size_t index, uach_stream_alt_info_t *info)

   获取音频流接口某个非零备用设置的详细信息。``index`` 的有效范围为 ``[0, uach_stream_info_t.alt_count)``，信息由驱动从设备描述符解析得到，切换备用设置后保持不变。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``index``
        - ``size_t``
        - 备用设置索引，从 0 开始。
      * - ``info``
        - ``uach_stream_alt_info_t *``
        - 用于接收备用设置信息的结构体。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 获取成功。
      * - ``false``
        - 参数为空或索引超出 ``alt_count``。

.. c:function:: bool uach_stream_set_alt_setting(uach_stream_handle_t *stream, uint8_t alt_setting, uach_stream_ctrl_cb cb)

   请求切换音频流接口的备用设置。``alt_setting`` 为 0 时关闭流，为非零时切换到对应备用设置并在切换成功后打开数据端点。该函数仅提交请求，实际的 ``SET_INTERFACE`` 请求由 ``uach_drv_task()`` 异步发送，完成后调用 ``cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``alt_setting``
        - ``uint8_t``
        - 目标备用设置，取值为 0 或 ``uach_stream_alt_info_t.alt_setting``。
      * - ``cb``
        - ``uach_stream_ctrl_cb``
        - 完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求已提交。
      * - ``false``
        - 句柄为空、备用设置无效或同一流已有控制请求在处理。

   若非零备用设置切换成功但数据端点打开失败，驱动会自动将接口回滚到备用设置 0，并以 ``rst = false`` 调用 ``cb``。切换成功后，若格式描述符只声明一个离散采样率，``uach_stream_info_t.cur_sample_freq`` 会被设为该采样率；否则在调用 ``uach_stream_set_sample_rate()`` 成功前保持为 0。

.. c:function:: bool uach_stream_set_sample_rate(uach_stream_handle_t *stream, uint32_t sample_rate, uach_stream_ctrl_cb cb)

   请求设置当前备用设置下的采样率。仅当数据端点在类特定端点描述符中声明支持采样率控制（``uach_stream_alt_info_t.freq_ctrl`` 为 ``true``）时可用，且 ``sample_rate`` 必须落在格式描述符声明的连续范围内或等于某个离散采样率。该函数仅提交请求，实际的类特定 ``SET_CUR`` 请求由 ``uach_drv_task()`` 异步发送，完成后调用 ``cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``sample_rate``
        - ``uint32_t``
        - 目标采样率，单位 Hz。
      * - ``cb``
        - ``uach_stream_ctrl_cb``
        - 完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求已提交。
      * - ``false``
        - 句柄为空、流未处于非零备用设置、端点不支持采样率控制、采样率不受支持或同一流已有控制请求在处理。

.. c:function:: bool uach_stream_capture(uach_stream_handle_t *stream, void *buf, size_t size, uach_stream_xfer_cb cb)

   在当前备用设置的采集流上发起一次等时数据包读取，接收设备发往主机的音频数据。该函数仅提交请求，接收完成后调用 ``cb``；传输失败时不会调用回调。传输不设置超时。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区。
      * - ``size``
        - ``size_t``
        - 缓冲区大小，不能小于数据端点的最大包长（``uach_stream_alt_info_t.max_packet_size``）。
      * - ``cb``
        - ``uach_stream_xfer_cb``
        - 传输完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求已提交。
      * - ``false``
        - 参数非法、流未打开（备用设置为 0）、流方向不是采集、同一流有控制请求在处理或端点忙。

   应用可在 ``cb`` 中再次调用本接口实现连续采集。

.. c:function:: bool uach_stream_playback(uach_stream_handle_t *stream, const void *buf, size_t size, uach_stream_xfer_cb cb)

   在当前备用设置的播放流上发起一次等时数据包写入，向设备发送主机发来的音频数据。该函数仅提交请求，发送完成后调用 ``cb``；传输失败时不会调用回调。传输不设置超时。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uach_stream_handle_t *``
        - 音频流接口句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区。
      * - ``size``
        - ``size_t``
        - 待发送的字节数，不能为 0 且不能超过数据端点的最大包长（``uach_stream_alt_info_t.max_packet_size``）。
      * - ``cb``
        - ``uach_stream_xfer_cb``
        - 传输完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求已提交。
      * - ``false``
        - 参数非法、流未打开（备用设置为 0）、流方向不是播放、同一流有控制请求在处理或端点忙。

UVC类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

UVC 主机类驱动实现 USB 视频类设备的主机端，完成视频控制接口和视频流接口的枚举与解析，并提供视频流的异步打开、关闭和数据采集。典型使用流程如下：

1. 调用 ``uvch_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``uvch_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``uvch_get_count()`` / ``uvch_get_handle()`` 获取已枚举的 UVC 实例；
4. 通过 ``uvch_get_stream_count()`` / ``uvch_get_stream_handle()`` 遍历视频流接口，调用 ``uvch_stream_get_info()`` 查询流的当前状态，调用 ``uvch_stream_get_alt_info()`` 遍历各备用设置的端点信息；
5. 调用 ``uvch_stream_set_alt_setting()`` 切换到选中的备用设置；
6. 流就绪后调用 ``uvch_stream_capture()`` 按包采集视频数据；关闭流时将备用设置切换回 0。

驱动按接口类 ``USB_CLASS_VIDEO`` 和子类 ``UVC_SUBCLASS_VIDEO_CONTROL`` 匹配设备，支持全速和高速设备（不支持低速），仅支持 UVC 1.5（``bcdUVC`` 为 ``0x0150``）。绑定设备时驱动解析并校验 VideoControl 拓扑与各视频流接口的描述符：VideoControl 接口必须提供 VC 头描述符，且其中列出的每个视频流接口必须提供无端点的备用设置 0；非零备用设置必须包含一个数据端点，该端点必须为 IN 的等时或批量端点，地址与 VS 输入头描述符的 ``bEndpointAddress`` 一致；VS 输入头描述符的 ``bTerminalLink`` 必须引用 USB Streaming 输出端子；流接口需至少包含一个不受压缩或 MJPEG 格式描述符。未提供可用格式的流接口会被跳过，没有任何可用流接口时放弃绑定。

驱动支持的 VideoControl 拓扑为：输出端子沿 ``bSourceID`` 递归追溯，中间可经过选择单元、处理单元、扩展单元和编码单元。递归的终点必须是相机输入端子描述符（``uvc_desc_vc_camera_terminal_t``，长度为 18 字节），驱动不校验其 ``wTerminalType``。拓扑校验失败时放弃绑定。

绑定完成后，驱动在任务中依次将各视频流接口切换到备用设置 0，此后实例才可通过 ``uvch_get_count()`` / ``uvch_get_handle()`` 获取；枚举控制传输失败时自动解除绑定。

.. note::

   切换备用设置为异步操作：接口调用仅提交请求，由 ``uvch_drv_task()`` 推进，完成时在主机任务上下文中调用回调。同一视频流同一时间只允许一个控制请求，请求处理期间再次调用 ``uvch_stream_set_alt_setting()`` 或 ``uvch_stream_capture()`` 会返回 ``false``。

.. c:type:: uvch_handle_t

   UVC 主机实例句柄，类型不透明。由类驱动在设备枚举完成后创建，应用通过 ``uvch_get_handle()`` 获取。

.. c:type:: uvch_stream_handle_t

   视频流接口句柄，类型不透明。由类驱动在绑定设备时创建，应用通过 ``uvch_get_stream_handle()`` 获取；对应 UVC 实例解除绑定后该句柄失效。

.. c:struct:: uvch_stream_info_t

   视频流接口的当前信息，由 ``uvch_stream_get_info()`` 填充。

   .. list-table::

      * - 成员
        - 类型
        - 说明
      * - ``itf_num``
        - ``uint8_t``
        - 视频流接口号。
      * - ``terminal_link``
        - ``uint8_t``
        - 流关联的 USB Streaming 输出端子 ID。
      * - ``alt_count``
        - ``uint8_t``
        - 可用的非零备用设置数量，受 ``UVCH_MAX_STREAM_ALT_SETTING_COUNT`` 限制，也是 ``uvch_stream_get_alt_info()`` 的索引上限。
      * - ``cur_alt``
        - ``uint8_t``
        - 当前生效的备用设置；为 0 表示流处于空闲（零带宽）状态。

.. c:struct:: uvch_stream_alt_info_t

   视频流接口某个非零备用设置的详细信息，由 ``uvch_stream_get_alt_info()`` 填充。

   .. list-table::

      * - 成员
        - 类型
        - 说明
      * - ``alt_setting``
        - ``uint8_t``
        - 该备用设置的 ``bAlternateSetting``，用于调用 ``uvch_stream_set_alt_setting()``。
      * - ``endp_addr``
        - ``uint8_t``
        - 视频数据端点的地址。
      * - ``endp_type``
        - ``uint8_t``
        - 数据端点的传输类型，取值为 ``USB_ENDP_TYPE_ISOC`` 或 ``USB_ENDP_TYPE_BULK``。
      * - ``interval``
        - ``uint8_t``
        - 数据端点的 ``bInterval``。
      * - ``max_packet_size``
        - ``uint16_t``
        - 数据端点的最大包长，取自 ``wMaxPacketSize``。

.. c:type:: uvch_stream_ctrl_cb

   流控制完成回调函数类型，切换备用设置完成后调用，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uvch_stream_handle_t *``
        - 视频流接口句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示请求成功完成。

.. c:type:: uvch_stream_xfer_cb

   流数据包传输完成回调函数类型，仅在传输成功时调用，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uvch_stream_handle_t *``
        - 视频流接口句柄。
      * - ``buf``
        - ``void *``
        - 本次传输使用的缓冲区。
      * - ``len``
        - ``size_t``
        - 本次传输的字节数。

.. c:function:: void uvch_drv_task(void)

   UVC 类驱动任务处理函数，处理视频流接口的初始切换和备用设置切换。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool uvch_drv_open(usbh_handle_t *h)

   向主机注册 UVC 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: bool uvch_drv_close(usbh_handle_t *h)

   注销 UVC 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

.. c:function:: size_t uvch_get_count(void)

   获取已完成枚举的 UVC 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 数量
        - 已完成枚举的 UVC 实例数量。
      * - ``0``
        - 未连接设备。

.. c:function:: uvch_handle_t *uvch_get_handle(size_t index)

   按索引获取 UVC 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``uvch_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: size_t uvch_get_stream_count(uvch_handle_t *uvc)

   获取 UVC 实例中可用的视频流接口数量。缺少受支持格式的视频流接口已被驱动在绑定阶段跳过，不计入其中。数量受 ``UVCH_MAX_STREAM_ITF_COUNT`` 限制。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvc``
        - ``uvch_handle_t *``
        - UVC 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - 数量
        - 可用的视频流接口数量。
      * - ``0``
        - 句柄为空或实例尚未完成枚举。

.. c:function:: uvch_stream_handle_t *uvch_get_stream_handle(uvch_handle_t *uvc, size_t index)

   按索引获取视频流接口句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``uvc``
        - ``uvch_handle_t *``
        - UVC 实例句柄。
      * - ``index``
        - ``size_t``
        - 视频流接口索引，从 0 开始，应小于 ``uvch_get_stream_count()`` 的返回值。

   .. list-table::

      * - 返回值
        - 说明
      * - 句柄
        - 索引有效时返回对应的 ``uvch_stream_handle_t *``。
      * - ``NULL``
        - 句柄为空、实例尚未完成枚举或索引无效。

.. c:function:: bool uvch_stream_get_info(uvch_stream_handle_t *stream, uvch_stream_info_t *info)

   获取视频流接口的当前信息，包括当前生效的备用设置。驱动先清空 ``info`` 再填充；应用可通过 ``cur_alt`` 是否为 0 判断流是否已打开。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uvch_stream_handle_t *``
        - 视频流接口句柄。
      * - ``info``
        - ``uvch_stream_info_t *``
        - 用于接收视频流信息的结构体。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 获取成功。
      * - ``false``
        - 参数为空。

.. c:function:: bool uvch_stream_get_alt_info(uvch_stream_handle_t *stream, size_t index, uvch_stream_alt_info_t *info)

   获取视频流接口某个非零备用设置的详细信息。``index`` 的有效范围为 ``[0, uvch_stream_info_t.alt_count)``，信息由驱动从设备描述符解析得到，切换备用设置后保持不变。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uvch_stream_handle_t *``
        - 视频流接口句柄。
      * - ``index``
        - ``size_t``
        - 备用设置索引，从 0 开始。
      * - ``info``
        - ``uvch_stream_alt_info_t *``
        - 用于接收备用设置信息的结构体。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 获取成功。
      * - ``false``
        - 参数为空或索引超出 ``alt_count``。

.. c:function:: bool uvch_stream_set_alt_setting(uvch_stream_handle_t *stream, uint8_t alt_setting, uvch_stream_ctrl_cb cb)

   请求切换视频流接口的备用设置。``alt_setting`` 为 0 时关闭流，为非零时切换到对应备用设置并在切换成功后打开数据端点。该函数仅提交请求，实际的 ``SET_INTERFACE`` 请求由 ``uvch_drv_task()`` 异步发送，完成后调用 ``cb``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uvch_stream_handle_t *``
        - 视频流接口句柄。
      * - ``alt_setting``
        - ``uint8_t``
        - 目标备用设置，取值为 0 或 ``uvch_stream_alt_info_t.alt_setting``。
      * - ``cb``
        - ``uvch_stream_ctrl_cb``
        - 完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求已提交。
      * - ``false``
        - 句柄为空、备用设置无效或同一流已有控制请求在处理。

   若非零备用设置切换成功但数据端点打开失败，驱动会自动将接口回滚到备用设置 0，并以 ``rst = false`` 调用 ``cb``。切换失败时不会改变当前端点。

.. c:function:: bool uvch_stream_capture(uvch_stream_handle_t *stream, void *buf, size_t size, uvch_stream_xfer_cb cb)

   在当前备用设置的视频流上发起一次数据包读取，接收设备发往主机的视频数据。该函数仅提交请求，接收完成后调用 ``cb``；传输失败时不会调用回调。传输不设置超时。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``stream``
        - ``uvch_stream_handle_t *``
        - 视频流接口句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区，在操作完成前必须保持有效。
      * - ``size``
        - ``size_t``
        - 缓冲区大小。对于等时端点，不能小于数据端点的最大包长（``uvch_stream_alt_info_t.max_packet_size``）。
      * - ``cb``
        - ``uvch_stream_xfer_cb``
        - 传输完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求已提交。
      * - ``false``
        - 参数非法、流未打开（备用设置为 0）、同一流有控制请求在处理、缓冲区小于等时端点最大包长或端点忙。

   应用可在 ``cb`` 中再次调用本接口实现连续采集。驱动当前只提供采集接口，用于接收摄像头等视频源发往主机的数据，不提供向设备发送视频数据的接口。

   应用可在 ``cb`` 中再次调用本接口实现连续播放。

MSC类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

MSC 主机类驱动实现 USB 大容量存储设备的主机端，按 Bulk-Only 传输执行 SCSI 命令，识别逻辑单元并提供扇区读写。典型使用流程如下：

1. 调用 ``msch_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``msch_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``msch_get_count()`` / ``msch_get_handle()`` 获取已枚举的 MSC 实例，通过 ``msch_get_lun_count()`` 获取逻辑单元数量；
4. 使用 ``msch_lun_is_ready()`` 判断逻辑单元是否就绪，并通过 ``msch_get_sector_size()`` / ``msch_get_sector_count()`` 获取容量信息；
5. 调用 ``msch_read()`` / ``msch_write()`` 按扇区异步读写。

驱动按接口类 ``USB_CLASS_MSC``、子类 ``MSC_SUBCLASS_SCSI`` 和协议 ``MSC_PROTOCOL_BULK_ONLY`` 匹配设备，仅支持全速和高速设备，要求备用设置 0 的接口包含一个批量 IN 端点和一个批量 OUT 端点。绑定后驱动发送 ``GET_MAX_LUN`` 获取逻辑单元数量（上限受 ``MSCH_LUN_MAX_COUNT`` 限制，默认 4），请求失败时解除绑定；随后在任务中依次对每个逻辑单元执行 ``INQUIRY``、``TEST UNIT READY`` 和 ``READ CAPACITY(10)``，仅接受直接访问、CD/DVD、光存储和简化直接访问类型。逻辑单元在三条命令全部成功后才算就绪；``TEST UNIT READY`` 报告未就绪时，驱动通过 ``REQUEST SENSE`` 判断原因：介质不存在则跳过该逻辑单元，否则最多重试 50 次，其中 ``NOT READY`` 每隔 100 ms 重试，``UNIT ATTENTION`` 立即重试。

已就绪的逻辑单元在任务中约每秒重新执行一次 ``TEST UNIT READY``；介质变化导致该命令失败时，逻辑单元重新变为未就绪状态，并由驱动重新检查其就绪状态。

.. note::

   读写请求为异步操作：``msch_read()`` / ``msch_write()`` 仅提交请求，由 ``msch_drv_task()`` 执行，完成时在主机任务上下文中调用回调。同一实例同一时间只能处理一个读写请求；实例正在识别逻辑单元、执行周期就绪检查或处理其他传输时，再次提交会返回 ``false``。

.. c:type:: msch_xfer_cb

   读写完成回调函数类型。回调由 ``msch_drv_task()`` 在主机任务上下文中调用。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示传输成功。
      * - ``buf``
        - ``void *``
        - 传给 ``msch_read()`` / ``msch_write()`` 的数据缓冲区。
      * - ``count``
        - ``uint32_t``
        - 请求读写的扇区数量。

.. c:function:: void msch_drv_task(void)

   MSC 类驱动任务处理函数，处理逻辑单元识别、周期就绪检查和读写传输。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool msch_drv_open(usbh_handle_t *h)

   向主机注册 MSC 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 注册失败。

.. c:function:: bool msch_drv_close(usbh_handle_t *h)

   注销 MSC 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 注销失败。

.. c:function:: size_t msch_get_count(void)

   获取已完成枚举的 MSC 实例数量。实例在 ``GET_MAX_LUN`` 请求成功并打开端点后计入，逻辑单元的就绪状态需通过 ``msch_lun_is_ready()`` 查询。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 MSC 实例数量。
      * - ``0``
        - 未连接设备。

.. c:function:: msch_handle_t *msch_get_handle(size_t index)

   按索引获取 MSC 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``msch_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: uint8_t msch_get_lun_count(msch_handle_t *msc)

   获取 MSC 实例的逻辑单元数量。数量由 ``GET_MAX_LUN`` 决定，不超过 ``MSCH_LUN_MAX_COUNT``。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - 逻辑单元数量
        - 实例支持的逻辑单元数量。
      * - ``0``
        - 句柄为空或实例尚未完成枚举。

.. c:function:: bool msch_lun_is_ready(msch_handle_t *msc, uint8_t lun)

   查询逻辑单元是否就绪。``INQUIRY``、``TEST UNIT READY`` 和 ``READ CAPACITY(10)`` 全部成功，且未检测到介质变化时，逻辑单元才处于就绪状态。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 逻辑单元已就绪，可进行扇区读写。
      * - ``false``
        - 句柄为空、实例尚未完成枚举、逻辑单元号无效或逻辑单元未就绪。

.. c:function:: uint32_t msch_get_sector_size(msch_handle_t *msc, uint8_t lun)

   获取逻辑单元的扇区大小。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。

   .. list-table::

      * - 返回值
        - 说明
      * - 扇区大小
        - 单位字节。
      * - ``0``
        - 参数非法或逻辑单元未就绪。

.. c:function:: uint32_t msch_get_sector_count(msch_handle_t *msc, uint8_t lun)

   获取逻辑单元的扇区数量。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。

   .. list-table::

      * - 返回值
        - 说明
      * - 扇区数量
        - 逻辑单元可寻址的扇区总数。
      * - ``0``
        - 参数非法或逻辑单元未就绪。

.. c:function:: const char *msch_get_vendor_id(msch_handle_t *msc, uint8_t lun)

   获取逻辑单元的 SCSI 厂商识别字符串。该字符串由 ``INQUIRY`` 响应解析得到，以 ``'\0'`` 结尾；逻辑单元尚未完成 ``INQUIRY`` 时为空字符串。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。

   .. list-table::

      * - 返回值
        - 说明
      * - 字符串指针
        - 厂商识别字符串。
      * - ``NULL``
        - 参数非法。

.. c:function:: const char *msch_get_product_id(msch_handle_t *msc, uint8_t lun)

   获取逻辑单元的 SCSI 产品识别字符串。该字符串由 ``INQUIRY`` 响应解析得到，以 ``'\0'`` 结尾；逻辑单元尚未完成 ``INQUIRY`` 时为空字符串。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。

   .. list-table::

      * - 返回值
        - 说明
      * - 字符串指针
        - 产品识别字符串。
      * - ``NULL``
        - 参数非法。

.. c:function:: bool msch_read(msch_handle_t *msc, uint8_t lun, uint32_t sector, uint32_t count, void *buf, msch_xfer_cb cb)

   从逻辑单元发起一次异步扇区读取。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。
      * - ``sector``
        - ``uint32_t``
        - 起始扇区地址（LBA）。
      * - ``count``
        - ``uint32_t``
        - 待读取的扇区数量，范围为 1 到 65535。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区，需 4 字节对齐，长度至少为 ``count`` 与扇区大小的乘积。
      * - ``cb``
        - ``msch_xfer_cb``
        - 读取完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 参数非法、逻辑单元未就绪、读写范围超出容量或实例忙。

   传输成功或 SCSI 命令失败时，驱动在完成处理中调用 ``cb``，``rst`` 指示结果；设备断开或实例被解除绑定时，``cb`` 可能不会被调用。

.. c:function:: bool msch_write(msch_handle_t *msc, uint8_t lun, uint32_t sector, uint32_t count, const void *buf, msch_xfer_cb cb)

   向逻辑单元发起一次异步扇区写入。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``msc``
        - ``msch_handle_t *``
        - MSC 实例句柄。
      * - ``lun``
        - ``uint8_t``
        - 逻辑单元号。
      * - ``sector``
        - ``uint32_t``
        - 起始扇区地址（LBA）。
      * - ``count``
        - ``uint32_t``
        - 待写入的扇区数量，范围为 1 到 65535。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区，需 4 字节对齐，长度至少为 ``count`` 与扇区大小的乘积。
      * - ``cb``
        - ``msch_xfer_cb``
        - 写入完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 参数非法、逻辑单元未就绪、读写范围超出容量或实例忙。

   传输成功或 SCSI 命令失败时，驱动在完成处理中调用 ``cb``，``rst`` 指示结果；设备断开或实例被解除绑定时，``cb`` 可能不会被调用。

DFU类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

DFU 主机类驱动实现 DFU 设备的主机端，完成 DFU 接口枚举、状态轮询以及固件下载、上传和 Manifest 流程。典型使用流程如下：

1. 调用 ``dfuh_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``dfuh_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``dfuh_get_count()`` / ``dfuh_get_handle()`` 获取已完成枚举的 DFU 实例；
4. 通过 ``dfuh_is_dfu_mode()`` 区分 Runtime 与 DFU 模式：Runtime 接口需先调用 ``dfuh_detach()``，使设备重新枚举为 DFU 模式；
5. 在 DFU 模式下调用 ``dfuh_write()`` 下载固件、``dfuh_read()`` 回读校验，最后调用 ``dfuh_manifest()`` 完成升级。

驱动按接口类 ``USB_CLASS_APPLICATION_SPECIFIC`` 和子类 ``DFU_SUBCLASS`` 匹配设备，要求备用设置 0 的接口协议为 ``DFU_PROTOCOL_RUNTIME`` 或 ``DFU_PROTOCOL_DFU``，并在同一配置描述符中包含长度正确的 ``dfu_desc_functional_t`` 功能描述符；``bcdDFUVersion`` 高于 0x0110 时不支持。绑定后驱动在任务中输出接口信息并完成枚举，实例可管理的数量由 ``DFUH_HANDLE_POOL_SIZE`` 决定。

驱动在任务中按 ``bwPollTimeout`` 轮询 ``GETSTATUS``，并在执行下载、上传、Manifest 或分离操作前确认设备状态；``status`` 非 ``DFU_STATUS_OK`` 时先发送 ``CLRSTATUS`` 清除错误，若状态仍为 ``DFU_STATE_DFU_ERROR`` 再发送 ``ABORT``。DFU 模式下控制传输失败时，驱动解除该接口的绑定（设备通常已复位或重新枚举）。

.. note::

   下载、上传、Manifest 和分离均为异步操作：提交接口仅记录请求，由 ``dfuh_drv_task()`` 执行，完成时在主机任务上下文中调用回调。同一实例同一时间只能处理一个操作，实例忙或尚未完成状态同步时再次提交会返回 ``false``。每次 ``dfuh_write()`` / ``dfuh_read()`` 只传输一个块，长度超过功能描述符 ``wTransferSize`` 的部分不会发送，应用需按块循环调用。

.. c:type:: dfuh_detach_cb

   分离完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示 ``DETACH`` 请求成功；为 ``false`` 表示设备不处于 ``DFU_STATE_APP_IDLE`` 或请求失败。

.. c:type:: dfuh_manifest_cb

   Manifest 完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示设备已完成固件处理。

.. c:type:: dfuh_write_cb

   下载完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示设备报告 ``DFU_STATUS_OK``。
      * - ``len``
        - ``uint16_t``
        - 本次实际下载的字节数。

.. c:type:: dfuh_read_cb

   上传完成回调函数类型。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示本次读取成功。
      * - ``len``
        - ``uint16_t``
        - 本次实际读取的字节数。

.. c:function:: void dfuh_drv_task(void)

   DFU 类驱动任务处理函数，处理实例枚举、状态轮询和下载 / 上传 / Manifest / 分离操作。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool dfuh_drv_open(usbh_handle_t *h)

   向主机注册 DFU 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool dfuh_drv_close(usbh_handle_t *h)

   注销 DFU 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 参数非法或注销失败。

.. c:function:: size_t dfuh_get_count(void)

   获取已完成接口枚举的 DFU 实例数量，包括 Runtime 与 DFU 两种接口。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 DFU 实例数量。
      * - ``0``
        - 未连接 DFU 设备。

.. c:function:: dfuh_handle_t *dfuh_get_handle(size_t index)

   按索引获取已完成枚举的 DFU 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``dfuh_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: bool dfuh_is_dfu_mode(dfuh_handle_t *dfu)

   查询实例当前接口的工作模式。该函数根据接口协议判断，不反映 DFU 状态机的具体状态。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 接口协议为 ``DFU_PROTOCOL_DFU``。
      * - ``false``
        - 接口协议为 ``DFU_PROTOCOL_RUNTIME``，或句柄为空。

.. c:function:: uint16_t dfuh_get_sector_size(dfuh_handle_t *dfu)

   获取实例的传输块大小，即功能描述符中的 ``wTransferSize``。``dfuh_write()`` / ``dfuh_read()`` 单次传输的数据长度不会超过该值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - 传输块大小
        - 单位字节。
      * - ``0``
        - 句柄为空。

.. c:function:: bool dfuh_detach(dfuh_handle_t *dfu, dfuh_detach_cb cb)

   请求 Runtime 接口进入 DFU 模式。驱动在设备处于 ``DFU_STATE_APP_IDLE`` 时发送 ``DETACH`` 请求，否则直接以 ``rst`` 为 ``false`` 调用回调。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``cb``
        - ``dfuh_detach_cb``
        - 分离完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、实例忙、状态尚未同步，或接口已处于 DFU 模式。

   该接口仅适用于 Runtime 接口。设备收到 ``DETACH`` 后通常复位并重新枚举，原实例会被解除绑定；升级流程应在 ``dfuh_get_count()`` 变化后重新获取句柄。

.. c:function:: bool dfuh_write(dfuh_handle_t *dfu, uint16_t sector, void *buf, uint16_t len, dfuh_write_cb cb)

   向 DFU 设备发起一次异步块下载（``DNLOAD``）。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``sector``
        - ``uint16_t``
        - 块号（扇区号），作为请求的 ``wValue``。
      * - ``buf``
        - ``void *``
        - 待发送数据的缓冲区，在操作完成前必须保持有效。
      * - ``len``
        - ``uint16_t``
        - 待发送的字节数；实际发送长度为 ``len`` 与 ``wTransferSize`` 中的较小值。
      * - ``cb``
        - ``dfuh_write_cb``
        - 下载完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、实例忙、状态尚未同步、接口处于 Runtime 模式、功能描述符未声明 ``DFU_ATTRIBUTES_DOWNLOAD``，或 ``len`` 非 0 时 ``buf`` 为空。

   下载数据完成传输后，驱动在后续 ``GETSTATUS`` 中等待设备进入 ``DFU_STATE_DFU_DNLOAD_IDLE``，再调用 ``cb``；若设备报告错误，则以 ``rst`` 为 ``false`` 调用。DFU 模式下控制传输失败时实例会被解除绑定，``cb`` 可能不会被调用。

.. c:function:: bool dfuh_read(dfuh_handle_t *dfu, uint16_t sector, void *buf, uint16_t len, dfuh_read_cb cb)

   向 DFU 设备发起一次异步块上传（``UPLOAD``）。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``sector``
        - ``uint16_t``
        - 块号（扇区号），作为请求的 ``wValue``。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区，长度至少为实际传输长度（不超过 ``wTransferSize``），在操作完成前必须保持有效。
      * - ``len``
        - ``uint16_t``
        - 期望读取的最大字节数；实际请求长度为 ``len`` 与 ``wTransferSize`` 中的较小值。
      * - ``cb``
        - ``dfuh_read_cb``
        - 上传完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、实例忙、状态尚未同步、接口处于 Runtime 模式、功能描述符未声明 ``DFU_ATTRIBUTES_UPLOAD``，或 ``len`` 非 0 时 ``buf`` 为空。

   上传完成后驱动调用 ``cb``，``len`` 为实际读取的字节数。DFU 模式下控制传输失败时实例会被解除绑定，``cb`` 可能不会被调用。

.. c:function:: bool dfuh_manifest(dfuh_handle_t *dfu, dfuh_manifest_cb cb)

   向 DFU 设备发起一次异步 Manifest，即发送 ``wLength`` 为 0 的 ``DNLOAD`` 请求，通知设备的固件下载已完成。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``dfu``
        - ``dfuh_handle_t *``
        - DFU 实例句柄。
      * - ``cb``
        - ``dfuh_manifest_cb``
        - Manifest 完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄为空、实例忙、状态尚未同步、接口处于 Runtime 模式，或功能描述符未声明 ``DFU_ATTRIBUTES_DOWNLOAD``。

   设备处理完成后，驱动在 ``GETSTATUS`` 中等待状态变为 ``DFU_STATE_DFU_MANIFEST_WAIT_RESET`` 或 ``DFU_STATE_DFU_IDLE``，再调用 ``cb``。成功完成 Manifest 后设备可能复位，实例随后被解除绑定。

RNDIS类驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

RNDIS 主机类驱动实现远程 NDIS（Remote NDIS）设备的主机端，完成接口绑定、RNDIS 初始化、OID 查询与配置以及以太网帧的异步收发。数据端点直接收发完整的 RNDIS 数据包，驱动不构造或解析数据包头，应用使用 ``rndis_oob_build()`` 构造发送数据包、使用 ``rndis_oob_parse()`` 解析接收数据包。典型使用流程如下：

1. 调用 ``rndish_drv_open()`` 注册类驱动；
2. 在主循环中调用 ``rndish_drv_task()`` 和 ``usbh_drv_task()``；
3. 通过 ``rndish_get_count()`` / ``rndish_get_handle()`` 获取已完成枚举的 RNDIS 实例；
4. 通过 ``rndish_register_connect_change_cb()`` 注册连接状态变化回调，并通过 ``rndish_get_mac_addr()``、``rndish_is_connected()``、``rndish_get_speed()`` 等查询设备信息；
5. 实例已连接时调用 ``rndish_read()`` / ``rndish_write()`` 异步收发以太网帧。

驱动按接口类 ``USB_CLASS_WIRELESS_CONTROLLER``、子类 ``RNDIS_SUBCLASS`` 和协议 ``RNDIS_PROTOCOL`` 匹配设备，支持全速和高速设备（不支持低速），可管理的实例数量由 ``RNDISH_HANDLE_POOL_SIZE`` 决定。绑定设备时驱动解析配置描述符：控制接口需为备用设置 0 并提供一个中断 IN 通知端点；数据接口类需为 ``USB_CLASS_CDC_DATA``、备用设置 0 并提供一个批量 IN 端点和一个批量 OUT 端点；同时要求存在头描述符、联合描述符（``bControlInterface`` 指向控制接口）和呼叫管理描述符（``bDataInterface`` 指向数据接口且与联合描述符从属接口一致）。任一条件不满足或实例池已满时放弃绑定。

绑定完成后，驱动在 ``rndish_drv_task()`` 中打开通知端点并依次执行枚举：发送 ``INITIALIZE_MSG``，校验设备返回的 ``INITIALIZE_CMPLT`` ；随后依次查询 ``OID_GEN_SUPPORTED_LIST``、``OID_GEN_MAXIMUM_FRAME_SIZE``、``OID_GEN_LINK_SPEED``、``OID_GEN_MEDIA_CONNECT_STATUS``、``OID_802_3_MAXIMUM_LIST_SIZE``、``OID_802_3_CURRENT_ADDRESS`` 和 ``OID_802_3_PERMANENT_ADDRESS``，设置包过滤器为 directed / multicast / all multicast / broadcast 及多播列表 ``33:33:00:00:00:01``，再查询 ``OID_GEN_MAXIMUM_TOTAL_SIZE``，最后打开批量 IN 和 OUT 数据端点。全部步骤成功后实例才计入 ``rndish_get_count()`` 并可通过 ``rndish_get_handle()`` 获取；任一步失败或控制传输超时（单次 100 ms）时，驱动在任务中解除绑定并关闭端点。

枚举完成后，驱动持续读取通知端点：收到 ``RESPONSE_AVAILABLE`` 后通过 ``GET_ENCAPSULATED_RESPONSE`` 读取设备通知，其中 ``INDICATE_STATUS_MSG`` 会更新连接状态并触发连接状态变化回调。无待处理通知且控制传输空闲时，驱动每 1000 ms 发送一次 ``KEEPALIVE_MSG``。

.. c:type:: rndish_handle_t

   RNDIS 主机实例句柄，类型不透明。由类驱动在设备枚举完成后创建，应用通过 ``rndish_get_handle()`` 获取；实例解除绑定后该句柄失效。

.. c:type:: rndish_connect_change_cb

   连接状态变化回调函数类型，由 ``INDICATE_STATUS_MSG`` 通知触发，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。
      * - ``connected``
        - ``bool``
        - 为 ``true`` 表示通知状态为 ``RNDIS_STATUS_MEDIA_CONNECT``，否则为 ``false``。

.. c:type:: rndish_read_cb

   读取完成回调函数类型，仅在传输成功时调用，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。
      * - ``buf``
        - ``const void *``
        - 接收缓冲区起始处保存的完整 RNDIS 数据包，应用可使用 ``rndis_oob_parse()`` 提取以太网帧。
      * - ``len``
        - ``size_t``
        - RNDIS 数据包总长度，包含 RNDIS 数据包头。

.. c:type:: rndish_write_cb

   写入完成回调函数类型，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。
      * - ``buf``
        - ``const void *``
        - 发送缓冲区起始处保存的完整 RNDIS 数据包。
      * - ``len``
        - ``size_t``
        - RNDIS 数据包总长度，包含 RNDIS 数据包头。

.. c:function:: void rndish_drv_task(void)

   RNDIS 类驱动任务处理函数，处理实例枚举、通知读取、保持连接和收发调度。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool rndish_drv_open(usbh_handle_t *h)

   向主机注册 RNDIS 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool rndish_drv_close(usbh_handle_t *h)

   注销 RNDIS 类驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 参数非法或注销失败。

.. c:function:: size_t rndish_get_count(void)

   获取已完成枚举的 RNDIS 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 RNDIS 实例数量。
      * - ``0``
        - 未连接设备。

.. c:function:: rndish_handle_t *rndish_get_handle(size_t index)

   按索引获取 RNDIS 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``rndish_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: const uint8_t *rndish_get_mac_addr(rndish_handle_t *rndis)

   获取实例的当前 MAC 地址。该地址由设备在枚举阶段响应 ``OID_802_3_CURRENT_ADDRESS`` 得到。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - MAC 地址指针
        - 指向 6 字节 MAC 地址的指针，实例解除绑定前有效。
      * - ``NULL``
        - 句柄为空。

.. c:function:: bool rndish_is_connected(rndish_handle_t *rndis)

   查询实例的网络连接状态。初始状态来自枚举阶段的 ``OID_GEN_MEDIA_CONNECT_STATUS`` 查询，之后由 ``INDICATE_STATUS_MSG`` 通知更新。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 网络已连接。
      * - ``false``
        - 网络未连接或句柄为空。

.. c:function:: uint32_t rndish_get_speed(rndish_handle_t *rndis)

   获取实例的链路速率。该值由 ``OID_GEN_LINK_SPEED`` 查询结果（单位 100 bit/s）换算为 bit/s。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - 链路速率
        - 单位 bit/s。
      * - ``0``
        - 句柄为空或尚无可用的速率信息。

.. c:function:: uint32_t rndish_get_maximum_total_size(rndish_handle_t *rndis)

   获取设备报告的最大数据包总长度，即枚举阶段查询 ``OID_GEN_MAXIMUM_TOTAL_SIZE`` 的结果。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - 最大总长度
        - 单位字节，包含 RNDIS 数据包头。
      * - ``0``
        - 句柄为空。

.. c:function:: bool rndish_register_connect_change_cb(rndish_handle_t *rndis, rndish_connect_change_cb cb)

   注册连接状态变化回调。重复注册会替换原有回调。枚举阶段查询到的初始连接状态不会触发该回调，应用可通过 ``rndish_is_connected()`` 查询。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。
      * - ``cb``
        - ``rndish_connect_change_cb``
        - 回调函数；传入 ``NULL`` 等价于注销。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 句柄为空。

.. c:function:: bool rndish_read(rndish_handle_t *rndis, void *buf, size_t len, uint32_t timeout, rndish_read_cb cb)

   从 RNDIS 实例发起一次异步读取，接收设备发来的以太网帧。数据以完整 RNDIS 数据包形式读入 ``buf``，驱动不解析或校验数据包头，完成后回调中的 ``buf`` 为接收缓冲区首地址、``len`` 为收到的总长度，应用可使用 ``rndis_oob_parse()`` 提取以太网帧。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区，需容纳 RNDIS 数据包头与以太网帧，在操作完成前必须保持有效。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数（包含 RNDIS 数据包头），不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``rndish_read_cb``
        - 读取完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄或缓冲区为空、``len`` 为 0、实例未连接、IN 端点忙或被 stall。

   ``cb`` 在传输成功后由类驱动调用；传输失败时不会调用。

.. c:function:: bool rndish_write(rndish_handle_t *rndis, const void *buf, size_t len, uint32_t timeout, rndish_write_cb cb)

   向 RNDIS 实例发起一次异步写入，发送以太网帧。``buf`` 需包含已构造好的完整 RNDIS 数据包，驱动不填写 ``rndis_data_packet_t`` 数据包头，直接按 ``len`` 发送；应用可使用 ``rndis_oob_build()`` 在缓冲区起始处构造数据包头。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``rndis``
        - ``rndish_handle_t *``
        - RNDIS 实例句柄。
      * - ``buf``
        - ``const void *``
        - 待发送数据的缓冲区，起始处为 ``rndis_data_packet_t`` 数据包头，其后为以太网帧，由应用预先构造；缓冲区在操作完成前必须保持有效。
      * - ``len``
        - ``size_t``
        - RNDIS 数据包总长度，包含 RNDIS 数据包头，不能为 0；不应超过 ``rndish_get_maximum_total_size()`` 的返回值。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``rndish_write_cb``
        - 写入完成回调，可为 ``NULL``。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 句柄或缓冲区为空、``len`` 为 0、实例未连接、OUT 端点忙或被 stall。

   ``cb`` 在发送成功后由类驱动调用。若数据包总长度恰为 OUT 端点最大包长的整数倍，驱动会自动追加零长度包，并在零长度包发送完成后调用回调，回调中的 ``len`` 仍为数据包总长度；传输失败或设备断开时可能不会调用回调。

CH372厂商驱动
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CH372 主机厂商驱动实现 CH372 厂商自定义设备的主机端，完成接口绑定、端点打开和异步收发。驱动按 VID ``CH372_VID``（``0x1A86``）、PID ``CH372_PID``（``0x5537``）和接口类 ``USB_CLASS_VENDOR_SPECIFIC`` 匹配设备，不检查接口子类与协议；可管理的实例数量由 ``CH372H_HANDLE_POOL_SIZE`` 决定，默认 1。相关常量定义于 ``include/vendor/wch/ch372/ch372.h``。典型使用流程如下：

1. 调用 ``ch372h_drv_open()`` 注册厂商驱动；
2. 在主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``ch372h_drv_task()``；
3. 通过 ``ch372h_get_count()`` / ``ch372h_get_handle()`` 获取已完成枚举的 CH372 实例；
4. 通过 ``ch372h_get_endps()`` 获取实例端点，再调用 ``ch372h_read()`` / ``ch372h_write()`` 异步收发数据。

绑定设备时，驱动从配置描述符中记录备用设置 0 的接口描述符以及该接口下的端点描述符（按方向与端点号保存，每个方向最多 ``USB_MAX_ENDP_NUM`` 个端点）；未找到接口描述符或实例池已满时放弃绑定。绑定后，驱动在 ``ch372h_drv_task()`` 中打开全部端点：每次任务调用推进一个未挂起实例的枚举状态，全部端点打开成功后实例计为已枚举，任一端点打开失败时解除绑定并关闭已打开的端点。

``ch372h_read()`` / ``ch372h_write()`` 仅接受实例端点列表中方向匹配的端点（端点号不能为 0），每次调用会覆盖该端点保存的完成回调，回调可为 ``NULL``。传输完成后驱动在主机任务上下文中调用回调，由 ``rst`` 指示传输成功或失败。

.. c:type:: ch372h_handle_t

   CH372 主机实例句柄，类型不透明。由厂商驱动在设备绑定后创建，枚举完成后可通过 ``ch372h_get_handle()`` 获取；实例解除绑定后该句柄失效。

.. c:type:: ch372h_xfer_cb

   传输完成回调函数类型，在主机任务上下文中执行。无返回值。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372``
        - ``ch372h_handle_t *``
        - CH372 实例句柄。
      * - ``rst``
        - ``bool``
        - 为 ``true`` 表示传输成功；为 ``false`` 表示传输失败、超时或端点返回 STALL。
      * - ``endp``
        - ``usb_endp_t``
        - 完成传输的端点地址。
      * - ``buf``
        - ``void *``
        - 接收或发送缓冲区，即调用 ``ch372h_read()`` / ``ch372h_write()`` 时传入的缓冲区。
      * - ``len``
        - ``size_t``
        - 实际接收或发送的字节数；传输失败时无意义。

.. c:function:: void ch372h_drv_task(void)

   CH372 主机厂商驱动任务处理函数，推进实例枚举并打开全部端点。应用需在主循环中周期性调用。该函数无参数、无返回值。

.. c:function:: bool ch372h_drv_open(usbh_handle_t *h)

   向主机注册 CH372 厂商驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注册成功。
      * - ``false``
        - 参数非法或注册失败。

.. c:function:: bool ch372h_drv_close(usbh_handle_t *h)

   注销 CH372 厂商驱动。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``h``
        - ``usbh_handle_t *``
        - 主机驱动句柄。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 注销成功。
      * - ``false``
        - 参数非法或注销失败。

.. c:function:: size_t ch372h_get_count(void)

   获取已完成枚举的 CH372 实例数量。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例数量
        - 已完成枚举的 CH372 实例数量。
      * - ``0``
        - 未连接 CH372 设备。

.. c:function:: ch372h_handle_t *ch372h_get_handle(size_t index)

   按索引获取已完成枚举的 CH372 实例句柄。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``index``
        - ``size_t``
        - 实例索引，从 0 开始。

   .. list-table::

      * - 返回值
        - 说明
      * - 实例句柄
        - 索引有效时返回对应的 ``ch372h_handle_t *``。
      * - ``NULL``
        - 索引无效。

.. c:function:: uint8_t ch372h_get_endps(ch372h_handle_t *ch372, usb_endp_t *endps, uint8_t max_endps)

   获取实例的端点地址列表。最多写入 ``max_endps`` 个。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372``
        - ``ch372h_handle_t *``
        - CH372 实例句柄。
      * - ``endps``
        - ``usb_endp_t *``
        - 存放端点地址的数组。
      * - ``max_endps``
        - ``uint8_t``
        - 数组最多可容纳的端点数量，不能为 0。

   .. list-table::

      * - 返回值
        - 说明
      * - 端点数量
        - 实际写入 ``endps`` 的端点数量。
      * - ``0``
        - 参数非法或实例没有端点。

.. c:function:: bool ch372h_read(ch372h_handle_t *ch372, usb_endp_t endp, void *buf, size_t len, uint32_t timeout, ch372h_xfer_cb cb)

   从指定 IN 端点发起一次异步读取。``buf`` 在操作完成前必须保持有效。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372``
        - ``ch372h_handle_t *``
        - CH372 实例句柄。
      * - ``endp``
        - ``usb_endp_t``
        - IN 端点地址，方向必须为 IN、端点号非 0 且存在于实例端点列表中。
      * - ``buf``
        - ``void *``
        - 接收数据的缓冲区，不能为空。
      * - ``len``
        - ``size_t``
        - 期望读取的最大字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``ch372h_xfer_cb``
        - 读取完成回调，可为 ``NULL``；会覆盖该端点此前保存的回调。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 参数非法、端点不存在或方向不匹配、端点忙或被 stall。

.. c:function:: bool ch372h_write(ch372h_handle_t *ch372, usb_endp_t endp, void *buf, size_t len, uint32_t timeout, ch372h_xfer_cb cb)

   向指定 OUT 端点发起一次异步写入。``buf`` 在操作完成前必须保持有效。

   .. list-table::

      * - 参数
        - 类型
        - 说明
      * - ``ch372``
        - ``ch372h_handle_t *``
        - CH372 实例句柄。
      * - ``endp``
        - ``usb_endp_t``
        - OUT 端点地址，方向必须为 OUT、端点号非 0 且存在于实例端点列表中。
      * - ``buf``
        - ``void *``
        - 待发送数据的缓冲区，不能为空。
      * - ``len``
        - ``size_t``
        - 待发送数据的字节数，不能为 0。
      * - ``timeout``
        - ``uint32_t``
        - 超时时间，单位为毫秒；为 0 表示不启用超时。
      * - ``cb``
        - ``ch372h_xfer_cb``
        - 写入完成回调，可为 ``NULL``；会覆盖该端点此前保存的回调。

   .. list-table::

      * - 返回值
        - 说明
      * - ``true``
        - 请求提交成功。
      * - ``false``
        - 参数非法、端点不存在或方向不匹配、端点忙或被 stall。
