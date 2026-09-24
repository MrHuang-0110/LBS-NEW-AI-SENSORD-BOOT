# LBS AI 传感器 IAP Bootloader

STM32/HK32 IAP（在应用编程）Bootloader 工程集合。一个代码库、一套升级协议，通过 Keil 宏开关编译出不同板卡的 `Boot_<Board>.bin`。

## 快速开始（推荐：Boot_All 统一工程）

打开对应板卡的工程文件 → 在 Keil μVision5 里按 **F7** 构建 → 生成 `Boot_All/MDK-ARM/Objects_<Target>/Boot_<Board>.bin`（After-Build 自动用 fromelf 转 bin）。

| 板卡 | 工程文件 | 主控 | 宏 |
|---|---|---|---|
| 彩色传感器 | `Boot_All/MDK-ARM/HK32_Color.uvprojx` | HK32F030MF4 | `BOARD_COLOR` |
| 电机 | `Boot_All/MDK-ARM/HK32_Motor.uvprojx` | HK32F030MF4 | `BOARD_MOTOR` |
| 小电机 | `Boot_All/MDK-ARM/HK32_SmallMotor.uvprojx` | HK32F030MF4 | `BOARD_SMALLMOTOR` |
| 电磁传感器 | `Boot_All/MDK-ARM/HK32_MagneticSensor.uvprojx` | HK32F030MF4 | `BOARD_MAGNETIC_SENSOR` |
| Gray | `Boot_All/MDK-ARM/STM32_Gray.uvprojx` | STM32G030 | `BOARD_GRAY` |
| GrayV2 | `Boot_All/MDK-ARM/STM32_GrayV2.uvprojx` | STM32G030 | `BOARD_GRAYV2` |

每块板一个**单 Target 工程**，全部引用 `Boot_All/` 下同一份共享代码——改一处逻辑，6 块板全部生效。

> ⚠️ **不要**手动拼一个多 Target 的 `.uvprojx`：Keil（GUI 重建和命令行 `-b`）会把多 Target 工程的所有文件合并进当前 Target 编译（已用官方工程验证），导致 G0 文件用 HK32 的包含路径编译而报错。因此本仓库刻意只提供单 Target 工程。

### 工程结构

```
Boot_All/
├── Core/                # 共享层（所有板都编译）
│   ├── boot_main.c      # 统一 IAP 主流程（软复位判定 / 升级协议循环）
│   ├── board.h          # 板级抽象接口
│   ├── boot_config.h    # BOARD_xxx 宏 → SourcID / Flash 地址
│   ├── LB_Queue.*       # 环形队列
│   └── LB_AnalysisProtocol.*  # 升级协议解析
├── Board/               # 板级实现（按主控分家）
│   ├── board_hk32.c + hk32_usart/flash/delay/it.c   # HK32 族
│   └── board_stm32g0.c + stm32g0_usart/flash.c      # STM32G0 族
├── HK32/                # HK32F030M 库 + CMSIS + 启动文件
├── STM32G0/             # STM32G0xx HAL + CMSIS + CubeMX 外设文件
└── tools/               # gen_boot_all_uvprojx.py（重新生成工程）等
```

### 各板参数（`Core/boot_config.h`）

| 板卡 | SourcID | App 基址 | 版本槽 |
|---|---|---|---|
| Color | `0xA2` | `0x08002000` | `0x08001900` |
| Motor | `0xA1` | `0x08002000` | `0x08001900` |
| SmallMotor | `0xA6` | `0x08002000` | `0x08001900` |
| MagneticSensor | `0xE0` | `0x08002000` | `0x08001900` |
| Gray | `0xA9`（回复帧 byte[1]，`USER_ObjectID`） | `0x08003800` | `0x08007900` |
| GrayV2 | `0xB0`（回复帧 byte[1]，`USER_ObjectID`） | `0x08003800` | `0x08007900` |

### 升级协议（两族一致）

```
0x5A | SourceID | ObjectID | Length | Index | data[Length] | CRC | 0xA5
```

- CRC 为帧内所有字节的**累加和取低 8 位**（不是多项式 CRC）
- `Index` 分发：`0x09` 查询、`0x08`/`0xBB` 写版本、`0xAA` 写固件块（写指针自增）、`0xFE` 跳转 App
- 软复位（`RCC_FLAG_SFTRST`）会让 Bootloader 擦除版本标记并强制进入 IAP 升级模式

## 遗留工程

`DEV_Boot_Color` / `DEV_Boot_Motor` / `DEV_Boot_MotorV2` / `DEV_Boot_SmallMotor` / `DEV_Boot_MagneticSensor`（HK32 族）和 `DEV_Boot_Gray` / `DEV_Boot_GrayV2`（STM32G0 族）为合并前的独立工程，仅作对照参考；新改动请统一在 `Boot_All/` 中进行。

## 注意事项

- 源码注释/字符串为 **GBK 编码**，用 UTF-8 打开会显示乱码——请勿重新编码或"修复"乱码注释
- 不要改动 `JumptoUserAplication()`/`MSR_MSP` 的实现方式（必须先手设 MSP 再跳转，且不能返回）
- `*.uvguix.*`、`*.uvoptx` 是 Keil 个人界面状态，勿提交
- 无 CI；验证方式为 Keil 构建（`Boot_All/tools/_test_single_targets.py` 可批量验证 6 个工程）+ SWD 烧录
