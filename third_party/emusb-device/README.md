# Vendored emUSB Package

This directory is the public, repository-local emUSB package used by `proj_cm55`.

It is intentionally limited to the minimum payload required by this application:

- interface headers used by the `proj_cm55` build
- `USBD/COMPONENT_PSE84/USB_HW_Infineon_PSOCE84.h`
- `USBD/COMPONENT_USBD_BASE/COMPONENT_PSE84/CONFIG_Debug/USB_Conf.h`
- `USBD/COMPONENT_USBD_BASE/COMPONENT_PSE84/CONFIG_Debug/COMPONENT_CM55/COMPONENT_HARDFP/TOOLCHAIN_GCC_ARM/gcc.a`

It does not include:

- emUSB core source files
- vendor build scripts or export templates
- a private `emusb-device` source tree
- non-validated toolchain or configuration variants

The project-owned wrapper sources under `proj_cm55` provide the board glue, RTOS adapter, and logging hooks required to use this binary package.

This directory is included so that a clean clone can run `make getlibs` for public dependencies and then `make build` without relying on a patched workspace-level `mtb_shared/emusb-device` copy.

Redistribute or reuse this payload only if you have the rights to do so for your own project context.