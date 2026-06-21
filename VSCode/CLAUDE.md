# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is the **EPWM_SwitchDuty** sample project for the **Nuvoton M55M1H2LJAE** MCU (ARM Cortex-M55 @ 220 MHz). It controls two servo motors via EPWM0 CH4 (PB.1) and CH5 (PB.0), outputting 50 Hz PWM and auto-swinging between 0° (500 µs) and 90° (1500 µs). Debug output goes to UART5 at 115200 baud (PB.5 TX, PB.4 RX).

This VSCode project is part of the larger **M55M1BSP** BSP at `../../../../` relative to this directory.

## Build System

The project uses **CMSIS-Toolbox** (Open-CMSIS-Pack) with CMake + Ninja under the hood. Toolchains are managed via vcpkg from the Arm artifact registry (`vcpkg-configuration.json`).

**Build (from this `VSCode/` directory):**
```
cbuild EPWM_SwitchDuty.csolution.yml
```

Two compiler targets are defined in `EPWM_SwitchDuty.csolution.yml`:
- `Release+ARMCLANG` — Arm Compiler 6 (AC6 ≥ 6.24.0), output: `out/EPWM_SwitchDuty/ARMCLANG/Release/`
- `Release+GNUC` — GCC arm-none-eabi (≥ 14.3.1)

Build output artifacts: `.axf` (ELF), `.bin`, `.map`, `.htm` (build report).

## Flash & Debug

**Flash via pyOCD (CMSIS-DAP probe):**
```
pyocd load --probe cmsisdap: --cbuild-run EPWM_SwitchDuty+ARMCLANG.cbuild-run.yml
```

**Erase:**
```
pyocd erase --probe cmsisdap: --chip --cbuild-run EPWM_SwitchDuty+ARMCLANG.cbuild-run.yml
```

**Start GDB server for debugging:**
```
pyocd gdbserver --port 3333 --probe cmsisdap: --connect attach --persist --reset-run --cbuild-run EPWM_SwitchDuty+ARMCLANG.cbuild-run.yml
```

VSCode tasks in `.vscode/tasks.json` wrap these commands (`CMSIS Load`, `CMSIS Erase`, `CMSIS Run`, `Probe-rs Load`). The `CMSIS Load+Run` task uses probe-rs instead of pyOCD. The launch configurations in `.vscode/launch.json` connect `arm-none-eabi-gdb` to pyOCD on port 3333.

## Repository Structure

```
M55M1BSP-3.01.003/
├── Library/
│   ├── CMSIS/Core/Include/       # CMSIS headers
│   ├── Device/Nuvoton/M55M1/     # startup_M55M1.c, system_M55M1.c, linker scripts (.scf/.ld)
│   └── StdDriver/src/            # Peripheral drivers: clk.c, sys.c, uart.c, epwm.c, retarget.c
├── SampleCode/StdDriver/EPWM_SwitchDuty/
│   ├── main.c                    # Application (one level up from VSCode/)
│   ├── VSCode/                   # ← you are here
│   │   ├── EPWM_SwitchDuty.csolution.yml   # Solution: compiler targets, build types
│   │   ├── EPWM_SwitchDuty.cproject.yml    # Project: sources, includes, compiler flags
│   │   ├── vcpkg-configuration.json        # Toolchain version locks
│   │   ├── .clangd                         # Points clangd at compile_commands.json
│   │   └── .vscode/tasks.json / launch.json
│   ├── KEIL/   # Keil MDK project
│   ├── IAR/    # IAR project
│   └── GCC/    # Eclipse/GCC project
└── ThirdParty/ # FreeRTOS, mbedtls, TFLite Micro, FatFs, lwIP, openmv, etc.
```

## Key Architecture Notes

- **CMSIS-Toolbox project model**: `csolution.yml` declares compilers and build types; `cproject.yml` declares source groups, include paths, defines, and per-compiler misc flags. To add a source file, add it under a `group` in `cproject.yml`.
- **Linker scripts**: AC6 uses `M55M1.scf`, GCC uses `M55M1.ld`, both under `Library/Device/Nuvoton/M55M1/Source/`.
- **printf routing**: `retarget.c` provides the default debug UART. In `main.c`, `fputc` is overridden and `DEBUG_PORT` is redefined to `UART5` to redirect all `printf` output — this is intentional and must be preserved.
- **PWM duty calculation**: CMR value is computed as `(u32CNR * u32HighTime_us) / 20000` where 20000 µs is the 50 Hz period. The divisor must match the `EPWM_ConfigOutputChannel` frequency argument.
- **Cache**: The M55M1 BSP enables CPU L1 I/D-Cache by default but does **not** guarantee cache coherence. DMA or shared-memory scenarios require explicit cache maintenance (SCB_CleanDCache, SCB_InvalidateDCache).
- **clangd IntelliSense**: `.clangd` points to `out/EPWM_SwitchDuty/ARMCLANG/Release/compile_commands.json`. Run a build first so this file exists; otherwise IntelliSense will not resolve includes.
