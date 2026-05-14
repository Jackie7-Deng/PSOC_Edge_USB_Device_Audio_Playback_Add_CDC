# What You Can Do With This Repository

Since the emUSB source code is **not included** in this public repository, you cannot rebuild the emUSB library or change the compile-time limits. However, there is still a wide range of modifications and extensions you can make **within the current constraints**.

---

## ✅ What You CAN Do

### 1. Modify Audio Behavior

**Without rebuilding emUSB:**

- Change sample rates (e.g., 44.1 kHz ↔ 48 kHz) in `audio_app.c`
- Add alternate audio settings (multiple sample rate streams)
- Modify speaker/microphone buffer sizes in `audio_in.c` and `audio_out.c`
- Implement audio effects (volume normalization, noise gating, simple filters)
- Route audio through different on-board codecs or I2S peripherals
- Add recording to internal storage (SD card, QSPI flash)

**Files to modify:**
- `proj_cm55/source/audio_app.c`
- `proj_cm55/source/audio_in.c`
- `proj_cm55/source/audio_out.c`
- `proj_cm55/include/audio*.h`

---

### 2. Enhance CDC (Virtual COM Port)

**Currently**, CDC is log-only (firmware → host). You can extend it to:

- Implement **bidirectional communication**: read commands from the host, send responses back
- Create a **simple command shell** (e.g., "SET_VOLUME 50", "GET_STATUS")
- Send **structured telemetry** (JSON, binary format) back to the host
- Implement **firmware update over CDC** (if you add bootloader support)
- Use CDC as a **debug interface** for real-time parameter tuning

**Files to modify:**
- `proj_cm55/source/cdc_app.c` — add CDC_Read and command parsing
- `proj_cm55/include/cdc_app.h` — extend the CDC API
- `proj_cm55/source/audio_app.c` — integrate with CDC commands

**Example**:
```c
// In cdc_app_task():
uint8_t command[64];
uint32_t bytesRead = USBD_CDC_Read(usb_cdc_handle, command, sizeof(command), 1000);
if (bytesRead > 0) {
    if (strncmp((char*)command, "VOL_UP", 6) == 0) {
        current_volume += 5;
    }
    char response[] = "OK\n";
    USBD_CDC_Write(usb_cdc_handle, (uint8_t*)response, strlen(response));
}
```

---

### 3. Expand HID Functionality

**Currently**, HID only sends **consumer control** (volume up/down). You can add:

- **Keyboard input** (use existing IF 5, or modify IF 2 to a multi-report HID)
- **Mouse movement and buttons**
- **Custom HID reports** (game controllers, measurement devices, etc.)
- **Media controls** (play, pause, next track, mute)

**Important caveat**: Each new HID class or interface uses up the available interface budget (currently 6 total). The example already uses interfaces 0–4 (Audio 2 + HID 1 + CDC 2). Interface 5 is reserved.

- If you want **2 full HID functions** (e.g., keyboard + consumer control), you would hit interface 6. Any more requires rebuilding emUSB.

**Files to modify:**
- `proj_cm55/source/audio_app.c` — add second HID class registration
- Create `proj_cm55/source/hid_keyboard.c` — new HID keyboard task
- Create `proj_cm55/include/hid_keyboard.h` — keyboard API

---

### 4. Add Custom Board Support

- Integrate different **on-board sensors** (accelerometer, temperature, humidity) and stream data via CDC or HID
- Use **external audio codecs** instead of the built-in one (by modifying I2S glue)
- Connect **alternative microphones or speakers** (line-in, external USB audio interface)
- Add **real-time firmware monitoring** via UART/CDC (CPU load, memory usage)

**Files to modify:**
- `proj_cm55/source/main.c` — add new peripheral initialization
- `proj_cm55/include/audio_app.h` — extend audio interface

---

### 5. Change FreeRTOS Task Priorities and Timing

- Adjust **task scheduling** to optimize latency or throughput
- Change **USB task priority** relative to audio processing
- Implement **deterministic timing** for audio or control tasks
- Add or remove tasks as needed

**Files to modify:**
- `proj_cm55/source/audio_app.c` — task creation parameters
- `proj_cm55/source/cdc_app.c` — task priorities
- `proj_cm55/include/FreeRTOSConfig.h` — FreeRTOS configuration

---

### 6. Modify USB Device Strings and IDs

- Change **manufacturer and product strings** in `emusbdev_audio_config.c`
- Change **Vendor ID (VID) and Product ID (PID)** (if you have your own allocation)
- Add **serial number** reporting
- Customize **configuration string**

**Files to modify:**
- `proj_cm55/source/emusbdev_audio_config.c`

---

### 7. Implement Application Logic and State Machine

- Add a **complex application state machine** (e.g., audio recording mode, live streaming mode, etc.)
- Implement **button handling and LED feedback**
- Store configuration in **on-board QSPI flash** and restore on boot
- Add **wireless connectivity** (Bluetooth, WiFi) as a secondary transport
- Implement **over-the-air firmware updates** with rollback support

**Files to add/modify:**
- Create `proj_cm55/source/app_state.c` — state machine logic
- Create `proj_cm55/source/app_config.c` — config storage and retrieval
- Modify `proj_cm55/source/main.c` — integrate new modules

---

### 8. Port to Different PSoC Variants

With limitations:

- This repository is validated for **PSoC Edge E84** (CM55 on E84, which is HARDFP)
- If your target is **PSoC 6 (CM4 or CM0+)** or **PSoC 5**, you would need to:
  1. Change the BSP (`bsps/TARGET_APP_KIT_PSE84_EVAL_EPC2` → appropriate target)
  2. Possibly recompile emUSB for a different architecture (CM4 HARDFP, CM0+ SOFTFP, etc.)
  3. Modify audio codec and I2S drivers for the new board

This is **out of scope** for the current repository, but the application code itself (C files) is mostly portable.

---

## ⚠️ What You CANNOT Do (Without Rebuilding emUSB)

### 1. Add More Than 6 USB Interfaces

- The prebuilt `gcc.a` is compiled with `USB_MAX_NUM_IF=6`
- If you try to register interface 6, 7, or beyond, you will get:
  ```
  PANIC: Too many interfaces (increase USB_MAX_NUM_IF)
  ```
- **To fix this**, you would need the **emUSB source code** to rebuild the library with `USB_MAX_NUM_IF=8` (or higher)

### 2. Change emUSB Compile-Time Limits

These limits are baked into the prebuilt `gcc.a` and cannot be changed by editing `USB_Conf.h`:

- `USB_MAX_NUM_IF` — maximum interfaces
- `USB_MAX_NUM_COMPONENTS` — maximum USB function classes
- `USB_MAX_NUM_ALT_IF` — maximum alternate settings per interface
- `USB_NUM_EPS` — maximum endpoints
- `USB_EXTRA_EVENTS` — extra event slots

To change any of these, you need:
1. **emUSB source tree** (proprietary, requires license or internal access)
2. Ability to rebuild `gcc.a` with modified `USB_Conf.h`
3. Re-link your application against the new binary

### 3. Use Release or Other Toolchain Variants

This repository only includes the **Debug** binary for **GCC_ARM** on **CM55 HARDFP**:

```
third_party/emusb-device/.../COMPONENT_CM55/COMPONENT_HARDFP/TOOLCHAIN_GCC_ARM/CONFIG_Debug/gcc.a
```

If you need:
- **Release** config (smaller, faster)
- **IAR** or **Arm Compiler** toolchain
- **CM33** variant (E84's secure core)

You would need either:
1. Access to the emUSB source tree to rebuild
2. Or request precompiled binaries from Infineon/SEGGER

### 4. Use Advanced emUSB Features

emUSB has many advanced features that require source code to enable:

- **USB 2.0 High-Speed (HS)** operation
- **USB Power Delivery** (USB-PD)
- **Custom class implementations**
- **Bulk data streaming optimization**
- **DMA offload** for endpoints

These are out of scope for this repository.

---

## 🎯 Recommended Next Steps (By Difficulty)

### Level 1: Easy (No toolchain rebuild)

1. ✅ Change audio sample rate or speaker volume
2. ✅ Add a simple command parser to CDC (read host commands, send back responses)
3. ✅ Implement more HID consumer control events (mute, play/pause, next track)
4. ✅ Add LEDs for status indication (USB connected, audio active, error)

### Level 2: Moderate

1. Add real-time audio visualization (stream FFT data via CDC)
2. Implement audio recording to on-board QSPI flash
3. Add Bluetooth audio relay (receive audio from BT, forward to USB)
4. Implement firmware over-the-air updates via CDC
5. Create a configuration management system (store/restore settings)

### Level 3: Advanced

1. Add a second HID interface (keyboard) — careful with interface counting
2. Implement a full audio effects chain (EQ, reverb, compression)
3. Create a custom test/calibration mode with telemetry streaming
4. Integrate multiple audio codecs with dynamic switching
5. Develop a companion host application (GUI for parameter tuning)

### Level 4: Expert (Likely requires emUSB rebuild)

1. Add support for USB Audio Class 3.0 (requires new emUSB config)
2. Implement MIDI over USB (would need additional interfaces)
3. Add webcam support (USB Video Class — needs many endpoints/interfaces)
4. Integrate USB hub functionality
5. Support multiple device modes (one mode: audio, another mode: mass storage, etc.)

---

## 💡 Tips for Safe Modification

1. **Use version control**: Commit your changes to Git as you go
2. **Build incrementally**: Make small changes, rebuild, and test
3. **Use `make clean` liberally**: Avoid stale artifacts
4. **Check UART logs**: Most issues will show up here first
5. **Test on multiple host OSes**: Windows, Linux, macOS may enumerate differently
6. **Document your changes**: Add comments explaining why you modified something
7. **Keep the original files as backup**: Or use Git branches

---

## Questions You Might Have

**Q: Can I change the Vendor ID (VID) and Product ID (PID)?**  
A: Yes! See `proj_cm55/source/emusbdev_audio_config.c`. However, if you use a different VID/PID, you may need to provide custom Windows driver INF files or the device won't enumerate correctly.

**Q: Can I disable CDC and use those interfaces for something else?**  
A: Yes, but you would lose the virtual COM port. You could remove the `add_cdc()` call in `audio_app.c` and use interfaces 3–4 for something else (e.g., a second HID function). Be careful with interface counting.

**Q: Can I make this work on PSoC 6 instead of PSoC Edge?**  
A: Mostly yes, but you'd need to adapt the BSP, change the audio codec driver, and possibly obtain a different precompiled emUSB binary for the CM4 architecture.

**Q: What if I need more than 6 interfaces?**  
A: Contact Infineon/SEGGER to obtain the emUSB source code and rebuild with a higher `USB_MAX_NUM_IF` limit. Or wait for an updated precompiled binary.

---

## Summary

With this repository, you have **full flexibility** to:
- Modify application code (audio, HID, CDC, control logic)
- Add new peripherals and sensors
- Implement custom protocols and state machines
- Extend CDC to bidirectional communication
- Optimize for your specific use case

What you **cannot** do without the emUSB source is:
- Exceed 6 USB interfaces
- Change emUSB compile-time limits
- Use different toolchain/architecture variants of emUSB
- Rebuild emUSB with different features

For anything beyond the 6-interface limit or requiring emUSB rebuild, you'll need to engage with Infineon or SEGGER to obtain the proprietary source tree.
