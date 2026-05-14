/******************************************************************************
* File Name   : cdc_app.h
*
* Description : This file contains the CDC application public interfaces and
*               state declarations.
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
#ifndef PSE84_CDC_APP_H
#define PSE84_CDC_APP_H

/*****************************************************************************
* Headers
*****************************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include "USB_CDC.h"

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/******************************************************************************
* Macros
******************************************************************************/
#define CDC_APP_INVALID_HANDLE                 (-1)

/******************************************************************************
* Types
******************************************************************************/
typedef struct
{
    USB_CDC_LINE_CODING          line_coding;
    USB_CDC_CONTROL_LINE_STATE   control_line_state;
    uint32_t                     break_duration;
    bool                         break_event_pending;
    bool                         class_registered;
    bool                         callbacks_registered;
    bool                         host_open;
    bool                         host_open_event;
    bool                         host_close_event;
} cdc_app_state_t;

/******************************************************************************
* Functions prototypes
******************************************************************************/
void cdc_app_init(void);
USB_CDC_HANDLE add_cdc(void);
void cdc_app_task(void *arg);
int cdc_app_log_write(const void *buffer, uint32_t num_bytes);
const cdc_app_state_t *cdc_app_get_state(void);
void cdc_app_clear_events(void);

extern USB_CDC_HANDLE usb_cdc_handle;

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* PSE84_CDC_APP_H */

/* [] END OF FILE */