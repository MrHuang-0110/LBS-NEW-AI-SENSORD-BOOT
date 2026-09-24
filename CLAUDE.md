# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Repository overview

This repository holds **several independent STM32/HK32 IAP (in-application-programming) bootloaders**, one per board variant. Each subdirectory is a self-contained Keil MDK-ARM (μVision5) project that builds its own `.hex`/`.axf`. There is no top-level build system — each project is opened and built individually in Keil.

Projects fall into **two architectural families**:

| Family | Projects | MCU | Vendor lib | App flash base | Version addr | Layout |
|--------|----------|-----|-----------|----------------|--------------|--------|
| **Type A** | `DEV_Boot_Color`, `DEV_Boot_Motor`, `DEV_Boot_MotorV2`, `DEV_Boot_SmallMotor`, `DEV_Boot_MagneticSensor` | HK32F030MF4 (Cortex-M0) | HK32F030M StdPeriph-style lib | `0x08002000` | `0x08001900` | `Source/` + `HARDWARE/LB_*` + `Project/` |
| **Type B** | `DEV_Boot_Gray`, `DEV_Boot_GrayV2` | STM32G030 (Cortex-M0+) | STM32G0xx HAL | `0x08003800` | `0x08007900` | `Src/` + `Inc/` + `Middle/` + `MDK-ARM/` |

`GrayV2` differs from `Gray` only by a single `HAL_Delay(5)` removal in the main loop. `MotorV2` is byte-identical to `Motor` except for `SourcID` (0xA8 vs 0xA1); `MagneticSensor` is likewise byte-identical to `Motor` except for `SourcID` (0xE0 vs 0xA1). When changing bootloader logic, **apply the same edit to all sibling projects in the family** unless the board truly differs.

## Build / flash

- Open the project's `.uvprojx` (Type A: `Project/Project.uvprojx`; Type B: `MDK-ARM/hal_template.uvprojx`) in Keil μVision5 and **Build** (F7). There is no make/CMake.
- Target device (Type A): `HK32F030MF4P6` / `HK32F030MF4U6`. The HK32F030M device pack must be installed in Keil.
- Flash over SWD (J-Link/ST-Link) from Keil, or use a separate downloader tool for the `.hex` in `Project/Objects` / `MDK-ARM/hal_template`.
- `keilkill.bat` (Type A) cleans intermediate Keil artifacts (`.o`, `.crf`, `.axf`, `.dep`, etc.) — run it to reset a project to a clean tree. It deliberately keeps `.opt`/JLink settings.
- `*.uvguix.*` and `*.uvoptx` are per-user Keil GUI state — do not edit by hand and avoid committing changes to them.

## Bootloader architecture (the part that spans files)

All projects implement the same IAP flow; read `main.c` together with `bsp.c` (Type A) / `main.c` together with `LB_AnalysisProtocol` + `stmflash` (Type B) to follow it:

1. **`bsp_driver_init()` / HAL init** — systick + USART (the upgrade channel).
2. **`ScanResetSource()`** — the branch that decides IAP-vs-app:
   - If the reset was a **soft reset** (`RCC_FLAG_SFTRST`) → call `EarseSoftwareVersion()` to clear the version marker, then **fall through to the IAP loop** (forces an upgrade even if a valid app is present).
   - Otherwise read the version half-word at `UuerVersionAddr`/`AplicationVERSION`. If non-zero → `JumptoUserAplication()` immediately. Zero (erased) → stay in IAP.
   - **Implication:** to force the bootloader to stay for development, trigger a soft reset (e.g. `NVIC_SystemReset()`) rather than a power-on, OR ensure the version slot is erased.
3. **`JumptoUserAplication()`** — sets `MSP` from the first word at the app base, fetches the reset handler from `appbase+4`, and branches. This is hand-written (Type A uses inline `__asm MSR_MSP`); do not "fix" it to a C call — it must not return.
4. **`UpdataPrograment()` (main loop)** — parses incoming protocol frames and dispatches by `Index`:

   | Index | Action |
   |-------|--------|
   | `0x09` | Query: reply `"Not Aplication"` when no app is loaded |
   | `0x08` | Write **application version** to the version slot (data is the version as ASCII) |
   | `0xAA` | Write one chunk of firmware to `UserApplicationAddr` (auto-increments the write pointer across chunks) |
   | `0xBB` | Write version (second path, writes 2 half-words) |
   | `0xFE` | `JumptoUserAplication()` — finish upgrade and run |

### Upgrade protocol (wire format)

Frame layout (`LB_AnalysisProtocol.h`, identical across families):

```
0x5A | SourceID | ObjectID | Length | Index | data[Length] | CRC8 | 0xA5
```

- Start byte `0x5A`, end byte `0xA5`. `Length` is the data-field length; total frame length is `Length + 7`.
- CRC is a **sum-mod-256** of all bytes between start and end (low 8 bits) — see `__GetCRC`. Not a CRC16/polynomial despite the name.
- `ReceiveDataBufer()` is the byte-level state machine fed from the USART RX ISR: it synchronizes on `0x5A`, captures `Length` at byte 4, and raises `DownLoadAnalysis.rxFlag` once a full `Length+7` frame ending in `0xA5` is in the queue. `ParsIngFrame()` then dequeues and validates.
- Each board has a unique `SourcID` (Type A, in `bsp.h`): Color=`0xA2`, Motor=`0xA1`, MotorV2=`0xA8`, SmallMotor=`0xA6`, MagneticSensor=`0xE0`. `USER_SourceID=0x97`/`USER_ObjectID=0xA1` are the host-side counterpart IDs. Replies are sent with the board's own `SourcID` via `COMXAnalysisProtocolSend` (Type A) / `SendCOMdata` (Type B).

### Flash writing

- Type A: `LB_FLASH/LB_Flash.c` — HK32 native flash routines, half-word writes, 16 KB total flash, app at `0x08002000`. The version slot at `0x08001900` lives in the bootloader's own flash region (between bootloader and app) and is erased/written via `EarseSoftwareVersion()` / `Flash_WriteHalftByte()`.
- Type B: `Middle/STMFLASH/stmflash.c` — STM32G0 register-level flash, 32 KB, 2 KB pages, app at `0x08003800`, version at `0x08007900`.

## Conventions specific to this codebase

- **Encoding:** Source comments and many string literals are **GBK**, not UTF-8. They appear as mojibake when read as UTF-8. When editing a file, preserve its existing byte encoding — do not re-encode or "fix" garbled comments, and avoid introducing UTF-8 multibyte characters into these files.
- **Type A `LB_` modules are shared in shape but duplicated per project** (`HARDWARE/LB_FLASH`, `LB_USART`, `LB_Queue`, `LB_AnalysisProtocol`, `LB_Delay`). Edits to a module generally need to be mirrored across the five Type-A projects.
- **Type B `Middle/`** plays the same role as Type A `HARDWARE/LB_*` but uses HAL types and lives under `Middle/LB_AnalysisProtocol` and `Middle/STMFLASH`.
- The `define.h` typedefs (`byte`, `u8int`, `BOOL`, etc.) are `volatile`-qualified — be aware that all values of these types are treated as volatile.
- `keilkill.bat` and the empty `Doc/Readme.txt` files are placeholders; the real documentation is the code itself.
