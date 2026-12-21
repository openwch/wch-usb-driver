快速开始
============================

本节以 ``examples/device/hid_km`` 为例，介绍如何编译并运行第一个示例。

环境准备
--------------------

编译需要 Make 和 GCC 交叉编译工具链，命令行烧录需要 OpenOCD，均由 MounRiver Studio（MRS）提供。更多信息请访问 `MounRiver Studio 官方网站 <https://www.mounriver.com>`_。将以下目录（按实际安装位置调整）加入系统环境变量 ``Path``：

.. code-block:: text

   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\others\Build_Tools\Make\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\arm-none-eabi-gcc\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC12\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC15\bin

重新打开终端，验证环境是否配置成功：

.. code-block:: bash

   make -v
   openocd -v
   arm-none-eabi-gcc -v
   riscv-wch-elf-gcc -v
   riscv32-wch-elf-gcc -v

能正常输出版本信息即可。

获取源码
--------------------

.. code-block:: bash

   git clone https://github.com/openwch/wch-usb-driver.git
   cd wch-usb-driver

编译示例
--------------------

.. code-block:: bash

   cd examples/device/hid_km
   make all -j8 CHIP=ch32v205rct6

- ``CHIP`` 必须是该示例支持的芯片，完整列表见示例 ``makefile`` 中的 ``SUPPORTED_CHIPS``，也可参考 :doc:`supported_chips`。
- 编译产物位于 ``build/<chip>/output/``，包含 ``.elf``、``.bin``、``.hex``、``.lst`` 和 ``.map``。
- 执行 ``make clear`` 可清理产物。

烧录与验证
--------------------

WCH-LinkUtility
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

连接 WCH-Link 与目标芯片，打开 WCH-LinkUtility，选择对应芯片，加载 ``build/<chip>/output/`` 下的 ``.hex`` 或 ``.bin`` 文件并执行烧录。

WCHISPStudio
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

使用 WCHISPStudio 通过 USB ISP 方式烧录：按工具提示使芯片进入 ISP 模式，选择对应芯片，加载 ``build/<chip>/output/`` 下的 ``.hex`` 或 ``.bin`` 文件并执行下载。

命令行
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

将 MRS 自带的 OpenOCD 目录加入系统环境变量 ``Path`` （见“环境准备”）。连接 WCH-Link 与目标芯片后，在示例目录执行：

.. code-block:: bash

   make flash -j8 CHIP=ch32v205rct6

``flash`` 目标会先自动完成编译，再调用 OpenOCD 将 ``.hex`` 烧录到芯片，并进行校验与复位。构建脚本根据工具链前缀自动选择配置文件：ARM 芯片（如 ch32f20x 系列）使用 ``wch-arm.cfg``，RISC-V 芯片使用 ``wch-riscv.cfg``。

可通过以下变量覆盖默认配置：

.. list-table::

   * - 变量
     - 默认值
     - 说明
   * - ``OPENOCD``
     - ``openocd``
     - OpenOCD 可执行文件，未加入 ``Path`` 时可指定完整路径
   * - ``OPENOCD_CFG_DIR``
     - MRS OpenOCD 的 ``bin`` 目录
     - OpenOCD 配置文件所在目录，请按实际安装路径填写为包含 ``wch-arm.cfg`` 和 ``wch-riscv.cfg`` 的目录

.. note::

   ``examples/build.mk`` 中的 ``OPENOCD_CFG_DIR`` 默认值仅为 MounRiver Studio 3 的典型安装路径。若 MRS 安装在其他位置，必须通过 ``OPENOCD_CFG_DIR`` 指定实际目录，路径错误会导致烧录失败。

HID-KM 示例运行后，将 USB 接口连接到电脑，系统会识别出一个键盘和鼠标设备。
