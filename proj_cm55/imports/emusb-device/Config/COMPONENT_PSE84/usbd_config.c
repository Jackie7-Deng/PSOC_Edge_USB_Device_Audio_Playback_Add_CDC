/*
 * Project-owned PSE84 USB device glue for the public binary-only emUSB package.
 * This file intentionally keeps only the board-specific driver hookup used by
 * the CM55 Audio + HID + CDC application.
 */

#include "USB.h"
#include "USB_HW_Infineon_PSOCE84.h"
#include "cy_pdl.h"

#define USBD_ISR_PRIO  (3U)
#define EP_BUFFER_SIZE (4096U)

CY_SECTION(".cy_socmem_data") static uint32_t usbd_memory_pool[EP_BUFFER_SIZE / 4U];

static void enable_usb_isr(USB_ISR_HANDLER *isr_handler)
{
    cy_stc_sysint_t usb_int_cfg = {
        .intrSrc = usbhs_interrupt_usbhsctrl_IRQn,
        .intrPriority = USBD_ISR_PRIO,
    };
    cy_en_sysint_status_t status = Cy_SysInt_Init(&usb_int_cfg, isr_handler);

    CY_ASSERT(CY_SYSINT_SUCCESS == status);
    NVIC_EnableIRQ(usbhs_interrupt_usbhsctrl_IRQn);
}

void USBD_X_Config(void)
{
    USBD_AddDriver(&USB_Driver_Infineon_PSOCE84);
    USBD_AssignMemory(usbd_memory_pool, sizeof(usbd_memory_pool));
    USBD_SetISREnableFunc(enable_usb_isr);
}

void USBD_X_EnableInterrupt(void)
{
    NVIC_EnableIRQ(usbhs_interrupt_usbhsctrl_IRQn);
}

void USBD_X_DisableInterrupt(void)
{
    NVIC_DisableIRQ(usbhs_interrupt_usbhsctrl_IRQn);
}
