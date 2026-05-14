/******************************************************************************
* File Name   : cdc_app.c
*
* Description : This file contains the CDC application scaffolding that will
*               be integrated into the CM55 USB flow in a later phase.
*
* Note        : See README.md
*
*******************************************************************************
* (c) 2025-2026, Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
******************************************************************************/

/******************************************************************************
* Headers
*******************************************************************************/
#include "USB.h"
#include "USB_CDC.h"
#include "../include/cdc_app.h"
#include "rtos.h"
#include <string.h>

/*******************************************************************************
* Macros
*******************************************************************************/
#define CDC_APP_TASK_DELAY_MS                 (10u)
#define CDC_APP_DEFAULT_BAUD_RATE             (115200u)
#define CDC_APP_DEFAULT_DATA_BITS             (8u)
#define CDC_APP_DEFAULT_PARITY                (0u)
#define CDC_APP_DEFAULT_STOP_BITS             (0u)
#define CDC_APP_BULK_IN_INTERVAL              (0u)
#define CDC_APP_BULK_OUT_INTERVAL             (0u)
#define CDC_APP_INT_IN_INTERVAL               (64u)
#define CDC_APP_RX_BUFFER_SIZE                USB_HS_BULK_MAX_PACKET_SIZE
#define CDC_APP_TX_BUFFER_SIZE                USB_HS_BULK_MAX_PACKET_SIZE

/*******************************************************************************
* Function prototypes
*******************************************************************************/
static void cdc_app_load_default_state(void);
static void cdc_app_prepare_endpoint_config(void);
static void cdc_app_on_line_coding(USB_CDC_LINE_CODING *pLineCoding);
static void cdc_app_on_control_line_state(USB_CDC_CONTROL_LINE_STATE *pLineState);
static void cdc_app_on_break(unsigned breakDuration);
static void cdc_app_drop_pending_log(void);

/*******************************************************************************
* Global Variables
*******************************************************************************/
USB_CDC_HANDLE usb_cdc_handle = CDC_APP_INVALID_HANDLE;

static cdc_app_state_t cdc_app_state;
static U8 cdc_rx_buffer[CDC_APP_RX_BUFFER_SIZE];
static U8 cdc_tx_buffer[CDC_APP_TX_BUFFER_SIZE];
static USB_CDC_INIT_DATA cdc_init_data;
static USB_ADD_EP_INFO cdc_ep_bulk_in;
static USB_ADD_EP_INFO cdc_ep_bulk_out;
static USB_ADD_EP_INFO cdc_ep_int_in;
static volatile uint32_t cdc_tx_pending_bytes;

/*******************************************************************************
* Function Name: cdc_app_load_default_state
********************************************************************************
* Summary:
*  Initializes the CDC runtime state to a known default.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
static void cdc_app_load_default_state(void)
{
    memset(&cdc_app_state, 0, sizeof(cdc_app_state));
    cdc_app_state.line_coding.DTERate = CDC_APP_DEFAULT_BAUD_RATE;
    cdc_app_state.line_coding.CharFormat = CDC_APP_DEFAULT_STOP_BITS;
    cdc_app_state.line_coding.ParityType = CDC_APP_DEFAULT_PARITY;
    cdc_app_state.line_coding.DataBits = CDC_APP_DEFAULT_DATA_BITS;
}


/*******************************************************************************
* Function Name: cdc_app_prepare_endpoint_config
********************************************************************************
* Summary:
*  Prepares the endpoint descriptors that will be consumed during the Phase 4
*  USB class registration step.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
static void cdc_app_prepare_endpoint_config(void)
{
    memset(&cdc_init_data, 0, sizeof(cdc_init_data));
    memset(&cdc_ep_bulk_in, 0, sizeof(cdc_ep_bulk_in));
    memset(&cdc_ep_bulk_out, 0, sizeof(cdc_ep_bulk_out));
    memset(&cdc_ep_int_in, 0, sizeof(cdc_ep_int_in));

    cdc_ep_bulk_in.Flags = 0u;
    cdc_ep_bulk_in.InDir = USB_DIR_IN;
    cdc_ep_bulk_in.Interval = CDC_APP_BULK_IN_INTERVAL;
    cdc_ep_bulk_in.MaxPacketSize = USB_HS_BULK_MAX_PACKET_SIZE;
    cdc_ep_bulk_in.TransferType = USB_TRANSFER_TYPE_BULK;

    cdc_ep_bulk_out.Flags = 0u;
    cdc_ep_bulk_out.InDir = USB_DIR_OUT;
    cdc_ep_bulk_out.Interval = CDC_APP_BULK_OUT_INTERVAL;
    cdc_ep_bulk_out.MaxPacketSize = USB_HS_BULK_MAX_PACKET_SIZE;
    cdc_ep_bulk_out.TransferType = USB_TRANSFER_TYPE_BULK;

    cdc_ep_int_in.Flags = 0u;
    cdc_ep_int_in.InDir = USB_DIR_IN;
    cdc_ep_int_in.Interval = CDC_APP_INT_IN_INTERVAL;
    cdc_ep_int_in.MaxPacketSize = USB_HS_INT_MAX_PACKET_SIZE;
    cdc_ep_int_in.TransferType = USB_TRANSFER_TYPE_INT;

    cdc_init_data.EPIn = 0u;
    cdc_init_data.EPOut = 0u;
    cdc_init_data.EPInt = 0u;
}


/*******************************************************************************
* Function Name: cdc_app_on_line_coding
********************************************************************************
* Summary:
*  Callback scaffold for host line-coding updates.
*
* Parameters:
*  pLineCoding: New host-provided line-coding state.
*
* Return:
*  None
*
*******************************************************************************/
static void cdc_app_on_line_coding(USB_CDC_LINE_CODING *pLineCoding)
{
    if (NULL != pLineCoding)
    {
        cdc_app_state.line_coding = *pLineCoding;
    }
}


/*******************************************************************************
* Function Name: cdc_app_on_control_line_state
********************************************************************************
* Summary:
*  Callback scaffold for DTR/RTS transitions.
*
* Parameters:
*  pLineState: New host control-line state.
*
* Return:
*  None
*
*******************************************************************************/
static void cdc_app_on_control_line_state(USB_CDC_CONTROL_LINE_STATE *pLineState)
{
    bool was_host_open = cdc_app_state.host_open;

    if (NULL != pLineState)
    {
        cdc_app_state.control_line_state = *pLineState;
        cdc_app_state.host_open = (0u != pLineState->DTR);
        cdc_app_state.host_open_event = (!was_host_open && cdc_app_state.host_open);
        cdc_app_state.host_close_event = (was_host_open && !cdc_app_state.host_open);

        if (cdc_app_state.host_open_event)
        {
            cdc_app_log_write("CDC interface ready\r\n", strlen("CDC interface ready\r\n"));
        }

        if (!cdc_app_state.host_open)
        {
            cdc_app_drop_pending_log();
        }
    }
}


/*******************************************************************************
* Function Name: cdc_app_on_break
********************************************************************************
* Summary:
*  Callback scaffold for host break signaling.
*
* Parameters:
*  breakDuration: Host-provided break duration.
*
* Return:
*  None
*
*******************************************************************************/
static void cdc_app_on_break(unsigned breakDuration)
{
    cdc_app_state.break_duration = breakDuration;
    cdc_app_state.break_event_pending = true;
}


/*******************************************************************************
* Function Name: cdc_app_drop_pending_log
********************************************************************************
* Summary:
*  Drops any staged CDC log payload without blocking the caller.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
static void cdc_app_drop_pending_log(void)
{
    taskENTER_CRITICAL();
    cdc_tx_pending_bytes = 0u;
    taskEXIT_CRITICAL();
}


/*******************************************************************************
* Function Name: cdc_app_init
********************************************************************************
* Summary:
*  Initializes the CDC scaffolding state and staging buffers.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
void cdc_app_init(void)
{
    usb_cdc_handle = CDC_APP_INVALID_HANDLE;
    memset(cdc_rx_buffer, 0, sizeof(cdc_rx_buffer));
    memset(cdc_tx_buffer, 0, sizeof(cdc_tx_buffer));
    cdc_tx_pending_bytes = 0u;
    cdc_app_load_default_state();
    cdc_app_prepare_endpoint_config();
}


/*******************************************************************************
* Function Name: add_cdc
********************************************************************************
* Summary:
*  Placeholder for the future CDC class registration flow.
*
* Parameters:
*  None
*
* Return:
*  USB_CDC_HANDLE
*
*******************************************************************************/
USB_CDC_HANDLE add_cdc(void)
{
    cdc_app_init();

    cdc_init_data.EPIn = USBD_AddEPEx(&cdc_ep_bulk_in, NULL, 0u);
    cdc_init_data.EPOut = USBD_AddEPEx(&cdc_ep_bulk_out, cdc_rx_buffer, sizeof(cdc_rx_buffer));
    cdc_init_data.EPInt = USBD_AddEPEx(&cdc_ep_int_in, NULL, 0u);

    usb_cdc_handle = USBD_CDC_Add(&cdc_init_data);
    if (CDC_APP_INVALID_HANDLE != usb_cdc_handle)
    {
        USBD_CDC_SetOnLineCoding(usb_cdc_handle, cdc_app_on_line_coding);
        USBD_CDC_SetOnControlLineState(usb_cdc_handle, cdc_app_on_control_line_state);
        USBD_CDC_SetOnBreak(usb_cdc_handle, cdc_app_on_break);

        cdc_app_state.class_registered = true;
        cdc_app_state.callbacks_registered = true;
    }

    return usb_cdc_handle;
}


/*******************************************************************************
* Function Name: cdc_app_task
********************************************************************************
* Summary:
*  Placeholder task for CDC runtime processing.
*
* Parameters:
*  arg: User context, unused in the scaffolding stage.
*
* Return:
*  None
*
*******************************************************************************/
void cdc_app_task(void *arg)
{
    uint32_t pending_bytes;
    int write_status;

    (void)arg;

    for (;;)
    {
        if ((!cdc_app_state.class_registered) || (!cdc_app_state.host_open))
        {
            vTaskDelay(pdMS_TO_TICKS(CDC_APP_TASK_DELAY_MS));
            continue;
        }

        pending_bytes = cdc_tx_pending_bytes;
        if ((0u < pending_bytes) && (CDC_APP_INVALID_HANDLE != usb_cdc_handle) && (0 == USBD_CDC_TxIsPending(usb_cdc_handle)))
        {
            write_status = USBD_CDC_Write(usb_cdc_handle, cdc_tx_buffer, pending_bytes, 0);
            if (write_status == (int)pending_bytes)
            {
                cdc_app_drop_pending_log();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(CDC_APP_TASK_DELAY_MS));
    }
}


/*******************************************************************************
* Function Name: cdc_app_log_write
********************************************************************************
* Summary:
*  Stages log data for the future CDC log path.
*
* Parameters:
*  buffer: Source data pointer.
*  num_bytes: Number of bytes to stage.
*
* Return:
*  int
*
*******************************************************************************/
int cdc_app_log_write(const void *buffer, uint32_t num_bytes)
{
    uint32_t bytes_to_stage = num_bytes;

    if ((NULL == buffer) || (0u == num_bytes))
    {
        return 0;
    }

    if ((!cdc_app_state.class_registered) || (!cdc_app_state.host_open))
    {
        return 0;
    }

    if (bytes_to_stage > sizeof(cdc_tx_buffer))
    {
        bytes_to_stage = sizeof(cdc_tx_buffer);
    }

    taskENTER_CRITICAL();
    if (0u != cdc_tx_pending_bytes)
    {
        taskEXIT_CRITICAL();
        return 0;
    }

    memcpy(cdc_tx_buffer, buffer, bytes_to_stage);
    cdc_tx_pending_bytes = bytes_to_stage;
    taskEXIT_CRITICAL();

    return (int)bytes_to_stage;
}


/*******************************************************************************
* Function Name: cdc_app_get_state
********************************************************************************
* Summary:
*  Returns the CDC state object for later orchestration and diagnostics.
*
* Parameters:
*  None
*
* Return:
*  const cdc_app_state_t *
*
*******************************************************************************/
const cdc_app_state_t *cdc_app_get_state(void)
{
    return &cdc_app_state;
}


/*******************************************************************************
* Function Name: cdc_app_clear_events
********************************************************************************
* Summary:
*  Clears edge-triggered CDC state flags after they are consumed.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
void cdc_app_clear_events(void)
{
    cdc_app_state.break_event_pending = false;
    cdc_app_state.host_open_event = false;
    cdc_app_state.host_close_event = false;
}

/* [] END OF FILE */