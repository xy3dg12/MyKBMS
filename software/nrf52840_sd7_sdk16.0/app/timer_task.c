
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"

#include "app_util_platform.h"

// app_common
#include "app_scheduler.h"
#include "app_error.h"

// app
#include "main.h"

//////////////////////////////////////////////////////////////////////////
static TIMER_TASK_TCB *s_pstFirstTCB = NULL;

//////////////////////////////////////////////////////////////////////////
static void scheduled_timeout_handler( void *p_event_data, uint16_t event_size )
{
    TIMER_TASK_TCB *pstCurTCB = p_event_data;

    pstCurTCB->m_pfnCallback( pstCurTCB->m_pvContex );
}

void RTC1_IRQHandler( void )
{
    TIMER_TASK_TCB *pstCurTCB;

    NRF_RTC1->EVENTS_TICK = 0;

    // 处理各控制块
    pstCurTCB = s_pstFirstTCB;
    while( pstCurTCB != NULL )
    {
        if( pstCurTCB->m_u32Period != TIMERTASK_PERIOD_STOP )
        {
            // 是否到达执行周期
            pstCurTCB->m_u32TickCnt ++;
            if( (pstCurTCB->m_u32TickCnt) >= (pstCurTCB->m_u32Period) )
            {   // 到达执行周期，清除tick计数，执行回调函数
                pstCurTCB->m_u32TickCnt = 0;
                APP_ERROR_CHECK( app_sched_event_put( pstCurTCB, sizeof(TIMER_TASK_TCB), scheduled_timeout_handler ) );
            }
        }

        // 下一控制块
        pstCurTCB = pstCurTCB->m_pstNextTCB;
    }
}

//////////////////////////////////////////////////////////////////////////
void TimerTaskInit( void )
{
    NRF_RTC1->PRESCALER = 32768 / 100;            // Set prescaler to a TICK of RTC_FREQUENCY. 100Hz.

    // Enable TICK interrupt:
    NRF_RTC1->INTENSET = RTC_EVTENSET_TICK_Enabled << RTC_EVTENSET_TICK_Pos;

    NRF_RTC1->TASKS_START = 1;

    NVIC_SetPriority( RTC1_IRQn, APP_IRQ_PRIORITY_LOW );
    NVIC_EnableIRQ  ( RTC1_IRQn);      // Enable Interrupt for the RTC in the core.
}

void TimerTaskDeinit( void )
{
    NVIC_DisableIRQ  ( RTC1_IRQn);      // Disable Interrupt for the RTC in the core.
    NRF_RTC1->TASKS_STOP = 1;
}

void TimerTaskRegister( TIMER_TASK_TCB *pstTimerTaskTCB, app_timer_mode_t mode, void (*pfnCallback)( void *pvContex ) )
{
    TIMER_TASK_TCB *pstCurTCB;

    // 将控制块添加到链表末尾
    if( s_pstFirstTCB == NULL )
    {   // 第一个控制块
        s_pstFirstTCB = pstTimerTaskTCB;
    }
    else
    {   // 不是第一个控制块
        // 找到链表末尾
        pstCurTCB = s_pstFirstTCB;
        while( pstCurTCB->m_pstNextTCB )
        {
            pstCurTCB = pstCurTCB->m_pstNextTCB;
        }
        // 添加此次控制块
        pstCurTCB->m_pstNextTCB = pstTimerTaskTCB;
    }

    // 初始化控制块
    pstTimerTaskTCB->m_pstNextTCB  = NULL;
    pstTimerTaskTCB->m_u32TickCnt  = 0;
    pstTimerTaskTCB->m_u32Period   = TIMERTASK_PERIOD_STOP;
    pstTimerTaskTCB->m_pfnCallback = pfnCallback;
}

void TimerTaskStart( TIMER_TASK_TCB *pstTimerTaskTCB, uint32_t u32PeriodMs, void *pvContex )
{
    pstTimerTaskTCB->m_u32TickCnt  = 0;
    pstTimerTaskTCB->m_u32Period   = u32PeriodMs / 10;
    pstTimerTaskTCB->m_pvContex    = pvContex;
}

void TimerTaskStop( TIMER_TASK_TCB *pstTimerTaskTCB )
{
    pstTimerTaskTCB->m_u32TickCnt  = 0;
    pstTimerTaskTCB->m_u32Period   = TIMERTASK_PERIOD_STOP;
}

