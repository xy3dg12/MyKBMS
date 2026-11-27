
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// chip
#include "nrf_gpio.h"
#include "nrf_gpiote.h"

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
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
static uint16                           s_u16LedBitMapScr;
#endif
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3     // tp板子有sta灯
static uint16                           s_u16LedBitMapSta;
#endif

static uint8                            s_u8LedStaPwr = 0;
static uint8                            s_u8LedStaCfg = 0;
static uint8                            s_u8LedStaCon = 0;
static uint8                            s_u8LedStaChg = 0;
static uint8                            s_u8LedStaLow = 0;
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
static uint8                            s_u8LedStaTpd = 0;
#endif

static uint8                            s_u8LedStateBitCnt;

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

//////////////////////////////////////////////////////////////////////////
static void leds_numcap_set( uint32 u32Sta )
{
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_TP3
    // 如果不使用CapPin，则用NumPin控制两个LED
    if( g_pstProductCfg->m_u8CapPin >= 0xf0 )
    {
        switch( u32Sta & 0x3 )
        {
        case 0:     // all off
            nrf_gpiote_unconfig( LED_NUMCAP_GPIOTE_CH );
            nrf_gpio_cfg_input( g_pstProductCfg->m_u8NumCapPin, NRF_GPIO_PIN_NOPULL );
            break;
        case 1:     // Num on
            nrf_gpiote_unconfig( LED_NUMCAP_GPIOTE_CH );
            nrf_gpio_pin_clear( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            break;
        case 2:     // Caps on
            nrf_gpiote_unconfig( LED_NUMCAP_GPIOTE_CH );
            nrf_gpio_pin_set( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            break;
        case 3:     // all on
            // 配置GPIO为TASK模式
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpiote_task_config( LED_NUMCAP_GPIOTE_CH,
                                    g_pstProductCfg->m_u8NumCapPin,
                                    NRF_GPIOTE_POLARITY_TOGGLE,
                                    NRF_GPIOTE_INITIAL_VALUE_LOW);
            break;
        default:
            break;
        }
    }
    else
#endif
    {   // num和cap分别控制
        switch( u32Sta & 0x3 )
        {
        case 0:     // all off
            nrf_gpio_pin_set   ( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_pin_set   ( g_pstProductCfg->m_u8CapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
            break;
        case 1:     // Num on
            nrf_gpio_pin_clear ( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_pin_set   ( g_pstProductCfg->m_u8CapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
            break;
        case 2:     // Caps on
            nrf_gpio_pin_set   ( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_u8CapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
            break;
        case 3:     // all on
            nrf_gpio_pin_clear ( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_u8CapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8NumCapPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8CapPin );
            break;
        default:
            break;
        }
    }
}

#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
static void led_scr_set( uint32 u32Sta )
{
    // 设置scr
    if( g_pstProductCfg->m_u8ScrPin < 31 )
    {
        if( u32Sta )
        {
            nrf_gpio_pin_clear ( g_pstProductCfg->m_u8ScrPin );
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8ScrPin );
        }
        else
        {
            nrf_gpio_cfg_input( g_pstProductCfg->m_u8ScrPin, NRF_GPIO_PIN_NOPULL );
        }
    }
}
#endif

#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3     // tp板子有sta灯
void led_sta_set( uint32 u32Sta )
{
    if( u32Sta )
    {
        nrf_gpio_pin_clear ( LED_STATE_PIN );
        nrf_gpio_cfg_output( LED_STATE_PIN );
    }
    else
    {
        nrf_gpio_cfg_input ( LED_STATE_PIN, NRF_GPIO_PIN_NOPULL );
    }
}
#endif

static void led_flash_timeout_handler( void )
{
    uint32 u32NumCapSta;

    // 设置num和cap
    u32NumCapSta =   ( s_u16LedBitMapNum & (1<<s_u8LedStateBitCnt) ? 1 : 0 )
                   | ( s_u16LedBitMapCap & (1<<s_u8LedStateBitCnt) ? 2 : 0 );
    leds_numcap_set( u32NumCapSta );

    // 设置scr
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
    led_scr_set( s_u16LedBitMapScr & (1<<s_u8LedStateBitCnt) );
#endif

    // 设置sta
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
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
#if BOARDTYPE_TP3
        case RADIO_MODE_URT:
            s_u16LedBitMapNum = 0xcccc;
            break;
#endif
        default:
            break;
        }

        return;
    }

#if BOARDTYPE_NONE  // 如果是none板子，且没有scr灯，则需num灯显示电池状态
    if( g_pstProductCfg->m_u8ScrPin > 30 )
    {
        // 是否充电模式，充电模式SCR慢闪
        if( s_u8LedStaChg != 0 )
        {
            s_u16LedBitMapNum = 0x71C7;
        }

        // 是否电量低，电量低num快闪
        if( s_u8LedStaLow != 0 )
        {
            s_u16LedBitMapNum = 0x5555;
            return;
        }
    }
#endif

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
#if BOARDTYPE_TP3
        case RADIO_MODE_URT:
            s_u16LedBitMapCap = 0xcccc;
            break;
#endif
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

#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
static void led_scr_update( void )
{
    // 如果有scr灯，则更新
    if( g_pstProductCfg->m_u8ScrPin < 31 )
    {
        // 是否关机模式
        switch( s_u8LedStaPwr )
        {
        case 1:
            s_u16LedBitMapScr = 0x0000;
            return;
        case 2:
            s_u16LedBitMapScr = 0xffff;
            return;

        case 0:
        default:
            break;
        }

        // 是否充电模式，充电模式SCR慢闪
        if( s_u8LedStaChg != 0 )
        {
            s_u16LedBitMapScr = 0x71C7;
            return;
        }

        // 是否电量低，电量低SCR快闪
        if( s_u8LedStaLow != 0 )
        {
            s_u16LedBitMapScr = 0x5555;
            return;
        }

        // 在配置模式或未连接模式SCR不显示正常模式
        if( s_u8LedStaCfg || s_u8LedStaCon )
        {
            s_u16LedBitMapScr = 0x0000;
            return;
        }

        // 正常模式，显示SCR状态
        if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8(2) )
        {
            s_u16LedBitMapScr = 0xffff;
        }
        else
        {
            s_u16LedBitMapScr = 0x0000;
        }
    }
}
#endif

#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3     // tp板子有sta灯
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
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    uint32_t err_code;
#endif

    // Create led flash timer.
    TimerTaskRegister( &s_stLedFashTimerTCB, led_flash_timeout_handler);

#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    if(    (g_pstProductCfg->m_u8CapPin   > 30)     // 没有专用cap led引脚，与num引脚共用
        || (g_pstProductCfg->m_u8BlPwmPin < 31) )   // 有bl pwm功能
    {
        // 分配PPI通道
        if( g_pstProductCfg->m_u8CapPin >= 0xf0 )
        {
            // 通道0连接至gpiote0，用于numcap
            err_code = sd_ppi_channel_assign(0,
                                             &(NRF_TIMER1->EVENTS_COMPARE[0]),
                                             &(NRF_GPIOTE->TASKS_OUT[0]));
            APP_ERROR_CHECK(err_code);
            err_code = sd_ppi_channel_enable_set(PPI_CHEN_CH0_Msk);
            APP_ERROR_CHECK(err_code);
        }
        if( g_pstProductCfg->m_u8BlPwmPin <  31 )
        {
            nrf_gpio_cfg_output( g_pstProductCfg->m_u8BlPwmPin );

            // 通道1连接至gpiote1，用于bl pwm置高
            err_code = sd_ppi_channel_assign(1,
                                             &(NRF_TIMER1->EVENTS_COMPARE[1]),
                                             &(NRF_GPIOTE->TASKS_OUT[1]));
            err_code = sd_ppi_channel_enable_set(PPI_CHEN_CH1_Msk);
            APP_ERROR_CHECK(err_code);

            // 通道2连接至gpiote0，，用于bl pwm置低
            APP_ERROR_CHECK(err_code);
            err_code = sd_ppi_channel_assign(2,
                                             &(NRF_TIMER1->EVENTS_COMPARE[2]),
                                             &(NRF_GPIOTE->TASKS_OUT[1]));
            APP_ERROR_CHECK(err_code);
            err_code = sd_ppi_channel_enable_set(PPI_CHEN_CH2_Msk);
            APP_ERROR_CHECK(err_code);
        }

        // 配置TIMER1，CC0频率61Hz
        NRF_TIMER1->MODE        = TIMER_MODE_MODE_Timer;
        NRF_TIMER1->BITMODE     = TIMER_BITMODE_BITMODE_08Bit << TIMER_BITMODE_BITMODE_Pos;
        NRF_TIMER1->SHORTS      = 0x00000000;   // 不清零不停止，循环计数
        NRF_TIMER1->PRESCALER   = 10;           // 8bit模式，1024分频，16MHz/256/1024 = 61Hz
        // Clears the timer, sets it to 0.
        NRF_TIMER1->TASKS_CLEAR = 1;
        // Load the initial values to TIMER1 CC registers.
        NRF_TIMER1->CC[0] = 0;
        NRF_TIMER1->CC[1] = 1;
        NRF_TIMER1->CC[2] = 2;
        // Start the timer.
        NRF_TIMER1->TASKS_START = 1;
    }
#endif

    // 恢复NumLock, CapsLock和ScrollLock
    leds_event( LED_EVENT_NUM,  ((g_pstRunstaVarl->m_u8LedNumCapScr) & BIT8(0)) );
    leds_event( LED_EVENT_CAPS, ((g_pstRunstaVarl->m_u8LedNumCapScr) & BIT8(1)) );
    leds_event( LED_EVENT_SCR,  ((g_pstRunstaVarl->m_u8LedNumCapScr) & BIT8(2)) );
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3     // tp板子有sta灯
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
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3     // tp板子有sta灯
    NRF_GPIO->PIN_CNF[LED_STATE_PIN] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
#endif

    NRF_GPIO->PIN_CNF[g_pstProductCfg->m_u8NumCapPin] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    if( g_pstProductCfg->m_u8CapPin < 31 )
    {   // num cap 分别引脚
        NRF_GPIO->PIN_CNF[g_pstProductCfg->m_u8CapPin] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    }
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_TP3
    else
    {   // num cap 共同引脚
        nrf_gpiote_unconfig( LED_NUMCAP_GPIOTE_CH );
        sd_ppi_channel_enable_clr(PPI_CHEN_CH0_Msk);
    }
#endif
    if( g_pstProductCfg->m_u8ScrPin < 31 )
    {
        NRF_GPIO->PIN_CNF[g_pstProductCfg->m_u8ScrPin] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    }

#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    NRF_TIMER1->TASKS_STOP = 1;
#endif
}

void led_start( void )
{
    led_flash_timeout_handler();                                // 立即执行一次，快速设置LED状态
    TimerTaskStart( &s_stLedFashTimerTCB, LED_FLASH_INTERVAL );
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

#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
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
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
    led_scr_update();
#endif
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3     // tp板子有sta灯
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
            led_flash_timeout_handler();  // 立即更新LED显示，不要清除s_u8LedStateBitCnt
            // 将低4位备份至高4位
            u8NumCapScrTmp &= 0x0f;
            u8NumCapScrTmp |= u8NumCapScrTmp<<4;
            g_pstRunstaVarl->m_u8LedNumCapScr = u8NumCapScrTmp;
        }
        break;
    case LED_EVENT_PWR:
        led_flash_timeout_handler();  // 立即更新LED显示，不要清除s_u8LedStateBitCnt
        break;

    case LED_EVENT_CFG:
    case LED_EVENT_CON:
    case LED_EVENT_BAT_CHARGE:
    case LED_EVENT_BAT_LOW:
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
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
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
        led_scr_set( 1 );
#endif
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
        led_sta_set( 1 );
#endif
    }
    else
    {
        leds_numcap_set( 0 );
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
        led_scr_set( 0 );
#endif
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
        led_sta_set( 0 );
#endif
    }
}

#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
void led_bl_set( uint8 u8Pwm )
{
    DBGTL_LOG_DEC( "led_bl_set", u8Pwm );

    if( g_pstProductCfg->m_u8BlPwmPin < 31 )
    {
        if( u8Pwm == 0 )
        {
            nrf_gpiote_unconfig( LED_BLPWM_GPIOTE_CH );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_u8BlPwmPin );
            if( g_pstProductCfg->m_u8CapPin < 31 )
            {   // num cap led 不需要timer，关闭省电
                NRF_TIMER1->TASKS_STOP = 1;
            }
        }
        else if( u8Pwm == 100 )
        {
            nrf_gpiote_unconfig( LED_BLPWM_GPIOTE_CH );
            nrf_gpio_pin_set   ( g_pstProductCfg->m_u8BlPwmPin );
            if( g_pstProductCfg->m_u8CapPin < 31 )
            {   // num cap led 不需要timer，关闭省电
                NRF_TIMER1->TASKS_STOP = 1;
            }
        }
        else if( u8Pwm < 100 )
        {
            // Stop the timer, and clear it.
            NRF_TIMER1->TASKS_STOP  = 1;
            NRF_TIMER1->TASKS_CLEAR = 1;
            // 链接gpiote
            nrf_gpiote_task_config( LED_BLPWM_GPIOTE_CH,
                                    g_pstProductCfg->m_u8BlPwmPin,
                                    NRF_GPIOTE_POLARITY_TOGGLE,
                                    NRF_GPIOTE_INITIAL_VALUE_LOW);
            NRF_TIMER1->CC[2] = u8Pwm * 2 + u8Pwm / 2;  // u8Pwm * 2.56
            // Start the timer.
            NRF_TIMER1->TASKS_START = 1;
        }
    }

#if BOARDTYPE_TP3
    uint8 au8SendBuf[2];
    if(    (g_pstProductCfg->m_u8BlPwmPin == 0xfe)
        && (g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_URT) )
    {
        au8SendBuf[0] = 0x41;
        au8SendBuf[1] = u8Pwm;
        XyUartCtSendRep( au8SendBuf, 2 );
    }
#endif
}
#endif
