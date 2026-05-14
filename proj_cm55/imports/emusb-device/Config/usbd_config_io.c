/*
 * Project-owned logging and panic glue for the public binary-only emUSB package.
 * This implementation is intentionally limited to the UART/retarget-io path used
 * by the CM55 Audio + HID + CDC application.
 */

#include <stdio.h>
#include <string.h>

#include "USB.h"
#include "cy_pdl.h"
#include "cyabs_rtos.h"

static void output_text(const char *text)
{
    if ((__get_IPSR() == 0U) && (text != NULL))
    {
        printf("%s", text);
    }
}

static char *write_unsigned(char *buffer, U32 value, int digits)
{
    unsigned base = 10U;
    unsigned divisor = 1U;

    while (((value / divisor) >= base) || (digits > 1))
    {
        digits--;
        divisor *= base;
    }

    do
    {
        unsigned current = value / divisor;
        value -= current * divisor;
        *buffer++ = (char)('0' + current);
        divisor /= base;
    } while (divisor != 0U);

    *buffer = '\0';
    return buffer;
}

static void output_prefix(void)
{
    char stamp[24];
    char *cursor = stamp;
    const char *thread_name = "Interrupt";
    cy_thread_t current_thread;

    cursor = write_unsigned(cursor, USB_OS_GetTickCnt() / 1000U, 0);
    *cursor++ = ':';
    cursor = write_unsigned(cursor, USB_OS_GetTickCnt() % 1000U, 3);
    *cursor++ = ' ';
    *cursor = '\0';
    output_text(stamp);

    if (__get_IPSR() == 0U)
    {
        if ((cy_rtos_thread_get_handle(&current_thread) == CY_RSLT_SUCCESS) &&
            (cy_rtos_thread_get_name(&current_thread, &thread_name) == CY_RSLT_SUCCESS) &&
            (thread_name != NULL))
        {
            output_text(thread_name);
        }
        else
        {
            output_text("UnknownTask");
        }
    }
    else
    {
        output_text(thread_name);
    }

    output_text(" - ");
}

void USB_OS_Panic(const char *error_message)
{
    char context[96];

    USB_OS_IncDI();
    snprintf(context,
             sizeof(context),
             "PANIC_CONTEXT: USB_MAX_NUM_IF=%u USB_MAX_NUM_ALT_IF=%u USB_MAX_NUM_IAD=%u\r\n",
             (unsigned)USB_MAX_NUM_IF,
             (unsigned)USB_MAX_NUM_ALT_IF,
             (unsigned)USB_MAX_NUM_IAD);
    output_text(context);
    output_text("PANIC: ");
    output_text(error_message != NULL ? error_message : "unknown");
    output_text("\r\n");

    for (;;)
    {
    }
}

void USB_X_Log(const char *text)
{
    USB_OS_IncDI();
    output_prefix();
    output_text(text);
    output_text("\r\n");
    USB_OS_DecRI();
}

void USB_X_Warn(const char *text)
{
    USB_OS_IncDI();
    output_prefix();
    output_text("*** Warning *** ");
    output_text(text);
    output_text("\r\n");
    USB_OS_DecRI();
}
