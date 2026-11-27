
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice

// chip
#include "nrf_gpio.h"

// app_common

// app
#include "main.h"

//////////////////////////////////////////////////////////////////////////
#define LED_FLASH_INTERVAL              200

#define LED_NUMCAP_GPIOTE_CH            0
#define LED_BLPWM_GPIOTE_CH             1

//////////////////////////////////////////////////////////////////////////
static TIMER_TASK_TCB                   s_stLedFashTimerTCB;

static uint16                           s_u16LedBitMapNum;
static uint16                           s_u16LedBitMapCap;
#if BOARDTYPE_TP2     // tp板子有sta灯
static uint16                           s_u16LedBitMapSta;
#endif

static uint8                            s_u8LedStaPwr = 0;
static uint8                            s_u8LedStaCfg = 0;
static uint8                            s_u8LedStaCon = 0;
static uint8                            s_u8LedStaChg = 0;
static uint8                            s_u8LedStaLow = 0;
#if BOARDTYPE_TP2
static uint8                            s_u8LedStaTpd = 0;
#endif

static uint8                            s_u8LedStateBitCnt;

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

//////////////////////////////////////////////////////////////////////////
static void leds_numcap_set( uint32 u32Sta )
{
    // num和cap分别控制
    switch( u32Sta & 0x3 )
    {
    case 0:     // all off
//         nrf_gpio_pin_set   ( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_pin_set   ( g_pstProductCfg->m_u8CapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
        break;
    case 1:     // Num on
//         nrf_gpio_pin_clear ( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_pin_set   ( g_pstProductCfg->m_u8CapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
        break;
    case 2:     // Caps on
//         nrf_gpio_pin_set   ( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_pin_clear ( g_pstProductCfg->m_u8CapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
        break;
    case 3:     // all on
//         nrf_gpio_pin_clear ( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_pin_clear ( g_pstProductCfg->m_u8CapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
//         nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
        break;
    default:
        break;
    }
}

#if BOARDTYPE_TP2     // tp板子有sta灯
void led_sta_set( uint32 u32Sta )
{
    if( u32Sta )
    {
//         nrf_gpio_pin_clear ( LED_STATE_PIN );
//         nrf_gpio_cfg_output( LED_STATE_PIN );
    }
    else
    {
//         nrf_gpio_cfg_input ( LED_STATE_PIN, NRF_GPIO_PIN_NOPULL );
    }
}
#endif

static void led_flash_timeout_handler( void *pvContex )
{
    uint32 u32NumCapSta;

    // 设置num和cap
    u32NumCapSta =   ( s_u16LedBitMapNum & (1<<s_u8LedStateBitCnt) ? 1 : 0 )
                   | ( s_u16LedBitMapCap & (1<<s_u8LedStateBitCnt) ? 2 : 0 );
    leds_numcap_set( u32NumCapSta );

    // 设置scr

    // 设置sta
#if BOARDTYPE_TP2
    led_sta_set( s_u16LedBitMapSta & (1<<s_u8LedStateBitCnt) );
#endif

    // bitmap计数器，12个计数为一个循环 ( 200ms * 12 = 2.4s )
    s_u8LedStateBitCnt ++;
    if( s_u8LedStateBitCnt > 11 )
    {
        s_u8LedStateBitCnt = 0;
    }
}

//////////////////////////////////////////////////////////////////////////
// 更新led bitmap，从高优先级开始检查，检测到有效状态则更新bitmap后退出

static void led_num_update( void )
{
    int i;
    uint16 u16RfChLedBitMap;

    // 是否关机模式
    switch( s_u8LedStaPwr )
    {
    case 1: // 全灭
        s_u16LedBitMapNum = 0x0000;
        return;
    case 2: // 全亮
        s_u16LedBitMapNum = 0xffff;
        return;

    case 0: // 非关机模式
    default:
        break;
    }

    // 是否配置模式
    switch( s_u8LedStaCfg )
    {
    case 1: // 选择功能，num快闪
        s_u16LedBitMapNum = 0x5555;
        return;
    case 2: // 选择参数，cap快闪
        s_u16LedBitMapNum = 0x0000;
        return;

    case 0: // 非配置模式
    default:
        break;
    }

    // 是否未连接模式
    if( s_u8LedStaCon != 0 )
    {
        // 低4位为信道号，信道n闪(n+1)下。
        u16RfChLedBitMap = 0x0001;
        for( i=0; i<(s_u8LedStaCon&0x0f); i++ )
        {
            u16RfChLedBitMap  = u16RfChLedBitMap << 2;
            u16RfChLedBitMap |= 0x0001;
        }

        // 第654位表示无线模式，BLE闪num，GAZELL闪cap。第7位配对状态 。
        switch( (s_u8LedStaCon>>4) & 0x07 )
        {
        case RADIO_MODE_BLE:
            s_u16LedBitMapNum = u16RfChLedBitMap;
            break;
        case RADIO_MODE_GZL:
            if( s_u8LedStaCon & RFPAIRSTA_PAIRED )
            {
                s_u16LedBitMapNum = 0x0000;
            }
            else
            {
                s_u16LedBitMapNum = 0xffff;
            }
            break;
        case RADIO_MODE_USB:
            break;
        default:
            break;
        }

        return;
    }

    // 正常模式,设置num
    if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8(0) )
    {
        s_u16LedBitMapNum = 0xffff;
    }
    else
    {
        s_u16LedBitMapNum = 0x0000;
    }
}

static void led_cap_update( void )
{
    int i;
    uint16 u16RfChLedBitMap;

    // 是否关机模式
    switch( s_u8LedStaPwr )
    {
    case 1: // 全灭
        s_u16LedBitMapCap = 0x0000;
        return;
    case 2: // 全亮
        s_u16LedBitMapCap = 0xffff;
        return;

    case 0: // 非关机模式
    default:
        break;
    }

    // 是否配置模式
    switch( s_u8LedStaCfg )
    {
    case 1: // 选择功能，num快闪
        s_u16LedBitMapCap = 0x0000;
        return;
    case 2: // 选择参数，cap快闪
        s_u16LedBitMapCap = 0x5555;
        return;

    case 0: // 非配置模式
    default:
        break;
    }

    // 是否未连接模式
    if( s_u8LedStaCon != 0 )
    {
        // 低4位为信道号，信道n闪(n+1)下。
        u16RfChLedBitMap = 0x0001;
        for( i=0; i<(s_u8LedStaCon&0x0f); i++ )
        {
            u16RfChLedBitMap  = u16RfChLedBitMap << 2;
            u16RfChLedBitMap |= 0x0001;
        }

        // 第654位表示无线模式，BLE闪num，GAZELL闪cap。第7位配对状态 。
        switch( (s_u8LedStaCon>>4) & 0x07 )
        {
        case RADIO_MODE_BLE:
            if( s_u8LedStaCon & RFPAIRSTA_PAIRED )
            {
                s_u16LedBitMapCap = 0x0000;
            }
            else
            {
                s_u16LedBitMapCap = 0xffff;
            }
            break;
        case RADIO_MODE_GZL:
            s_u16LedBitMapCap = u16RfChLedBitMap;
            break;
        case RADIO_MODE_USB:
            break;
        default:
            break;
        }

        return;
    }

    // 正常模式,设置cap灯
    if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8(1) )
    {
        s_u16LedBitMapCap = 0xffff;
    }
    else
    {
        s_u16LedBitMapCap = 0x0000;
    }
}

#if BOARDTYPE_TP2     // tp板子有sta灯
static void led_sta_update( void )
{
    // 是否关机模式
    switch( s_u8LedStaPwr )
    {
    case 1:
        s_u16LedBitMapSta = 0x0000;
        return;
    case 2:
        s_u16LedBitMapSta = 0xffff;
        return;

    case 0:
    default:
        break;
    }

    // 是否充电模式
    if( s_u8LedStaChg != 0 )
    {
        s_u16LedBitMapSta = 0xffff;
        return;
    }

    // 是否电量低，电量低sta快闪
    if( s_u8LedStaLow != 0 )
    {
        s_u16LedBitMapSta = 0x5555;
        return;
    }

    // 在配置模式或未连接模式STA不显示正常模式
    if( s_u8LedStaCfg || s_u8LedStaCon )
    {
        s_u16LedBitMapSta = 0x0000;
        return;
    }
    // 是否是长灭模式
    if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_STALEDNOFLASH )
    {
        if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_STALEDOFF )
        {
            s_u16LedBitMapSta = 0x0000;
        }
        else
        {
            s_u16LedBitMapSta = 0xffff;
        }
        return;
    }
    // 正常模式
    switch( s_u8LedStaTpd )
    {
    case 0: // 小红点打开，闪两下
        s_u16LedBitMapSta = 0x0005;
        break;
    case 1: // 小红点关闭，闪一下
        s_u16LedBitMapSta = 0x0001;
        break;
    default:
        break;
    }
}
#endif

//////////////////////////////////////////////////////////////////////////
void leds_init( void )
{
    // Create led flash timer.
    TimerTaskRegister( &s_stLedFashTimerTCB, APP_TIMER_MODE_REPEATED, led_flash_timeout_handler);

    // 恢复NumLock, CapsLock和ScrollLock
    leds_event( LED_EVENT_NUM,  ((g_pstRunstaVarl->m_u8LedNumCapScr) & BIT8(0)) );
    leds_event( LED_EVENT_CAPS, ((g_pstRunstaVarl->m_u8LedNumCapScr) & BIT8(1)) );
    leds_event( LED_EVENT_SCR,  ((g_pstRunstaVarl->m_u8LedNumCapScr) & BIT8(2)) );
#if BOARDTYPE_TP2     // tp板子有sta灯
    // 是否是长灭模式
    if(    (g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_STALEDNOFLASH)
        && (g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_STALEDOFF)     )
    {   // 不闪烁且为长灭模式
        led_sta_set( 0 );
    }
    else
    {
        led_sta_set( 1 );
    }
#endif
}

void leds_deinit( void )
{
#if BOARDTYPE_TP2     // tp板子有sta灯
    NRF_GPIO->PIN_CNF[LED_STATE_PIN] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
#endif

    NRF_GPIO->PIN_CNF[g_pstProductCfg->m_u8NumCapPin] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    if( g_pstProductCfg->m_u8CapPin < 31 )
    {   // num cap 分别引脚
        NRF_GPIO->PIN_CNF[g_pstProductCfg->m_u8CapPin] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    }
    if( g_pstProductCfg->m_u8ScrPin < 31 )
    {
        NRF_GPIO->PIN_CNF[g_pstProductCfg->m_u8ScrPin] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    }
}

void led_start( void )
{
    led_flash_timeout_handler( NULL );                                // 立即执行一次，快速设置LED状态
    TimerTaskStart( &s_stLedFashTimerTCB, LED_FLASH_INTERVAL, NULL );
}

void led_stop( void )
{
    TimerTaskStop( &s_stLedFashTimerTCB );
}

void leds_event( uint32 u32Event, uint32 u32Val )
{
    uint8 u8NumCapScrTmp;

    DBGTL_LOG_FUN_ENABLE( 1 );

    DBGTL_LOG_HEX( "LED EVENT : ", &u32Event, sizeof(u32Event) );
    DBGTL_LOG_DEC( "LED VAL   : ", u32Val );

    u8NumCapScrTmp = g_pstRunstaVarl->m_u8LedNumCapScr;
    switch( u32Event )
    {
    case LED_EVENT_PWR:
        s_u8LedStaPwr = u32Val;
        break;

    case LED_EVENT_CFG:
        s_u8LedStaCfg = u32Val;
        break;

    case LED_EVENT_CON:
        s_u8LedStaCon = u32Val;
        break;

    case LED_EVENT_BAT_CHARGE:
        s_u8LedStaChg = u32Val;
        break;

#if BOARDTYPE_TP2
    case LED_EVENT_TPDOWN:
        s_u8LedStaTpd = u32Val;
        break;
#endif

    case LED_EVENT_BAT_LOW:
        s_u8LedStaLow = u32Val;
        break;

    case LED_EVENT_NUM:
        if( u32Val )
        {
            u8NumCapScrTmp |= BIT8( 0 );
        }
        else
        {
            u8NumCapScrTmp &= ~BIT8( 0 );
        }
        break;
    case LED_EVENT_CAPS:
        if( u32Val )
        {
            u8NumCapScrTmp |= BIT8( 1 );
        }
        else
        {
            u8NumCapScrTmp &= ~BIT8( 1 );
        }
        break;
    case LED_EVENT_SCR:
        if( u32Val )
        {
            u8NumCapScrTmp |= BIT8( 2 );
        }
        else
        {
            u8NumCapScrTmp &= ~BIT8( 2 );
        }
        break;

    default:
        break;
    }
    g_pstRunstaVarl->m_u8LedNumCapScr = u8NumCapScrTmp;

    // 更新显示bitmap
    led_num_update();
    led_cap_update();
#if BOARDTYPE_TP2     // tp板子有sta灯
    led_sta_update();
#endif
//     DBGTL_LOG_HEX( "s_u8LedStaPwr", &s_u8LedStaPwr , 1 );
    DBGTL_LOG_HEX( "s_u16LedBitMapNum", &s_u16LedBitMapNum, 2 );
    DBGTL_LOG_HEX( "s_u16LedBitMapCap", &s_u16LedBitMapCap, 2 );
//     DBGTL_LOG_HEX( "s_u16LedBitMapSta", &s_u16LedBitMapSta, 2 );

    // 根据需要是否立即更新led显示，为防止上电led闪烁，bat con等不要立即更新bitmap
    switch( u32Event )
    {
    case LED_EVENT_NUM:
    case LED_EVENT_CAPS:
    case LED_EVENT_SCR:
        // 高低4位是否一样，不一样则更新
        if( (u8NumCapScrTmp>>4) != (u8NumCapScrTmp&0x0f) )
        {
            led_flash_timeout_handler( NULL );  // 立即更新LED显示，不要清除s_u8LedStateBitCnt
            // 将低4位备份至高4位
            u8NumCapScrTmp &= 0x0f;
            u8NumCapScrTmp |= u8NumCapScrTmp<<4;
            g_pstRunstaVarl->m_u8LedNumCapScr = u8NumCapScrTmp;
        }
        break;
    case LED_EVENT_PWR:
        led_flash_timeout_handler( NULL );  // 立即更新LED显示，不要清除s_u8LedStateBitCnt
        break;

    case LED_EVENT_CFG:
    case LED_EVENT_CON:
    case LED_EVENT_BAT_CHARGE:
    case LED_EVENT_BAT_LOW:
#if BOARDTYPE_TP2
    case LED_EVENT_TPDOWN:
#endif
        break;

    default:
        APP_ERROR_HANDLER( 0x5432 );
        break;
    }

    DBGTL_LOG_FUN_RESTORE();
}

void leds_all_set( uint32_t u32Sta )
{
    if( u32Sta )
    {
        leds_numcap_set( 3 );
#if BOARDTYPE_TP2
        led_sta_set( 1 );
#endif
    }
    else
    {
        leds_numcap_set( 0 );
#if BOARDTYPE_TP2
        led_sta_set( 0 );
#endif
    }
}

#if BOARDTYPE_TP2
void led_bl_set( uint8 u8Pwm )
{
    DBGTL_LOG_DEC( "led_bl_set", u8Pwm );

    if( g_pstProductCfg->m_u8BlPwmPin < 31 )
    {
        if( u8Pwm == 0 )
        {
        }
        else if( u8Pwm == 100 )
        {
        }
        else if( u8Pwm < 100 )
        {
        }
    }
}
#endif
