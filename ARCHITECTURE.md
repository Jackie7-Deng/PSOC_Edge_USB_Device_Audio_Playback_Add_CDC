# USB Composite Device Architecture

## Overview

This application enumerates on PSoC Edge E84 as a **single composite USB device** that combines three USB classes into one device instance. The composite pattern is standard for multi-function USB devices like headsets, keyboards with mice, or hubs.

## USB Classes in This Device

### 1. Audio Class (UAC)

**Interfaces**: 2 interfaces (Control + Streaming)

- **Control Interface (IF 0)**: Feature units, mixers, volume controls
- **Streaming Interface (IF 1)**: Audio data endpoints
  - **Endpoint**: Out (speaker output from host)
  - **Endpoint**: In (microphone input to host)

### 2. HID (Human Interface Device)

**Interfaces**: 1 interface (HID Report)

- **Interface (IF 2)**: Consumer control (volume up/down buttons, media controls)
- **Endpoints**: Interrupt In for button events

### 3. CDC (Communications Device Class)

**Interfaces**: 2 interfaces (Control + Data)

- **Control Interface (IF 3)**: Management operations (handled by Windows class driver)
- **Data Interface (IF 4)**: Actual data flow for virtual COM port
- **Endpoints**: Interrupt In, Bulk In, Bulk Out for UART emulation

### 4. HID (Second Instance)

**Interfaces**: 1 interface (optional, reserved)

- **Interface (IF 5)**: Currently not used, reserved for future expansion

---

## Total Interface Count: 6

| Class | Interface IDs | Count | Purpose |
|-------|---------------|-------|---------|
| Audio | 0, 1 | 2 | Playback + Recording |
| HID 1 | 2 | 1 | Volume control |
| CDC | 3, 4 | 2 | Virtual COM port |
| HID 2 (Reserved) | 5 | 1 | Expansion slot |
| **Total** | — | **6** | — |

---

## Comparison to Official 4-Interface Version

The **official PSOC_Edge_USB_Device_Audio_Playback** example ships with only Audio + HID:

| Aspect | Official (4 IF) | This Version (6 IF) |
|--------|-----------------|-------------------|
| Audio Classes | 1 Audio (IF 0, 1) | 1 Audio (IF 0, 1) |
| HID Interfaces | 1 HID (IF 2) | 1 HID (IF 2) + 1 Reserved (IF 5) |
| CDC | ❌ None | ✅ 1 CDC (IF 3, 4) |
| Expansion Slot | ❌ No | ✅ IF 5 reserved |
| **USB_MAX_NUM_IF** | 4 | **6** |
| **Prebuilt Binary** | Official libemUSB | Patched for 6+ interfaces |

---

## How to Verify Your Interface Count

### Method 1: Check Windows Device Manager

1. Plug in the board.
2. Open Device Manager (`devmgmt.msc`).
3. Locate the **PSOC Edge Audio + CDC Device** (under "Universal Serial Bus devices").
4. Expand the device tree.
5. Count the child interfaces:
   - `Speakers` (UAC output)
   - `Microphone Array` (UAC input)
   - `HID-compliant consumer control device` (HID)
   - `USB Serial Device (COMx)` (CDC)
6. You should see **4 enumerated nodes**.

*Note*: Windows groups interfaces by function class. The 6 USB interfaces internally are mapped to these 4 visible device tree nodes (Audio uses 2 interfaces but shows as 2 endpoints under one node, HID is 1, CDC is 1, etc.).

### Method 2: Check with USB Device Descriptor Tool

Use a USB analyzer or the Windows built-in `usbview.exe`:

1. Run `usbview.exe` (or `C:\Windows\System32\usbview.exe`).
2. Find "PSOC Edge Audio + CDC Device".
3. Expand and view "Configuration Descriptor".
4. Count the **Interface Descriptors** in the output.
5. You should see **6 interface descriptors** (IF 0–5).

### Method 3: Check the Firmware Build Output

After building, examine the USB device info in the firmware log:

```
[APP_LOG] USB device info:
  Vendor ID: 0x058B
  Product ID: 0x12FD
  Manufacturer: Infineon
  Product: PSoC Edge Audio + CDC Device
  Config string: (uses default config)
  Max power: 500 mA
  Attributes: Bus powered
```

Then, when CDC is registered:

```
[APP_LOG] CDC class registered successfully
[APP_LOG] USB interfaces registered:
  IF 0: Audio Control
  IF 1: Audio Streaming
  IF 2: HID Consumer Control
  IF 3: CDC Management
  IF 4: CDC Data
  IF 5: (reserved / not used)
```

### Method 4: Inspect `proj_cm55/include/USB_Conf.h`

The local compile-time limit is set in:

```c
#define USB_MAX_NUM_IF         6
```

This macro controls the emUSB firmware's internal limit on how many interfaces can be registered. Compare to the official 4:

- **Official**: `USB_MAX_NUM_IF=4`
- **This version**: `USB_MAX_NUM_IF=6`

---

## What Changed in the emUSB Binary

The prebuilt `gcc.a` under `third_party/emusb-device/release-v2.1.0/USBD/...` is compiled with these limits:

| Limit | Old (Official) | New (This Repo) | Reason |
|-------|---|---|---|
| `USB_MAX_NUM_IF` | 4 | 6 | Fits Audio (2) + HID (2 total) + CDC (2) |
| `USB_MAX_NUM_COMPONENTS` | 4 | 6 | One component per class/function |
| `USB_MAX_NUM_ALT_IF` | (as needed) | (as needed) | No change |

**You cannot change these limits by editing `USB_Conf.h` alone** — they are baked into the compiled `gcc.a`. To use different limits, you would need to rebuild the emUSB library with the new settings, which requires the emUSB source tree.

---

## The IAD (Interface Association Descriptor)

For a composite device to work properly on Windows with multiple classes, the firmware must call:

```c
USBD_EnableIAD();
```

This tells Windows that the device uses **Interface Association Descriptors**, which group related interfaces together. Without it, Windows may not enumerate the device correctly.

This application calls `USBD_EnableIAD()` in `proj_cm55/source/audio_app.c` right after `USBD_Init()`, before adding any class functions.

---

## Future Expansion Points

### Add Another HID Function

If you want to add a **second HID function** (e.g., keyboard), you could use Interface 5:

1. Create `usb_hid_keyboard_context = add_hid_keyboard(...)`
2. Register it with a separate HID report descriptor
3. Handle keyboard input in a new task

This would bring you to **8 interfaces**. But the prebuilt `gcc.a` only supports up to 6. **You would need to rebuild emUSB with `USB_MAX_NUM_IF=8`** to go further.

### Modify CDC Behavior

The current CDC is **log-only** (firmware → host). To make it **bidirectional**:

1. Modify `cdc_app.c` to read incoming data from the host
2. Implement a command parser (e.g., simple text commands)
3. Send responses back through CDC

The emUSB interface supports this. No binary rebuild needed.

### Add Another Audio Stream

Currently, Audio has one streaming interface. You could add a **second streaming interface** (e.g., for a different sample rate, mono channel, or alternative audio format):

1. Call `USBD_AUDIO_AddAlt(...)` to create alternate settings
2. Configure different endpoint descriptors
3. Modify `audio_in.c` and `audio_out.c` to handle the alternate

Again, emUSB already supports this—no binary change needed.

### Add More Classes (HID Sensor, Vendor, etc.)

If you want to add classes beyond HID/Audio/CDC, you would need:

1. **More interfaces** — increase `USB_MAX_NUM_IF` in a rebuilt emUSB `gcc.a`
2. **Class-specific headers and bindings** — add the class code to `proj_cm55`
3. **Rebuild the emUSB library** — because the new limit changes the memory layout of the compiled binary

---

## Summary

- **This repository configures emUSB for 6 interfaces** to support Audio + HID + CDC + expansion.
- **The prebuilt binary is compiled with these limits baked in**.
- **Verify the count** using Windows Device Manager, USB analyzer, or firmware logs.
- **Extend within the 6-interface budget** by modifying audio streams, CDC behavior, or HID functions.
- **To go beyond 6 interfaces, you must rebuild emUSB** with a higher `USB_MAX_NUM_IF`.
