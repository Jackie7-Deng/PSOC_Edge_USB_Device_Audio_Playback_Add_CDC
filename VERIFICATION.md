# Complete Verification Checklist

This guide walks you through validating that the application has built, flashed, and enumerated correctly, and that all USB classes are working.

---

## Pre-Deployment Checklist

### Hardware Setup

- [ ] Board is powered and connected to PC through KitProg3 (J8)
- [ ] UART terminal application is open at `115200 8N1`
- [ ] USB device cable is connected to J30 (the device USB port, not the host port)
- [ ] `BOOT SW` is set to `HIGH/ON`
- [ ] J20 and J21 are **not** connected

### Software Setup

- [ ] ModusToolbox 3.7 is installed
- [ ] GNU Arm toolchain is in PATH or `CY_TOOLS_PATHS` is set correctly
- [ ] Repository is freshly cloned or checked out at expected commit

---

## Build Verification

### Run Build

```sh
cd /path/to/PSOC_Edge_USB_Device_Audio_Playback_Add_CDC
make clean
make getlibs
make build
```

### Check Build Output

- [ ] No `error:` lines in the output
- [ ] No `undefined reference` symbols (linker errors)
- [ ] Build completes with exit code **0**
- [ ] All three projects build successfully:
  - `proj_cm33_s`
  - `proj_cm33_ns`
  - `proj_cm55`
- [ ] Postbuild/signing/merge step completes without error
- [ ] Final hex image exists at `build/app_combined.hex`

### Understand the Output

The final build should report something like:

```
[PROJECT_COMPLETE] Application complete
  Secure core: proj_cm33_s
  Non-secure core: proj_cm33_ns
  Application core: proj_cm55
  Output: build/app_combined.hex
```

---

## Flash Verification

### Program the Board

```sh
make program
```

or

```sh
make qprogram
```

### Check Flash Output

- [ ] No timeout or connection error
- [ ] No verify failures
- [ ] Output ends with **exit code 0** or a success message like:
  ```
  Verifying...
  [SUCCESS] Programming complete
  ```
- [ ] Board resets automatically after programming

---

## Runtime Verification (UART Log)

### Check Startup

Open the UART terminal at `115200 8N1`. After power cycle or reset:

- [ ] Startup banner appears (e.g., "PSoC Edge Audio + CDC Device")
- [ ] No garbled output or repeated errors

Expected first lines:

```
[APP_LOG] PSoC Edge USB Audio + CDC Device starting...
[APP_LOG] Initializing USB device...
[APP_LOG] USBD_Init: OK
```

### Check USB Enumeration

- [ ] Log shows `USBD_Start: OK` or similar
- [ ] Log shows `CDC class registered successfully`
- [ ] Log shows `APP_LOG: USB Audio Device Connected` (when host detects device)

Example sequence:

```
[APP_LOG] Adding Audio class...
[APP_LOG] Adding HID class...
[APP_LOG] Adding CDC class...
[APP_LOG] CDC class registered successfully
[APP_LOG] Enabling IAD (Interface Association Descriptor)...
[APP_LOG] Starting USB device...
[APP_LOG] USBD_Start: OK
[APP_LOG] Waiting for USB configuration...
```

Then, after the host configures the device:

```
[APP_LOG] USB Audio Device Connected (USB_STAT_CONFIGURED)
```

### No Panic or Error

- [ ] No log line contains `PANIC`
- [ ] No line contains `ERROR: Too many interfaces`
- [ ] No line contains `malloc failed` or out-of-memory errors

---

## Windows Host Enumeration Verification

### Visual Check: Device Manager

1. Open **Device Manager** (`devmgmt.msc` or right-click Start → Device Manager).
2. Plug in the board or trigger the UART log entry `USB Audio Device Connected`.
3. Look for **PSOC Edge Audio + CDC Device** under "Universal Serial Bus devices".
4. Expand it.

**Expected child devices:**

- [ ] `Speakers` (UAC output/playback)
- [ ] `Microphone Array` (UAC input/recording)
- [ ] `HID-compliant consumer control device` (HID)
- [ ] `USB Serial Device (COMx)` (CDC virtual COM port)

Each should show a green checkmark ✓ with no warning triangles.

### Check Device Properties

Right-click on `PSOC Edge Audio + CDC Device` → Properties:

- [ ] **Status**: "This device is working properly"
- [ ] **Device Instance Path** shows something like `USB\VID_058B&PID_12FD\...`
- [ ] **Driver** lists the Microsoft class drivers (usbstor, usbser, hidusb, etc.)

### Check CDC Port Number

In Device Manager, look at `USB Serial Device (COMx)`:

- [ ] Note the **COM port number** (e.g., `COM6`)
- [ ] Open a serial terminal on that COM port at `115200 8N1`
- [ ] You should see the same UART log output (CDC is forwarding it from the board)

---

## USB Descriptor Verification (Advanced)

### Using USB Device Viewer (`usbview.exe`)

1. Run `C:\Windows\System32\usbview.exe`
2. Find **PSOC Edge Audio + CDC Device** in the list
3. Expand it and click on the device name
4. In the right pane, scroll to **Configuration Descriptor**

**Check for these interface descriptors:**

```
Interface Descriptor:
  bInterfaceNumber: 0x00  [Audio Control]
  ...

Interface Descriptor:
  bInterfaceNumber: 0x01  [Audio Streaming]
  ...

Interface Descriptor:
  bInterfaceNumber: 0x02  [HID Consumer Control]
  ...

Interface Descriptor:
  bInterfaceNumber: 0x03  [CDC Management]
  ...

Interface Descriptor:
  bInterfaceNumber: 0x04  [CDC Data]
  ...

Interface Descriptor:
  bInterfaceNumber: 0x05  [Reserved / Unused]
  ...
```

- [ ] Count of **6 interface descriptors** visible
- [ ] `bNumConfigurations: 1` (single config)
- [ ] No errors in descriptor parsing

### USB Endpoint Summary

The descriptors should show these endpoints (in addition to the default EP0):

| Endpoint | Type | Direction | Class | Purpose |
|----------|------|-----------|-------|---------|
| EP 1 | Interrupt | In | Audio/Synch | Feedback |
| EP 2 | Isochronous | Out | Audio | Speaker data |
| EP 3 | Isochronous | In | Audio | Mic data |
| EP 4 | Interrupt | In | HID | Button events |
| EP 5 | Interrupt | In | CDC | Mgmt events |
| EP 6 | Bulk | Out | CDC | Host → device |
| EP 7 | Bulk | In | CDC | Device → host |

---

## Functional Verification

### Audio Playback

1. Open Audacity or Windows Sound Settings
2. Set **PSOC Edge Audio + CDC Device → Speakers** as the default playback device
3. Play an audio file (should be heard in the real speaker on the board, or if loopback is enabled, recorded)

- [ ] Audio plays without crackling or dropout (for first 10 seconds at least)
- [ ] No error messages in UART log

### Audio Recording

1. Set **PSOC Edge Audio + CDC Device → Microphone Array** as the default recording device
2. Open Audacity: File → New → Record with that device
3. Press record and speak into the board's microphones for 5 seconds
4. Stop recording

- [ ] Audio data is captured (waveform visible in Audacity)
- [ ] No error messages in UART log
- [ ] Optional: playback the recording to verify clarity

### HID Volume Control

1. Connect a USB HID monitor tool (or just observe Windows volume changes)
2. Press **USER BTN1** on the board (should send HID volume up)
3. Press **USER BTN2** on the board (should send HID volume down)

- [ ] Windows volume slider moves or HID events logged
- [ ] No error messages in UART log

### CDC Virtual COM Port

1. Open PuTTY, TeraTerm, or any serial terminal
2. Connect to the **USB Serial Device (COMx)** from Device Manager
3. Set `115200 8N1`

- [ ] UART log output appears in the terminal (same as physical UART)
- [ ] Data is received at expected intervals (depends on log frequency)
- [ ] Optional: send data from the terminal to verify echo (if implemented)

---

## Troubleshooting Guide

### Build Fails with "Could not resolve dynamic variable"

**Symptom**: `Could not resolve a value for dynamic variable mtb_tools_path`

**Solution**:
```sh
export CY_TOOLS_DIR_3_X="/path/to/ModusToolbox/tools_3.7"
export CY_TOOLS_PATHS="$CY_TOOLS_DIR_3_X"
make build
```

### Device Does Not Enumerate (Not Visible in Device Manager)

1. Check UART log: does it say `USB Audio Device Connected`?
   - If NO: Board may not have reached `USBD_Start()`. Check for PANIC in logs.
   - If YES: Re-plug USB cable or try a different USB port on the host.

2. Check BOOT SW is set to HIGH/ON.

3. Verify USB cable is connected to J30 (the *device* USB port), not the host debug port.

### Device Enumerates but Missing CDC

**Symptom**: `USB Serial Device (COMx)` does not appear in Device Manager

1. Check UART log: does it show `CDC class registered successfully`?
   - If NO: CDC was not added. Check `audio_app.c` for `add_cdc()` call.
   - If YES: Windows driver issue. Try rebooting or unplugging for 10 seconds.

2. Verify `USBD_EnableIAD()` is called. Without it, Windows may not enumerate CDC correctly.

### Too Many Interfaces Error During Build

**Symptom**: No runtime error, but UART shows `PANIC: Too many interfaces (increase USB_MAX_NUM_IF)`

**Cause**: The prebuilt emUSB `gcc.a` is compiled with `USB_MAX_NUM_IF=4`, but the application tries to register 6+ interfaces.

**Solution**: You are seeing the patched version of this repo, which should have `USB_MAX_NUM_IF=6` already. If not:

1. Check `proj_cm55/include/USB_Conf.h` for `USB_MAX_NUM_IF`. It should be **6** or higher.
2. Verify you have the **patched emUSB binary** under `third_party/emusb-device/.../gcc.a` (not the original).
3. If you modified `USB_MAX_NUM_IF` locally but still see the panic, the prebuilt binary is out of date. You would need to rebuild emUSB (requires source code).

### Audio Has Distortion or Crackling

1. Check sample rate and format in `proj_cm55/source/audio_app.c`
2. Reduce **USB_NUM_EPS** or audio buffer sizes to lower CPU load
3. Ensure no higher-priority tasks are starving the audio thread

### CDC Log Does Not Appear

1. Verify COM port number in Device Manager
2. Check terminal baud rate is `115200`
3. Confirm parity/stop bits are `8N1`
4. Try unplugging and replugging the device

---

## Success Criteria

You have successfully deployed and validated this application when:

✅ Build completes with no errors  
✅ Flash completes with no verify failures  
✅ UART shows `USB Audio Device Connected`  
✅ Device Manager shows all 4 function nodes (Speakers, Mic, HID, COM port)  
✅ Audio playback and recording work without errors  
✅ CDC COM port receives UART logs  
✅ HID volume buttons respond  

Congratulations! Your composite USB device is ready.
