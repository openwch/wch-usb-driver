示例程序
============================

仓库在 ``examples/`` 下提供设备、主机、双设备和双主机四类示例。

.. list-table::

   * - 示例
     - 类型
     - 说明
   * - ``examples/device/hid_km``
     - 设备
     - HID 键鼠复合设备，按键模拟键盘和鼠标输入
   * - ``examples/device/cdc_acm``
     - 设备
     - CDC-ACM 虚拟串口，在 USB 主机与 USART 之间双向转发，LED 指示 DTR/RTS
   * - ``examples/device/cdc_ecm``
     - 设备
     - CDC-ECM 虚拟网卡，回复 ARP 请求和 ICMP echo
   * - ``examples/device/uac_headset``
     - 设备
     - UAC 耳机设备，播放 USB 音频到 DAC，采集 ADC 音频到 USB
   * - ``examples/device/uvc_camera``
     - 设备
     - UVC 摄像头设备，输出 YUY2 视频帧并显示帧计数
   * - ``examples/device/msc_udisk``
     - 设备
     - MSC U 盘设备，以片上 Flash 作为存储介质
   * - ``examples/device/dfu_test``
     - 设备
     - DFU 升级设备，以片上 Flash 作为升级目标
   * - ``examples/device/rndis``
     - 设备
     - RNDIS 网卡设备，在 USB 主机与片上以太网之间桥接以太网帧
   * - ``examples/device/ch372``
     - 设备
     - CH372 厂商设备，在三对批量端点间回显数据并对其中一对取反
   * - ``examples/host/hid_km``
     - 主机
     - 枚举 HID 设备，打印设备数量变化及输入报告原始数据
   * - ``examples/host/cdc_acm``
     - 主机
     - 枚举 CDC-ACM 设备，按键完成打开、关闭、发送及控制线操作
   * - ``examples/host/cdc_ecm``
     - 主机
     - 枚举 CDC-ECM 设备，通过 ARP 获取目标 MAC 并发送 ICMP echo 请求
   * - ``examples/host/uac_headset``
     - 主机
     - 枚举 UAC 设备，将采集流音频回环到播放流
   * - ``examples/host/uvc_camera``
     - 主机
     - 枚举 UVC 摄像头，选择备用设置并持续采集视频包
   * - ``examples/host/msc_udisk``
     - 主机
     - 枚举 U 盘，通过 FatFs 挂载并遍历文件
   * - ``examples/host/dfu_test``
     - 主机
     - 对 DFU 设备执行分离、下载、回读校验和 Manifest
   * - ``examples/host/rndis``
     - 主机
     - 枚举 RNDIS 设备，通过 ARP 获取目标 MAC 并发送 ICMP echo 请求
   * - ``examples/host/ch372``
     - 主机
     - 枚举 CH372 厂商设备，对全部批量端点循环收发数据
   * - ``examples/dual_device/cdc_acm_bridge``
     - 双设备
     - 两个 CDC-ACM 实例间双向转发数据
   * - ``examples/dual_device/rndis_bridge``
     - 双设备
     - 两个 RNDIS 实例间双向转发 RNDIS 数据包
   * - ``examples/dual_host/hid_km_logger``
     - 双主机
     - 一路枚举 HID 设备并将原始报表记录到 U 盘文件，另一路挂载 U 盘

- ``board_init()`` 以 921600 波特率初始化串口，用于输出启动信息和运行日志。
- ``CHIP`` 必须是示例支持的芯片，完整列表见 ``makefile`` 的 ``SUPPORTED_CHIPS`` 或 :doc:`supported_chips`。
- 产物位于 ``build/<chip>/output/``，包含 ``.elf``、``.bin``、``.hex``、``.lst`` 和 ``.map``。

可通过以下参数选择 USB 控制器：

.. list-table::

   * - 参数
     - 默认值
     - 说明
   * - ``USBD_INDEX``
     - 0
     - 设备示例使用的控制器
   * - ``USBH_INDEX``
     - 0
     - 主机示例使用的控制器
   * - ``USBD0_INDEX``
     - 0
     - 双设备示例的第一个控制器
   * - ``USBD1_INDEX``
     - 1
     - 双设备示例的第二个控制器
   * - ``USBH0_INDEX``
     - 0
     - 双主机示例的第一个控制器
   * - ``USBH1_INDEX``
     - 1
     - 双主机示例的第二个控制器


设备示例
--------------------

HID 键鼠复合设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/hid_km``。

- 枚举为 HID 复合设备：接口 0 为键盘，接口 1 为鼠标；VID/PID 为 ``0x1A86/0xFE30``，全速运行。
- ``BUTTON_0``~``BUTTON_3`` 模拟 ``A``、``B``、左 ``Ctrl``、左 ``Shift``，支持组合键。
- ``BUTTON_4``~``BUTTON_7`` 控制鼠标相对移动，分别为 X+、X-、Y+、Y-，按住时持续发送位移量为 1 的报告。
- 主机通过 ``SET_REPORT`` 下发的键盘 LED 状态输出到 LED0~LED2，并打印到串口。
- 设备挂起时若有按键变化，先唤醒总线再发送报告。

CDC-ACM 虚拟串口
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/cdc_acm``。

- 枚举为 CDC-ACM 设备，控制接口 0、数据接口 1；VID/PID 为 ``0x1A86/0xFE31``。
- 在 USB 主机与片上 USART 之间双向转发数据：主机发送的数据写入 USART，USART 接收的数据发回主机。
- DTR 状态输出到 LED0，RTS 状态输出到 LED1。
- 同时提供全速和高速配置描述符，实际速度取决于所选 USB 控制器。

CDC-ECM 虚拟网卡
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/cdc_ecm``。

- 枚举为 CDC-ECM 设备，控制接口 0、数据接口 1；数据接口备用设置 0 无端点，备用设置 1 带两个批量端点；VID/PID 为 ``0x1A86/0xFE32``。
- 使用 ``board_get_mac_address()`` 返回的地址作为本机 MAC，并通过字符串描述符索引 3（序列号）和 4（``iMACAddress``）提供给主机；本机 IP 固定为 ``192.168.1.1``。
- 枚举完成后向主机发送网络连接状态和连接速度（100 Mbps）通知。
- 主机将数据接口切换到备用设置 1 时打开数据端点并启动读取，切回备用设置 0 时关闭数据端点。
- 收到发往本机 MAC 或广播地址的 ARP 请求时回复 ARP；收到发往本机 IP 的 ICMP echo 请求时回复 echo reply，其他报文丢弃。
- 同时提供全速和高速配置描述符：高速数据端点最大包长为 512，全速为 64。

UAC 耳机设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/uac_headset``。

- 枚举为 UAC 1.0 音频设备，设备类为 Audio，VID/PID 为 ``0x1A86/0xFE33``，仅支持全速运行。
- 接口 0 为音频控制接口；接口 1 为播放流接口（备用设置 0 无端点，备用设置 1 使用 OUT 同步端点 0x01）；接口 2 为采集流接口（备用设置 0 无端点，备用设置 1 使用 IN 同步端点 0x82）。
- 播放流为 16 位立体声 PCM、48 kHz，端点最大包长 200 字节；采集流为 16 位单声道 PCM、48 kHz，端点最大包长 200 字节。
- 主机将播放流接口切换到备用设置 1 时打开 OUT 端点并持续读取，收到数据后将 16 位立体声 PCM 转换为 12 位左右声道采样写入 DAC。
- 主机将采集流接口切换到备用设置 1 时打开 IN 端点并持续写入，每次发送前从 ADC 读取 12 位采样并转换为 16 位 PCM。
- 接口切换到备用设置 0 时关闭对应端点；示例未实现音量、静音等音频控制请求。

UVC 摄像头设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/uvc_camera``。

- 枚举为 UVC 1.5 摄像头设备，使用接口关联描述符把视频控制接口 0 和视频流接口 1 组合为一个功能；VID/PID 为 ``0x1A86/0xFE34``。
- 视频控制接口不带端点，包含 VC 头描述符、相机输入端子（ID 1）和 USB Streaming 输出端子（ID 2）。
- 视频流接口备用设置 0 不带端点；备用设置 1 使用 IN 等时端点 0x81，最大包长 642 字节，间隔 1 帧。
- 视频格式为未压缩 YUY2，分辨率 320×240、16 位像素；帧间隔连续可调，范围 200000～10000000（20 ms～1 s，即 50～1 fps），默认 1000000（100 ms，即 10 fps）。
- 枚举完成后填写 ``uvcd_handle_t`` 并调用 ``uvcd_drv_open()``，再为视频流接口 1 和端点 0x81 注册回调。
- 实现 VS 的 probe / commit 请求：``GET_CUR`` 返回当前参数，``GET_MIN`` / ``GET_MAX`` / ``GET_DEF`` 返回帧间隔范围及默认值，``GET_LEN`` 返回参数结构长度，``GET_INFO`` 返回支持 GET / SET；``SET_CUR`` 仅更新帧间隔。
- 主机将视频流接口切换到备用设置 1 时打开端点并启动发送；每次发送一个视频行，由 2 字节负载头加 640 字节 YUY2 像素组成，负载头携带帧 ID（FID）和帧结束（EOF）标志，共 240 行组成一帧。
- 发送完成回调继续发送下一行，并在画面上叠加显示递增的 5 位计数值；接口切回备用设置 0 时关闭端点。
- 示例未实现亮度、对比度等视频控制实体的控制请求。

MSC U 盘设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/msc_udisk``。

- 枚举为 MSC 设备，子类 SCSI、协议 Bulk-Only；接口 0 使用批量 IN 端点 0x81 和批量 OUT 端点 0x01；VID/PID 为 ``0x1A86/0xFE35``。
- 同时提供全速和高速配置描述符，高速端点最大包长为 512，全速为 64；枚举完成后根据链路速度选择端点描述符并打开类驱动。
- 以片上 Flash 的末尾区域作为存储介质。
- 逻辑单元 0 报告为直接访问设备，厂商 / 产品字符串为 ``wch.cn`` / ``U-Disk``；``read_sector`` / ``write_sector`` 回调直接调用板级 Flash 读写接口，写扇区前先擦除对应 Flash 扇区。

DFU 升级设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/dfu_test``。

- 枚举为 DFU 设备：接口 0 使用应用特定类（``USB_CLASS_APPLICATION_SPECIFIC``）和子类 ``DFU_SUBCLASS``，不带端点。Runtime 模式协议为 ``DFU_PROTOCOL_RUNTIME``，VID/PID 为 ``0x1A86/0x0E36``；DFU 模式协议为 ``DFU_PROTOCOL_DFU``，VID/PID 为 ``0x1A86/0xFE36``。
- 功能描述符属性为 ``0x0F``，包括下载、上传、Manifest 和 WillDetach；分离超时 1000 ms，版本为 0x0110；DFU 模式的传输块大小为板级 Flash 扇区大小。
- Runtime 模式只响应 ``DETACH``。收到请求后切换为 DFU 描述符并重新打开设备驱动，以 DFU 模式重新枚举；Device 描述符、配置描述符、字符串和限速描述符均按当前模式返回。
- DFU 模式下以片上 Flash 作为升级目标：``read_sector`` 从 Flash 读取扇区，最后一扇区按已下载长度返回实际有效长度；``write_sector`` 先擦除再写入扇区并记录已下载长度；``GETSTATUS`` 的轮询超时为 500 ms。
- 示例未设置 ``jump_app_cb``、``clear_error_cb`` 和 ``reset_state_cb``，Manifest 只更新 DFU 状态，不执行固件跳转。

RNDIS 网卡设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/rndis``。

- 枚举为 RNDIS 设备：接口 0 为通信控制接口（无线控制器类，子类 RNDIS、协议 RNDIS），接口 1 为数据接口（CDC 数据类），接口关联描述符将两个接口组合为一个功能；VID/PID 为 ``0x1A86/0xFE37``。
- 控制接口使用中断 IN 端点 0x81（最大包长 64，间隔 10）；数据接口使用批量 IN 端点 0x82 和批量 OUT 端点 0x02，高速最大包长为 512，全速为 64；同时提供全速和高速配置描述符。
- 字符串描述符索引 1 为 ``wch.cn``，索引 2 为 ``RNDIS Example``，索引 3 为由 ``board_get_mac_address()`` 转换得到的 12 位大写十六进制 MAC 字符串。
- 枚举完成后填写 ``rndisd_handle_t`` 并调用 ``rndisd_drv_open()``：控制接口 0、数据接口 1，MAC 地址取自 ``board_get_mac_address()``，并注册以太网初始化 / 反初始化、连接状态、链路速度和收发完成回调。
- 以太网回调直接调用板级 ``ethernet_init()``、``ethernet_deinit()``、``ethernet_is_connected()`` 和 ``ethernet_get_link_speed()``，在 USB 主机与片上以太网之间桥接以太网帧。
- 主机下发的数据经 RNDIS 数据 OUT 端点整包读入 ``rx_buf``，读取完成回调只保存长度；主循环调用 ``rndis_oob_parse()`` 解析数据包头并提取以太网帧，通过 ``ethernet_write()`` 写入片上以太网后重新发起读取，解析失败时丢弃该包并重新读取。
- 片上以太网收到的帧通过 ``ethernet_read()`` 读入 ``tx_buf`` 中 RNDIS 数据包头之后的位置，调用 ``rndis_oob_build()`` 构造数据包头后以数据包总长度调用 ``rndisd_drv_write()`` 发回主机，写完成前不读取下一帧。
- 主循环调用 ``ethernet_task()`` 并轮询片上以太网连接状态：状态变化时调用 ``rndisd_drv_connection_changed()``，通知发送成功后打印连接状态；连接建立后启动第一次读取。

CH372 厂商设备
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/device/ch372``。

- 枚举为 CH372 厂商自定义设备：设备类为厂商特定类（``USB_CLASS_VENDOR_SPECIFIC``），子类与协议均为 ``0xFF``；VID/PID 为 ``CH372_VID`` / ``CH372_PID``（``0x1A86/0x5537``）。
- 接口 0 使用 6 个批量端点：IN 端点 0x81、0x83、0x85，OUT 端点 0x02、0x04、0x06；同时提供全速和高速配置描述符，高速端点最大包长为 512，全速为 64。
- 字符串描述符索引 1 为 ``wch.cn``，索引 2 为 ``CH372 Example``，索引 3 为由 ``board_get_mac_address()`` 转换得到的 12 位大写十六进制 MAC 字符串。
- 枚举完成后按链路速度选择端点描述符，填写 ``ch372d_handle_t``（接口 0，并注册读写完成回调），调用 ``ch372d_drv_open()`` 后用 ``ch372d_drv_endp_append()`` 依次追加 6 个端点，再为 3 个 OUT 端点各发起一次 1024 字节读取。
- OUT 端点 0x02 收到的数据按字节取反后写回 IN 端点 0x81；OUT 端点 0x04、0x06 收到的数据分别原样写回 IN 端点 0x83、0x85。
- IN 端点写完成后重新为对应的 OUT 端点发起读取，三个通道使用各自独立的 1024 字节缓冲区持续回显。

主机示例
--------------------

HID 键鼠主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/hid_km``。

- 使能主机、HUB 和 HID 类驱动，支持直连或经 HUB 连接的 HID 设备。
- 主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``hidh_drv_task()``，并在 ``hidh_get_count()`` 返回值变化时打印新旧设备数量。
- 遍历全部已枚举的 HID 实例，通过 ``hidh_get_handle(i)`` 获取句柄，为每个实例分配 128 字节缓冲区并持续调用 ``hidh_get_report(hid, 0, report_buf[i], 128, 0, hid_get_report_cb)`` 读取输入报告。
- 读取完成回调根据缓冲区地址确定实例序号：成功时打印序号、报告长度和报告数据；``rst`` 为 ``false`` 时打印读取失败信息。
- 示例不解析报告描述符，也不区分键盘、鼠标等设备类型，仅输出原始输入报告。

CDC-ACM 主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/cdc_acm``。

- 枚举 CDC-ACM 设备并打印数量变化，使用第一个设备的句柄。
- 设备连接时点亮 LED0，端口打开时点亮 LED1。
- 持续读取数据，回调打印每次接收的字节数。
- 按键功能：

  .. list-table::

     * - 按键
       - 功能
     * - BUTTON_0
       - 打开端口，波特率在 9600、115200、460800、921600 间循环
     * - BUTTON_1
       - 关闭端口
     * - BUTTON_2
       - 发送 ``Hello, CDC-ACM!\n``
     * - BUTTON_3
       - 按住时置位 DTR
     * - BUTTON_4
       - 按住时置位 RTS
     * - BUTTON_5
       - 按住时发送 BREAK

CDC-ECM 主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/cdc_ecm``。

- 使能主机、HUB 和 CDC-ECM 类驱动，支持直连或经 HUB 连接的 CDC-ECM 设备。
- 类驱动在设备绑定后自动完成 MAC 地址读取、数据接口关闭和以太网包过滤器配置，示例使用第一个设备的句柄。
- 本机 IP 固定为 ``192.168.1.2``，目标 IP 为 ``192.168.1.1``；端口打开且连接建立后发送 ARP 请求获取目标 MAC。
- 持续读取数据，收到 ARP 应答时打印目标 MAC，收到 ICMP echo reply 时打印序号。
- LED0 指示 CDC-ECM 设备存在，LED1 指示端口已打开。
- 按键功能：

  .. list-table::

     * - 按键
       - 功能
     * - BUTTON_0
       - 打开 / 关闭端口；打开时注册打开、连接状态与速度变化回调
     * - BUTTON_1
       - ARP 解析完成后发送一次 ICMP echo 请求（ping）

UAC 耳机主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/uac_headset``。

- 使能主机、HUB 和 UAC 主机类驱动，支持直连或经 HUB 连接的 UAC 设备。
- 主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``uach_drv_task()``，并在 UAC 设备数量变化时打印新数量。
- 使用第一个 UAC 设备的句柄，通过 ``uach_get_stream_count()`` / ``uach_get_stream_handle()`` 遍历音频流，选择首个支持 16 位 PCM 的采集流和播放流。
- 通过 ``uach_stream_get_alt_info()`` 遍历备用设置，优先选择 48000、44100、32000、16000 Hz 中两侧共同支持的采样率；随后分别调用 ``uach_stream_set_alt_setting()`` 切换到该备用设置，端点支持频率控制时再调用 ``uach_stream_set_sample_rate()`` 设置采样率。
- 两个流均就绪后，采集回调以 1024 字节缓冲区持续调用 ``uach_stream_capture()``，把收到的音频包转换为播放流格式后调用 ``uach_stream_playback()``，实现麦克风到扬声器的回环；支持单声道与双声道互转，并用双缓冲避免覆盖正在发送的数据。
- 设备断开或重新枚举时复位回环状态，重新连接后自动重新配置。

UVC 摄像头主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/uvc_camera``。

- 使能主机、HUB 和 UVC 主机类驱动，支持直连或经 HUB 连接的 UVC 摄像头。
- 主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``uvch_drv_task()``，并在 UVC 设备数量变化时打印新数量。
- 使用第一个 UVC 设备的句柄，通过 ``uvch_get_stream_count()`` / ``uvch_get_stream_handle()`` 选择首个带可用备用设置的视频流接口。
- 通过 ``uvch_stream_get_alt_info()`` 选择未尝试过的、最大包长不超过 1024 字节且最大的备用设置，调用 ``uvch_stream_set_alt_setting()`` 切换；切换失败时尝试下一个备用设置。
- 切换成功后以 1024 字节缓冲区持续调用 ``uvch_stream_capture()`` 采集视频包，仅在回调中统计传输次数和字节数并每隔 256 次打印，不解析负载头或解码图像。
- 设备断开或重新枚举、当前备用设置回到 0 时复位采集状态，重新连接后自动重新配置。

MSC U 盘主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/msc_udisk``。

- 使能主机、HUB 和 MSC 类驱动，支持直连或经 HUB 连接的 U 盘。
- 使用第一个 MSC 设备的逻辑单元 0；LED0 指示设备存在，LED1 指示逻辑单元就绪。
- 逻辑单元就绪且扇区大小为 512 字节时，通过 FatFs 的 ``diskio`` 接口将 U 盘挂载为 ``0:``，打印 FAT 类型和总容量，并递归遍历目录树，输出类型、大小、修改时间、属性与名称，最后打印目录数、文件数和总字节数统计。
- 遍历完成后卸载文件系统并解除绑定；主循环持续调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``msch_drv_task()``，MSC 设备数量变化时重新扫描。
- 扇区大小不是 512 字节时打印提示并跳过挂载。

DFU 升级主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/dfu_test``。

- 使能主机、HUB 和 DFU 类驱动，支持直连或经 HUB 连接的 DFU 设备。
- 准备 8 KB 测试镜像，内容为递增的 32 位数据；升级状态机依次经过 IDLE、DETACH / DOWNLOAD、VERIFY、MANIFEST 和 END。
- IDLE 阶段通过 ``dfuh_is_dfu_mode()`` 判断接口模式：Runtime 接口调用 ``dfuh_detach()``，DFU 接口直接进入下载。
- 下载阶段按当前块号和剩余长度调用 ``dfuh_write()``，回调按实际下载长度推进数据偏移和块号；镜像全部写完后进入校验。
- 校验阶段调用 ``dfuh_read()`` 回读到另一缓冲区并逐字节比较，短包或读取长度超出镜像时结束校验，全部一致则进入 Manifest。
- Manifest 阶段调用 ``dfuh_manifest()``；主循环持续调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``dfuh_drv_task()``，DFU 设备数量变化时复位升级状态机。

RNDIS 网卡主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/rndis``。

- 使能主机、HUB 和 RNDIS 主机类驱动，支持直连或经 HUB 连接的 RNDIS 设备。
- 主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``rndish_drv_task()``，RNDIS 设备数量变化时打印新数量，使用第一个 RNDIS 设备的句柄。
- RNDIS 句柄变化时打印设备 MAC 地址和链路速率，注册连接状态变化回调，并在设备已连接时发起 ARP 请求。
- 本机 IP 固定为 ``192.168.1.2``，目标 IP 为 ``192.168.1.1``；目标 MAC 初始为空，通过广播 ARP 请求获取，收到 ARP 应答后打印目标 MAC。
- 持续调用 ``rndish_read()`` 读取原始 RNDIS 数据包，读取完成回调使用 ``rndis_oob_parse()`` 提取以太网帧；仅处理发往本机 MAC 或广播地址的 ARP 与 IPv4 报文，IPv4 仅处理发往本机 IP、无分片且校验和正确的 ICMP echo reply，收到后打印序号。
- 发送缓冲区在 RNDIS 数据包头之后存放以太网帧，发送前调用 ``rndis_oob_build()`` 构造数据包头，再以数据包总长度调用 ``rndish_write()`` 且不设置写完成回调；连接状态变化时复位 ARP 与 ping 状态。
- LED0 指示 RNDIS 设备存在，LED1 指示连接已建立。
- 按键功能：

  .. list-table::

     * - 按键
       - 功能
     * - BUTTON_0
       - ARP 已解析时发送一次 ICMP echo 请求（负载 ``PING``，序号递增），否则发起 ARP 请求

- 示例仅实现 ARP 与 ICMP echo，未实现 TCP/UDP 协议栈。

双设备示例
--------------------

CDC-ACM 双向桥
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/dual_device/cdc_acm_bridge``。

- 两个 USB 实例均枚举为 CDC-ACM 设备，VID/PID 为 ``0x1A86/0xFE50``。
- 实例 0 收到的数据转发给实例 1，实例 1 收到的数据转发给实例 0，写完成后继续读取源实例。
- LED0 指示实例 0 到实例 1 的转发，LED1 指示反方向；对应写入完成后熄灭。
- 仅在对端完成枚举后转发，否则丢弃本次数据并重新启动读操作。
- 要求芯片具备两个 USB 控制器，``USBD0_INDEX`` 与 ``USBD1_INDEX`` 不能相同。

RNDIS 双向桥
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/dual_device/rndis_bridge``。

- 两个 USB 实例均枚举为 RNDIS 设备，控制接口 0、数据接口 1，VID/PID 为 ``0x1A86/0xFE51``；MAC 地址取自 ``board_get_mac_address()``，实例 1 将地址后 3 字节取反以区分两个实例。
- 示例未接入物理以太网，``eth_is_connected`` 固定返回已连接，链路速率固定为 480 Mbps，初始化 / 反初始化回调不做实际操作。
- 两个实例直接转发原始 RNDIS 数据包：实例 0 收到的数据包写入实例 1，实例 1 收到的数据包写入实例 0；写操作以完整数据包长度调用 ``rndisd_drv_write()``，无需解析或重建数据包头。
- 每个实例维护 8 个 ``RNDISD_DATA_BUF_SIZE`` 字节的缓冲区和环形收发队列；读取完成回调推进读队列并立即发起下一次读取，待处理数据包达到 6 个时暂停读取，待处理数量降到 2 个及以下时恢复读取。
- 主循环仅在两个实例均完成枚举后轮询转发队列；任一实例未完成枚举时，收到的数据包会被丢弃并重新发起读取。总线复位事件清除对应实例的枚举完成标志。
- 要求芯片具备两个 USB 控制器，``USBD0_INDEX`` 与 ``USBD1_INDEX`` 不能相同。

双主机示例
--------------------

HID 键鼠日志记录器
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/dual_host/hid_km_logger``。

- 使用两个 USB 主机控制器：控制器 0（``USBH0_INDEX``，默认 0）使能主机、HUB 和 MSC 类驱动，用于挂载 U 盘；控制器 1（``USBH1_INDEX``，默认 1）使能主机、HUB 和 HID 类驱动，用于枚举 HID 设备。两个索引不能相同，且芯片需具备两个 USB 控制器。
- 主循环遍历 ``hidh_get_count()`` 返回的所有 HID 设备，通过 ``hidh_get_handle()`` 获取句柄后持续调用 ``hidh_get_report()`` 读取输入报表，每个设备使用独立的 128 字节缓冲区。
- 回调只记录原始报表数据，不解析按键或鼠标状态；每帧生成一行 ``HID<序号>: Get report <长度> bytes: <十六进制字节>``，同时写入日志缓冲区并输出到串口。
- 报表数据写入 4096 字节的日志缓冲区；控制器 0 上的 U 盘逻辑单元 0 就绪且扇区大小为 512 字节时，通过 FatFs 挂载为 ``0:``，以追加方式打开 ``0:/km_log.txt``。
- 缓冲区剩余不足 1024 字节，或无新日志超过 10000 次主循环时，调用 ``f_write()`` 写入并 ``f_sync()`` 同步；写失败时打印错误并解除挂载，需重新插入 U 盘后恢复记录。未挂载 U 盘时报表仅在串口输出。
- 挂载或打开文件失败时解除绑定且不重复尝试，直到 U 盘重新枚举；U 盘拔出时清空日志缓冲区并卸载文件系统。
- 主循环依次调用两个控制器的 ``usbh_drv_task()``，以及 ``hubh_drv_task()``、``msch_drv_task()``、``hidh_drv_task()`` 和日志任务。

CH372 厂商主机
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

示例目录：``examples/host/ch372``。

- 使能主机、HUB 和 CH372 主机厂商驱动，支持直连或经 HUB 连接的 CH372 设备。
- 主循环中调用 ``usbh_drv_task()``、``hubh_drv_task()`` 和 ``ch372h_drv_task()``，并在 ``ch372h_get_count()`` 返回值变化时打印新旧设备数量。
- 使用第一个 CH372 设备的句柄，通过 ``ch372h_get_endps()`` 获取全部端点，按端点方向分别调用 ``ch372h_read()`` 或 ``ch372h_write()``：读写均使用端点号对应的 1024 字节静态缓冲区，超时为 0（不启用超时），不设置完成回调。
- 主循环每轮都会对各端点重新发起读写请求，端点忙时请求直接返回失败；示例不解析数据内容，仅用于演示 CH372 主机驱动的端点收发接口。
