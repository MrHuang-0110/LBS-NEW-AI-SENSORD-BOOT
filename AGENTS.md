# AGENTS.md

Guidance for ZCode agents working in this repository. For full detail (wire protocol, flash layout, jump logic), read `CLAUDE.md` before touching bootloader logic.

## Repository purpose

A collection of **independent STM32/HK32 IAP bootloaders**, one Keil MDK-ARM (μVision5) project per board variant. No top-level build system; each project builds its own `.hex`/`.axf` in Keil. There is no make/CMake and **no CLI build path** — do not attempt to build from a terminal.

Seven legacy projects in **two families**:

| Family | Projects | MCU | Vendor lib | App flash base |
|--------|----------|-----|-----------|----------------|
| Type A | `DEV_Boot_Color`, `DEV_Boot_Motor`, `DEV_Boot_MotorV2`, `DEV_Boot_SmallMotor`, `DEV_Boot_MagneticSensor` | HK32F030MF4 (M0) | HK32 StdPeriph-style | `0x08002000` |
| Type B | `DEV_Boot_Gray`, `DEV_Boot_GrayV2` | STM32G030 (M0+) | STM32G0xx HAL | `0x08003800` |

Layout: Type A = `Source/` + `HARDWARE/LB_*` + `Project/`; Type B = `Src/` + `Inc/` + `Middle/` + `MDK-ARM/`.

## Unified project: Boot_All/ (preferred for new edits)

`Boot_All/` merges all six boards (Color/Motor/SmallMotor/MagneticSensor + Gray/GrayV2) into **one codebase** with **one Keil project file per board** in `Boot_All/MDK-ARM/`: `HK32_Color.uvprojx`, `HK32_Motor.uvprojx`, `HK32_SmallMotor.uvprojx`, `HK32_MagneticSensor.uvprojx`, `STM32_Gray.uvprojx`, `STM32_GrayV2.uvprojx`. Open the board's project and press F7 → `Boot_<Board>.bin` lands in `MDK-ARM/Objects_<Target>/` (fromelf runs After-Build).

- **Do NOT build a multi-target project here:** UV4 (GUI Rebuild AND CLI `-b`) merges ALL targets' files into the active target for any multi-target `.uvprojx` — verified with official Keil projects. That is why per-board single-target projects exist and a combined multi-target file is deliberately not emitted.
- Board selection macro injected per project: `BOARD_COLOR` / `BOARD_MOTOR` / `BOARD_SMALLMOTOR` / `BOARD_MAGNETIC_SENSOR` / `BOARD_GRAY` / `BOARD_GRAYV2` (plus device defines `HK32F030M,HK32F030MF4P6` or `USE_HAL_DRIVER,STM32G030xx`).
- **Architecture:** shared, board-agnostic flow in `Core/` (`boot_main.c` + `board.h` abstraction + `boot_config.h` macros + `LB_Queue`/`LB_AnalysisProtocol`) calls into a board layer:
  - HK32 family → `Board/board_hk32.c` + `hk32_usart.c` / `hk32_flash.c` / `hk32_delay.c` / `hk32_it.c` (includes `Board/hk32_board.h`; vendor lib under `HK32/`, incl. the project-private `hk32f030m_conf.h`).
  - STM32G0 family → `Board/board_stm32g0.c` + `stm32g0_usart.c` / `stm32g0_flash.c` (CubeMX-style `gpio.c`/`tim.c`/`adc.c`/`stm32g0xx_it.c`/`stm32g0xx_hal_msp.c` stay under `STM32G0/Src/`; HAL under `STM32G0/Drivers/`).
- `Core/boot_config.h` is where SourcID/addresses are macro-selected (`APP_BASE_ADDR`, `APP_VERSION_ADDR`, `BOARD_SOURCE_ID`). SourcID: Color=`0xA2`, Motor=`0xA1`, SmallMotor=`0xA6`, MagneticSensor=`0xE0`; the G0 `BOARD_SOURCE_ID=0x97` is only a placeholder — real G0 reply byte[1] is per-board `USER_ObjectID` in `LB_AnalysisProtocol.h`: Gray=`0xA9`, GrayV2=`0xB0`.
- **When adding a board:** add the `BOARD_xxx` branch in `boot_config.h`, a target entry in `Boot_All/tools/gen_boot_all_uvprojx.py`, then re-run it (regenerates the per-board projects).
- Verification: `Boot_All/tools/_test_single_targets.py` builds every per-board project with Keil's `UV4.exe` (D:\MDK). All 6 currently compile 0 errors / 0 warnings.

## Critical rules for edits

- **Mirror edits across the family.** Legacy Type A `HARDWARE/LB_*` modules are duplicated per project; Type B `Middle/` too. In `Boot_All/` the shared code lives once in `Core/`; per-family behavior goes into the `Board/` implementations — do not reintroduce family logic into `Core/`.
- **Encoding: GBK, not UTF-8.** Source comments and string literals show as mojibake when read as UTF-8. Preserve existing byte encoding; never re-encode or "fix" garbled comments; don't introduce UTF-8 multibyte chars (new files use ASCII-only comments).
- `define.h` typedefs (`byte`, `u8int`, `BOOL`, …) are `volatile`-qualified — all values of these types behave as volatile.
- Don't "fix" `JumptoUserAplication()` / `MSR_MSP` to a C call — it hand-sets MSP then branches and must never return.
- `*.uvguix.*` and `*.uvoptx` are per-user Keil state — never hand-edit or commit them. `keilkill.bat` (legacy Type A only) cleans build artifacts.

## Gotchas / state

- **Soft reset** (`RCC_FLAG_SFTRST`) forces the bootloader into IAP mode (erases version marker); a valid version half-word at the version slot makes it jump straight to the app. To force IAP for development, trigger a soft reset or erase the version slot.
- The upgrade protocol CRC is a **sum-mod-256**, not a real CRC.
- `Gray` vs `GrayV2` differ only by the reply ObjectID byte (`0xA9` vs `0xB0`); the legacy `HAL_Delay(5)` difference is dead code and optimized away. `Motor` vs `SmallMotor` differ only by SourcID byte. `MagneticSensor` is byte-identical to `Motor` (same pins/USART/Flash layout) except the SourcID byte (`0xE0` vs `0xA1`).
- No tests, no linters, no CI. Verification: build in Keil (or `tools/_test_single_targets.py` with Keil's `UV4.exe` on `D:\MDK`), flash over SWD.
- Repo-root leftovers (`hal_template/`, `Listings/`, `Obj/`, `Objects/`, `RTE/`, `DebugConfig/`, `*.lst`) are ignored Keil build debris — don't touch or commit them; `*.uvoptx`/`*.uvguix.*` are covered by `.gitignore` too.
