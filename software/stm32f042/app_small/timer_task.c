
#include <stdint.h>
#include <string.h>
#include <stdbool.h>


#include "include/wttc_types.h"

// app
#include "main.h"
#include "app_scheduler.h"
#include "app_error.h"

//////////////////////////////////////////////////////////////////////////
static TIMER_TASK_TCB *s_pstFirstTCB = NULL;

//////////////////////////////////////////////////////////////////////////
void TimerTask_IRQHandler( void )
{
    TIMER_TASK_TCB *pstCurTCB;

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
                APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)pstCurTCB->m_pfnCallback ) );
            }
        }

        // 下一控制块
        pstCurTCB = pstCurTCB->m_pstNextTCB;
    }
}

//////////////////////////////////////////////////////////////////////////
void TimerTaskInit( void )
{
}

void TimerTaskDeinit( void )
{
}

void TimerTaskRegister( TIMER_TASK_TCB *pstTimerTaskTCB, void (*pfnCallback)( void ) )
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

void TimerTaskStart( TIMER_TASK_TCB *pstTimerTaskTCB, uint32_t u32PeriodMs )
{
    pstTimerTaskTCB->m_u32TickCnt  = 0;
    pstTimerTaskTCB->m_u32Period   = u32PeriodMs;
}

void TimerTaskStop( TIMER_TASK_TCB *pstTimerTaskTCB )
{
    pstTimerTaskTCB->m_u32TickCnt  = 0;
    pstTimerTaskTCB->m_u32Period   = TIMERTASK_PERIOD_STOP;
}
