# PSOC Edge USB Device Audio Playback Add CDC

This repository packages a public, reproducible ModusToolbox 3.7 application for the PSOC Edge E84 evaluation kit. The application keeps the original three-core boot flow and enumerates on CM55 as a single composite USB device with these functions:

- USB Audio Class playback
- USB Audio Class recording
- HID consumer control for volume up and volume down
- CDC ACM virtual COM port for firmware log output

The public release boundary is intentionally narrow:

- supported board: `APP_KIT_PSE84_EVAL_EPC2`
- supported tools: ModusToolbox 3.7
- supported toolchain: `GCC_ARM`
- validated build configuration: `Debug`
- no private emUSB source tree is required
- the repository carries only the minimal emUSB interface and binary payload needed by this application

## Repository layout

- `proj_cm33_s`: secure boot and image signing stage
- `proj_cm33_ns`: non-secure bring-up and CM55 start-up
- `proj_cm55`: USB Audio + HID + CDC application
- `third_party/emusb-device`: minimal public emUSB delivery used by `proj_cm55`

`proj_cm55` does not fetch `emusb-device` through `getlibs`. Instead, it searches the local `third_party/emusb-device` package so the validated composite configuration does not depend on a patched workspace-wide `mtb_shared` copy.

## Requirements

- Windows with ModusToolbox 3.7 installed
- GNU Arm Embedded toolchain as installed by ModusToolbox 3.7
- PSOC Edge E84 evaluation kit connected through KitProg3 on J8
- USB device cable connected to J30 for host enumeration checks
- UART terminal at `115200 8N1`

## Clean clone flow

From the repository root, run:

```sh
make getlibs
make build
```

`make getlibs` is still required for the public dependencies such as FreeRTOS, BSP content, and support libraries. It does not download `emusb-device`; that package is already carried in this repository.

Useful maintenance commands:

```sh
make clean
make build
make program
make qprogram
```

If ModusToolbox is installed in a non-default location, set `CY_TOOLS_PATHS` so `common_app.mk` can locate `tools_3.7`.

## What is included for emUSB

The public package under `third_party/emusb-device` contains only what this application needs:

- interface headers consumed by the application build
- the PSE84 board driver header
- the validated `USB_Conf.h` for the packaged binary
- the patched `gcc.a` for `PSE84 + CM55 + hardfp + GCC_ARM + Debug`

The repository does not include emUSB core source code, export templates, build tools, or a private vendor source tree. The project-owned wrapper files in `proj_cm55` replace the original vendor template glue for:

- board driver hookup
- RTOS adapter functions
- USB log and panic output

## Hardware notes

- Set `BOOT SW` to `HIGH/ON`.
- Leave `J20` and `J21` unconnected.
- Use J8 for KitProg3 programming and UART.
- Use J30 as the USB device connector seen by the host PC.

## Expected runtime behavior

After `make program` or `make qprogram`:

1. Open the KitProg3 UART terminal at `115200 8N1`.
2. Reset or power-cycle the board if needed.
3. Confirm the startup banner appears.
4. Confirm the log contains `CDC class registered successfully` and `APP_LOG: USB Audio Device Connected`.
5. On Windows, confirm the board enumerates as a composite device that exposes:
   `Speakers`
   `Microphone Array`
   `USB Serial Device (COMx)`
   HID consumer control

The CDC channel is currently intended for firmware log output. It is not implemented as a general command shell or echo bridge.

## Audio validation

Use Audacity or another host audio tool:

1. Select the E84 USB playback endpoint as the speaker device.
2. Select the E84 USB recording endpoint as the microphone device.
3. Record from the on-board microphones.
4. Play back through the board speaker.
5. Use `USER BTN1` and `USER BTN2` to verify HID volume control events.

## Known scope limits

- only the `Debug` emUSB binary is packaged and validated in this repository
- only `GCC_ARM` is part of the public validation path
- this repository is prepared for ModusToolbox 3.7 and the E84 evaluation kit flow above

## Documentation

- **[ARCHITECTURE.md](ARCHITECTURE.md)** — USB composite device architecture, interface breakdown, how to verify the 6-interface count, and comparison to the official 4-interface version.
- **[VERIFICATION.md](VERIFICATION.md)** — Complete step-by-step validation checklist: build, flash, runtime logs, Windows enumeration, audio/HID/CDC functional tests, and troubleshooting.
- **[WHAT_YOU_CAN_DO.md](WHAT_YOU_CAN_DO.md)** — What you can and cannot modify without emUSB source code. Recommendations for extending audio, CDC, HID, or application logic.

## Licensing

Application source files in this repository follow the project licensing already provided in the repository root. The vendored emUSB binary package is redistributed here only as the minimal binary/interface payload required by this application. See `LICENSE` and `third_party/emusb-device/README.md` before reusing that payload outside this repository.