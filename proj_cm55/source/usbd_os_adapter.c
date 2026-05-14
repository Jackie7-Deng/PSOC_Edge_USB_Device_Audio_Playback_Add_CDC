/*
 * Project-owned RTOS adapter for the public binary-only emUSB package.
 * The public release targets the RTOS-aware CM55 application only.
 */

#include "USB.h"
#include "cy_pdl.h"
#include "cyabs_rtos.h"

#if defined(COMPONENT_FREERTOS)
#include "FreeRTOS.h"
#include "task.h"
#endif

#define USBD_NUM_ALL_EVENTS (USB_NUM_EPS + USB_EXTRA_EVENTS)
#define TRANSACT_CNT_EVENT_BITS_MASK (0x1U)

static uint32_t critical_section_count;
static volatile unsigned usbd_event_transact_cnt[USBD_NUM_ALL_EVENTS];
static cy_mutex_t critical_section_mutex;
static cy_event_t usbd_event[USBD_NUM_ALL_EVENTS];

#if USB_NUM_MUTEXES > 0
static cy_mutex_t mutex_list[USB_NUM_MUTEXES];
static uint32_t mutex_count;
#endif

void USB_OS_Init(void)
{
    cy_rslt_t result;

    critical_section_count = 0U;

    for (uint32_t index = 0U; index < USBD_NUM_ALL_EVENTS; ++index)
    {
        usbd_event_transact_cnt[index] = 0U;
        result = cy_rtos_event_init(&usbd_event[index]);
        CY_ASSERT(CY_RSLT_SUCCESS == result);
    }

    result = cy_rtos_init_mutex2(&critical_section_mutex, true);
    CY_ASSERT(CY_RSLT_SUCCESS == result);

#if USB_NUM_MUTEXES > 0
    mutex_count = 0U;
#endif
}

void USB_OS_DeInit(void)
{
    cy_rslt_t result;

    for (uint32_t index = 0U; index < USBD_NUM_ALL_EVENTS; ++index)
    {
        result = cy_rtos_event_deinit(&usbd_event[index]);
        CY_ASSERT(CY_RSLT_SUCCESS == result);
    }

    result = cy_rtos_deinit_mutex(&critical_section_mutex);
    CY_ASSERT(CY_RSLT_SUCCESS == result);
}

void USB_OS_Delay(int ms)
{
    cy_rslt_t result = cy_rtos_delay_milliseconds((cy_time_t)ms);

    CY_ASSERT(CY_RSLT_SUCCESS == result);
}

void USB_OS_DecRI(void)
{
    if (__get_IPSR() == 0U)
    {
        cy_rslt_t result = cy_rtos_get_mutex(&critical_section_mutex, CY_RTOS_NEVER_TIMEOUT);

        CY_ASSERT(CY_RSLT_SUCCESS == result);
        CY_ASSERT(critical_section_count != 0U);

        critical_section_count--;
        if (critical_section_count == 0U)
        {
            USBD_X_EnableInterrupt();
        }

        result = cy_rtos_set_mutex(&critical_section_mutex);
        CY_ASSERT(CY_RSLT_SUCCESS == result);
    }
}

void USB_OS_IncDI(void)
{
    if (__get_IPSR() == 0U)
    {
        cy_rslt_t result = cy_rtos_get_mutex(&critical_section_mutex, CY_RTOS_NEVER_TIMEOUT);

        CY_ASSERT(CY_RSLT_SUCCESS == result);

        if (critical_section_count == 0U)
        {
            USBD_X_DisableInterrupt();
        }
        critical_section_count++;

        result = cy_rtos_set_mutex(&critical_section_mutex);
        CY_ASSERT(CY_RSLT_SUCCESS == result);
    }
}

void USB_OS_Signal(unsigned ep_index, unsigned transact_count)
{
    cy_rslt_t result;
    uint32_t bits = TRANSACT_CNT_EVENT_BITS_MASK;

    usbd_event_transact_cnt[ep_index] = transact_count;
    result = cy_rtos_event_setbits(&usbd_event[ep_index], bits);
    CY_ASSERT(CY_RSLT_SUCCESS == result);

#if defined(COMPONENT_FREERTOS)
    portYIELD_FROM_ISR(pdTRUE);
#endif
}

void USB_OS_Wait(unsigned ep_index, unsigned transact_count)
{
    while (true)
    {
        uint32_t bits = TRANSACT_CNT_EVENT_BITS_MASK;
        cy_rslt_t result = cy_rtos_event_waitbits(
            &usbd_event[ep_index],
            &bits,
            true,
            false,
            CY_RTOS_NEVER_TIMEOUT);

        CY_ASSERT(CY_RSLT_SUCCESS == result);
        if (usbd_event_transact_cnt[ep_index] == transact_count)
        {
            break;
        }
    }
}

int USB_OS_WaitTimed(unsigned ep_index, unsigned ms, unsigned transact_count)
{
    while (true)
    {
        uint32_t bits = TRANSACT_CNT_EVENT_BITS_MASK;
        cy_rslt_t result = cy_rtos_event_waitbits(
            &usbd_event[ep_index],
            &bits,
            true,
            false,
            (cy_time_t)ms);

        CY_ASSERT((CY_RSLT_SUCCESS == result) || (CY_RTOS_TIMEOUT == result));
        if (result != CY_RSLT_SUCCESS)
        {
            return 1;
        }

        if (usbd_event_transact_cnt[ep_index] == transact_count)
        {
            return 0;
        }
    }
}

U32 USB_OS_GetTickCnt(void)
{
    cy_time_t time;
    cy_rslt_t result = cy_rtos_get_time(&time);

    CY_ASSERT(CY_RSLT_SUCCESS == result);
    return (U32)time;
}

#if USB_NUM_MUTEXES > 0
int USB_OS_MutexAlloc(void)
{
    if (mutex_count >= USB_NUM_MUTEXES)
    {
        return -1;
    }

    cy_rslt_t result = cy_rtos_init_mutex2(&mutex_list[mutex_count], true);

    CY_ASSERT(CY_RSLT_SUCCESS == result);
    return (int)mutex_count++;
}

void USB_OS_MutexFree(void)
{
    for (uint32_t index = 0U; index < mutex_count; ++index)
    {
        cy_rslt_t result = cy_rtos_deinit_mutex(&mutex_list[index]);

        CY_ASSERT(CY_RSLT_SUCCESS == result);
    }
    mutex_count = 0U;
}

void USB_OS_MutexLock(int index)
{
    cy_rslt_t result = cy_rtos_get_mutex(&mutex_list[index], CY_RTOS_NEVER_TIMEOUT);

    CY_ASSERT(CY_RSLT_SUCCESS == result);
}

void USB_OS_MutexUnlock(int index)
{
    cy_rslt_t result = cy_rtos_set_mutex(&mutex_list[index]);

    CY_ASSERT(CY_RSLT_SUCCESS == result);
}
#endif