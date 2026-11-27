
#define DBGTL_LOG_FILE_ENABLE       0

#include <string.h>

#include "stdint.h"
#include "stdbool.h"

#include "nrf24lu1p.h"

#include "nordic_common.h"

#include "app_error.h"
#include "app_util.h"
#include "app_scheduler.h"
#include "app_timer.h"

#include "hal_nrf.h"
#include "hal_uart.h"
#include "hal_usb.h"
#include "hal_usb_hid.h"
#include "hal_delay.h"

#include "dbgtl_log.h"

//////////////////////////////////////////////////////////////////////////
/**@brief Timer node type. The nodes will be used form a linked list of running timers. */
typedef struct
{
    uint8_t                     u8OptSta;                                   /**< Timer option and state. */
#define TIMER_OPTSTA_ONESHOT    BIT_0
#define TIMER_OPTSTA_START      BIT_4
    uint32_t                    next_timeout_ticks;                         // 本定时器下一超时系统ticks
    uint32_t                    ticks_periodic_interval;                    /**< Timer period (for repeating timers). */
    app_timer_timeout_handler_t p_timeout_handler;                          /**< Pointer to function to be executed when the timer expires. */
} timer_node_t;

//////////////////////////////////////////////////////////////////////////
static timer_node_t s_astTimerNode[TIMER_NUMS_MAX];
static uint8_t      s_u8CurTimers;

static uint32_t s_u32SysTicks;

static uint16_t s_u16Timer0ReloadVal;

//////////////////////////////////////////////////////////////////////////
static void app_tick_handler(void * p_event_data, uint16_t event_size)
{
    uint8_t  i;
    uint32_t u32SysTicks = uint32_decode( p_event_data );

//     DBGTL_LOG_DEC( "app_tick_handler", u32SysTicks );

    event_size = event_size;

    for( i=0; i<s_u8CurTimers; i++ )
    {
        if(     (s_astTimerNode[i].next_timeout_ticks == u32SysTicks) 
            &&  (s_astTimerNode[i].u8OptSta & TIMER_OPTSTA_START)      )
        {
            // 根据timer类型调整timer参数
            if( (s_astTimerNode[i].u8OptSta) & TIMER_OPTSTA_ONESHOT )
            {   // one shot, stop the timer
                (s_astTimerNode[i].u8OptSta) &= ~TIMER_OPTSTA_START;
            }
            else
            {
                // repeat, cal netx time out ticks
                s_astTimerNode[i].next_timeout_ticks = u32SysTicks + s_astTimerNode[i].ticks_periodic_interval;
                //DBGTL_LOG_DEC( "", 1 );
            }
            // 执行timer函数
            (s_astTimerNode[i].p_timeout_handler)();
        }
    }
}

T0_ISR()
{
    TH0 = s_u16Timer0ReloadVal >> 8;
    TL0 = s_u16Timer0ReloadVal & 0xff;

    s_u32SysTicks ++;
//    DBGTL_LOG_DEC( "T2_ISR", s_u32SysTicks );
    APP_ERROR_CHECK( app_sched_event_put( &s_u32SysTicks, sizeof(s_u32SysTicks), app_tick_handler ) );
}

//////////////////////////////////////////////////////////////////////////
uint8_t app_timer_init( void )
{
    memset( s_astTimerNode, 0x00, sizeof(s_astTimerNode) );
    s_u8CurTimers = 0;
    s_u32SysTicks = 0;

    TMOD &= 0xf0;
    TMOD |= 0x01;   // timer0 set to mode1, 16bit timer, cclk/12

    s_u16Timer0ReloadVal = 65535UL - (16UL*1000UL*1000UL / 12L) / TIMER_TICK_FRQ;   // Cclk = 16MHz
    TL0 = s_u16Timer0ReloadVal & 0xff;
    TH0 = s_u16Timer0ReloadVal >> 8;

    ET0 = 1;        // 允许timer0中断

    TR0 = 0;        // stop timer 0

    return NRF_SUCCESS;
}

void app_timer_init_start( void )
{
    TR0 = 1;        // start timer 0
}

uint8_t app_timer_create( app_timer_id_t *            p_timer_id,
                          app_timer_mode_t            mode,
                          app_timer_timeout_handler_t timeout_handler)
{
    if( s_u8CurTimers >= ARR_SIZE(s_astTimerNode) )
    {
        return NRF_ERROR_NO_MEM;
    }

    // 初始化找到的空node
    CRITICAL_REGION_ENTER();
    s_astTimerNode[s_u8CurTimers].p_timeout_handler = timeout_handler;
    s_astTimerNode[s_u8CurTimers].u8OptSta = 0x00;  // repeat mode and stop
    if( mode == APP_TIMER_MODE_SINGLE_SHOT )
    {
        s_astTimerNode[s_u8CurTimers].u8OptSta |= TIMER_OPTSTA_ONESHOT;
    }
    CRITICAL_REGION_EXIT();

    (*p_timer_id) = s_u8CurTimers;
    s_u8CurTimers ++;

    return NRF_SUCCESS;
}

uint8_t app_timer_start(app_timer_id_t timer_id, uint32_t timeout_ticks)
{
    CRITICAL_REGION_ENTER();
    s_astTimerNode[timer_id].next_timeout_ticks = s_u32SysTicks + timeout_ticks;
    s_astTimerNode[timer_id].ticks_periodic_interval = timeout_ticks;
    s_astTimerNode[timer_id].u8OptSta |= TIMER_OPTSTA_START;
    CRITICAL_REGION_EXIT();

    return NRF_SUCCESS;
}

uint8_t app_timer_stop(app_timer_id_t timer_id)
{
    CRITICAL_REGION_ENTER();
    s_astTimerNode[timer_id].u8OptSta &= ~TIMER_OPTSTA_START;
    CRITICAL_REGION_EXIT();

    return NRF_SUCCESS;
}

void  app_timer_cnt_get(uint32_t * p_ticks)
{
    CRITICAL_REGION_ENTER();
    *p_ticks = s_u32SysTicks;
    CRITICAL_REGION_EXIT();
}
