
#define DBGTL_LOG_FILE_ENABLE       0

#include <string.h>

#include "stdint.h"
#include "stdbool.h"
#include "nordic_common.h"

#include "app_util.h"
#include "app_timer.h"

#include "main.h"
#include "dbgtl_log.h"

//////////////////////////////////////////////////////////////////////////
#define LED_ON()        P03 = 0
#define LED_OFF()       P03 = 1
#define LED_TOGGLE()    P03 = !P03

//////////////////////////////////////////////////////////////////////////
static app_timer_id_t s_ledTimerID;

//////////////////////////////////////////////////////////////////////////
static void LedTimerHandler( void )
{
    LED_TOGGLE();
}

void LedInit( void )
{
    P0DIR &= ~BIT_3; // P03 is output
    LED_ON();
    APP_ERROR_CHECK( app_timer_create( &s_ledTimerID, APP_TIMER_MODE_REPEATED, LedTimerHandler ) );
}

void LedOper( uint32_t u32LedOper )
{
    app_timer_stop( s_ledTimerID );
    switch( u32LedOper )
    {
    case 0x00000000:
        LED_ON();
        break;

    case 0xffffffff:
        LED_OFF();
        break;

    case 0xfffffffe:
        LED_TOGGLE();
        break;

    default:
        app_timer_start( s_ledTimerID, u32LedOper );
        break;
    }
}
