# wch-usb-driver

本项目是面向沁恒（WCH）RISC-V 与 ARM Cortex-M3 微控制器的轻量级 USB 协议栈，提供统一的设备（Device）与主机（Host）驱动框架。驱动库使用 C 语言实现，遵循 C11 标准（ISO/IEC 9899:2011）。

## 项目文档

在线文档：<https://openwch.github.io/wch-usb-driver>

## 软件架构

协议栈采用分层设计，自上而下分为应用层、驱动层与接口层：

![协议栈分层逻辑示意图](docs/source/chart/逻辑示意图.png)

- **应用层**：实现实际业务逻辑处理，如键盘扫描、鼠标光感读取、串口数据透传。
- **驱动层**：实现 USB 标准协议处理，包括 HID、CDC、UAC、UVC、MSC、DFU、RNDIS 类驱动、CH372 厂商驱动、设备核心驱动与主机核心驱动。
- **接口层**：实现 USB IP 硬件接口适配，支持 USBHS 与 USBFS。

## 支持的芯片

| 系列 | 芯片 | IP（索引） |
| --- | --- | --- |
| ch32f20x | ch32f203c6t6 / ch32f203c8t6 / ch32f203c8u6 / ch32f203k8t6 / ch32f205rbt6 / ch32f207vct6 / ch32f208rbt6 / ch32f208wbu6 | usbfs (0) |
| ch32h417 | ch32h415reu6 / ch32h416rdu6 / ch32h417meu6 / ch32h417qeu6 / ch32h417weu6 | usbfs (0) / usbhs (1) |
| ch32l103 | ch32l103c8t6 / ch32l103f8p6 / ch32l103f8u6 / ch32l103g8r6 / ch32l103k8u6 / ch32l103k8u7 / ch32m103g8r6 | usbfs (0) |
| ch32v4x7 | ch32v407ret6 / ch32v407vet6 / ch32v407weu6 / ch32v467ret6 / ch32v467vet6 / ch32v467weu6 | usbhs1 (0) / usbhs2 (1) |
| ch32v20x | ch32v203c6t6 / ch32v203c6u6 / ch32v203c8t6 / ch32v203c8u6 / ch32v203f6p6 / ch32v203f8p6 / ch32v203f8u6 / ch32v203g6u6 / ch32v203g8r6 / ch32v203k8t6 / ch32v203k8u7 / ch32v203rbt6 / ch32v208cbu6 / ch32v208gbu6 / ch32v208rbt6 / ch32v208wbu6 | usbfs (0) |
| ch32v30x | ch32v303cbt6 / ch32v303rbt6 / ch32v303rct6 / ch32v303rct7 / ch32v303vct6 / ch32v305cct6 / ch32v305fbp6 / ch32v305gbu6 / ch32v305rbt6 / ch32v307rct6 / ch32v307vct6 / ch32v307wcu6 / ch32v317vct6 / ch32v317wcu6 | usbfs (0) |
| ch32v205 | ch32v203cct6 / ch32v205cct6 / ch32v205rct6 / ch32v205vct6 | usbfs (0) / usbhs (1) |
| ch32x3x5 | ch32x305rct6 / ch32x315ccu6 / ch32x315mcu6 / ch32x315wcu6 | usbhs (0) |

## 目录结构

```
wch-usb-driver/
├── chips/                        # 芯片层：SDK、板级支持包与构建配置
│   └── <family>/
│       ├── board/                # 板级支持包（BSP）：时钟、中断、USB 实例初始化
│       ├── sdk/                  # 厂商 SDK：Core / Debug / Peripheral / Startup / Ld
│       ├── <chip>.mk             # 芯片级构建配置
│       └── family.mk             # 系列级构建配置
├── docs/                         # 项目文档
├── examples/                     # 应用层：示例工程
│   ├── build.mk                  # 示例通用构建规则（含输出目录、编译与链接规则）
│   ├── device/                   # 设备示例
│   ├── dual_device/              # 双设备示例
│   ├── dual_host/                # 双主机示例
│   └── host/                     # 主机示例
├── include/                      # 对外头文件
│   ├── class/<class>/            # 类驱动头文件
│   ├── device/                   # 设备驱动头文件：public 供应用使用，private 供驱动内部与移植层使用
│   ├── host/                     # 主机驱动头文件：public 供应用使用，private 供驱动内部与移植层使用
│   ├── vendor/<vendor>/<vendor>/ # 厂商驱动头文件
│   ├── usb_define.h              # USB 协议定义文件
│   └── usb_driver.h              # 驱动总入口头文件：统一包含各头文件
├── port/                         # 移植层：USB 控制器寄存器操作
├── src/                          # 核心层：与硬件无关的协议实现
│   ├── class/<class>/            # 类驱动实现
│   ├── vendor/<vendor>/<vendor>/ # 厂商驱动实现
│   ├── usbd_driver_core.c        # 设备驱动
│   └── usbh_driver_core.c        # 主机驱动
├── .clang-format                 # 代码格式化规则
├── .vscode/settings.json         # VS Code 头文件路径与宏定义配置
└── README.md                     # 项目说明文件
```

## 快速开始

### 配置环境

1. 找到 MRS 安装目录（以默认安装路径为例，请按实际安装位置调整）：

   ```
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\others\Build_Tools\Make\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\arm-none-eabi-gcc\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC12\bin
   C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC15\bin
   ```

2. 打开 `设置 → 系统 → 关于 → 高级系统设置 → 环境变量`，在 "系统变量" 或 "用户变量" 中找到 `Path`，点击“编辑 → 新建”，分别将上面路径添加进去，然后一路确定保存。

3. **打开终端** 使环境变量生效，验证配置:

   ```bash
   make -v
   openocd -v
   arm-none-eabi-gcc -v
   riscv-wch-elf-gcc -v
   riscv32-wch-elf-gcc -v
   ```

   能正常输出版本信息即配置成功。

### 编译

1. 进入示例路径：

   ```bash
   cd ./examples/device/hid_km
   ```

2. 编译指定芯片:

    ```bash
    make all -j8 CHIP=ch32v205rct6
    ```

3. 烧录程序

    输出文件位于 `examples/device/hid_km/build/<chip>/output/`，包含 `.elf`、`.bin`、`.hex`、`.lst` 及 `.map`。可通过以下三种方式烧录：

    - **WCH-LinkUtility**：连接 WCH-Link 与目标芯片，打开 WCH-LinkUtility，选择对应芯片，加载 `.hex` 或 `.bin` 文件进行烧录。
    - **WCHISPStudio**：使用 WCHISPStudio 通过 USB ISP 方式烧录，按工具提示使芯片进入 ISP 模式，选择对应芯片，加载 `.hex` 或 `.bin` 文件进行下载。
    - **命令行**：将 MounRiver Studio 自带的 OpenOCD 目录加入系统环境变量 `Path`（按实际安装位置调整）：

      ```
      C:\MounRiver\MounRiver_Studio3\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin
      ```

      连接 WCH-Link 后执行：

      ```bash
      make flash -j8 CHIP=ch32v205rct6
      ```

      `flash` 目标会自动编译并调用 OpenOCD 烧录 `.hex` 文件，完成后校验并复位。ARM 芯片（如 ch32f20x 系列）自动使用 `wch-arm.cfg`，RISC-V 芯片自动使用 `wch-riscv.cfg`。

      > **注意**：`examples/build.mk` 中的 `OPENOCD_CFG_DIR` 默认值仅为 MounRiver Studio 3 的典型安装路径，请按实际安装位置正确填写为包含 `wch-arm.cfg` 和 `wch-riscv.cfg` 的目录；路径错误会导致烧录失败。

4. 清理:

    ```bash
    make clear
    ```
