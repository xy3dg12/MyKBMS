
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// ble
#include "ble_bas.h"

// chip
#include "nrf_delay.h"
#include "nrf_gpio.h"

// app_common
#include "app_uart.h"

// app
#include "main.h"
#include "hids.h"

//////////////////////////////////////////////////////////////////////////

#define BATTERY_LEVEL_MEAS_INTERVAL     (60*1000)

#define BATTERY_LEVEL_MEAS_PIN          6

#define HOTKEY_ADC_THRESHOLD            2000

//////////////////////////////////////////////////////////////////////////
static TIMER_TASK_TCB                   s_stPowerTimerTCB;

static uint32_t                         s_u16PwrOffTickCnt;
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3     // tp和mx板子才有小红点
static uint32_t                         s_u16TpPwrOffTickCnt;
#endif

#if BOARDTYPE_TP3
static bool                             s_bGpioTeReset;
#endif

       ble_bas_t                        m_bas;

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

//////////////////////////////////////////////////////////////////////////

uint32 bat_vol_read( void )
{
    uint8 u8AdcResult;
    uint32 u32BatVol;

#if BOARDTYPE_TP
    // 配置引脚为输入，没有上下拉，初始化ADC
    NRF_ADC->ENABLE   =  ADC_ENABLE_ENABLE_Enabled                          << ADC_ENABLE_ENABLE_Pos;
    NRF_ADC->CONFIG   = (ADC_CONFIG_RES_8bit                                << ADC_CONFIG_RES_Pos       )
                      | (ADC_CONFIG_INPSEL_AnalogInputOneThirdPrescaling    << ADC_CONFIG_INPSEL_Pos    )
                      | (ADC_CONFIG_REFSEL_VBG                              << ADC_CONFIG_REFSEL_Pos    )
                      | (ADC_CONFIG_PSEL_AnalogInput7                       << ADC_CONFIG_PSEL_Pos      )
                      | (ADC_CONFIG_EXTREFSEL_None                          << ADC_CONFIG_EXTREFSEL_Pos );
    // 读取AD结果
    nrf_delay_us( 10 );
    NRF_ADC->TASKS_START=1;
    nrf_delay_us( 1 );
    while( NRF_ADC->BUSY==1 )
    {
    }
    u8AdcResult = (uint8)(NRF_ADC->RESULT);
    // 关闭ADC
    NRF_ADC->ENABLE   =  ADC_ENABLE_ENABLE_Disabled                         << ADC_ENABLE_ENABLE_Pos;
    // 计算电池电压                     基准 芯片分压 外部分压
    u32BatVol = ((uint32)u8AdcResult * 1200UL * 3UL * 2UL) / 256UL;
#endif

#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    // 配置引脚为输入，没有上下拉，初始化ADC
    NRF_ADC->ENABLE   =  ADC_ENABLE_ENABLE_Enabled                          << ADC_ENABLE_ENABLE_Pos;
    NRF_ADC->CONFIG   = (ADC_CONFIG_RES_8bit                                << ADC_CONFIG_RES_Pos       )
                      | (ADC_CONFIG_INPSEL_SupplyOneThirdPrescaling         << ADC_CONFIG_INPSEL_Pos    )
                      | (ADC_CONFIG_REFSEL_VBG                              << ADC_CONFIG_REFSEL_Pos    )
                      | (ADC_CONFIG_PSEL_AnalogInput0                       << ADC_CONFIG_PSEL_Pos      )
                      | (ADC_CONFIG_EXTREFSEL_None                          << ADC_CONFIG_EXTREFSEL_Pos );
    // 读取AD结果
    nrf_delay_us( 10 );
    NRF_ADC->TASKS_START=1;
    nrf_delay_us( 1 );
    while( NRF_ADC->BUSY==1 )
    {
    }
    u8AdcResult = (uint8)(NRF_ADC->RESULT);
    // 关闭ADC
    NRF_ADC->ENABLE   =  ADC_ENABLE_ENABLE_Disabled                         << ADC_ENABLE_ENABLE_Pos;
    // 计算VCC电压                      基准 芯片分压
    u32BatVol = ((uint32)u8AdcResult * 1200UL * 3UL) / 256UL;
#endif

//     DBGTL_LOG_DEC( "Battery volt : ", u32BatVol );
    return u32BatVol;
}

/**@brief Function for handling the Battery measurement timer timeout.
 *
 * @details This function will be called each time the battery level measurement timer expires.
 *
 * @param[in]   p_context   Pointer used for passing some arbitrary information (context) from the
 *                          app_start_timer() call to the timeout handler.
 */
static void battery_level_meas_timeout_handler( void )
{
    uint32_t err_code;
    uint8_t  u8BatPercent;

    // 如果充电中则不自动断电
    if( chg_check() )
    {   // 充电中使用，不自动关闭系统和TP
        DBGTL_LOG_STR( "chg_check !!!", NULL );
        s_u16PwrOffTickCnt   = 0;
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3     // tp和mx板子才有小红点
        s_u16TpPwrOffTickCnt = 0;
#endif
    }

    // 系统自动断电计时器
    s_u16PwrOffTickCnt ++;
    DBGTL_LOG_DEC( "s_u16PwrOffTickCnt", s_u16PwrOffTickCnt );
    if( s_u16PwrOffTickCnt >= g_pstProductCfg->m_u16PwrOffTicks )
    {
        DBGTL_LOG_STR( "System power off !!!", NULL );
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3   // 除tp板子外，其他板子超时关机可由任意键唤醒
        if( !(g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_SPECKEYONONLY) )
        {   // 只能特定按键唤醒选项未选，则用任意键唤醒
            PowerOff( PWROFF_MODE_GPIO     | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY );
        }
        else
#endif
        {
            PowerOff( PWROFF_MODE_SPECWAKE | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY );
        }
    }

    // 小红点自动断电计时器
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3     // tp和mx板子才有小红点
    if(    (g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT)
        && (g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn)
        && (s_u16TpPwrOffTickCnt + 1     > g_pstProductCfg->m_u16TpPwrOffTicks) )
    {
        DBGTL_LOG_STR( "TP power off !!!", NULL );
        g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_TpPwrOn;
        TrackPointPwrOff();
    }
    else
    {
        s_u16TpPwrOffTickCnt ++;
        DBGTL_LOG_DEC( "s_u16TpPwrOffTickCnt", s_u16TpPwrOffTickCnt );
    }
#endif

    // 检测电池
    u8BatPercent = battery_check();
    // 蓝牙模式则更新BAS电池状态
    if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_BLE )
    {
        if( u8BatPercent <= 100 )
        {
            if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG) )
            {
                err_code = ble_bas_battery_level_update(&m_bas, u8BatPercent);
                if ((err_code != NRF_SUCCESS) &&
                    (err_code != NRF_ERROR_INVALID_STATE) &&
                    (err_code != BLE_ERROR_NO_TX_BUFFERS) &&
                    (err_code != BLE_ERROR_GATTS_SYS_ATTR_MISSING)
                )
                {
                    APP_ERROR_HANDLER(err_code);
                }
            }
        }
    }
}

//////////////////////////////////////////////////////////////////////////
/**@brief Function for initializing Battery Service.
 */
void bas_init( void )
{
    uint32_t       err_code;
    ble_bas_init_t bas_init_obj;

    // 初始化电池服务
    memset(&bas_init_obj, 0, sizeof(bas_init_obj));

    bas_init_obj.evt_handler          = NULL;
    bas_init_obj.support_notification = true;
    bas_init_obj.p_report_ref         = NULL;
    bas_init_obj.initial_batt_level   = 100;

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&bas_init_obj.battery_level_char_attr_md.cccd_write_perm);
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&bas_init_obj.battery_level_char_attr_md.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&bas_init_obj.battery_level_char_attr_md.write_perm);

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&bas_init_obj.battery_level_report_read_perm);

    err_code = ble_bas_init(&m_bas, &bas_init_obj);
    APP_ERROR_CHECK(err_code);
}

void battery_init( void )
{
#if BOARDTYPE_TP
    nrf_gpio_cfg_input( BATTERY_LEVEL_MEAS_PIN, NRF_GPIO_PIN_NOPULL );
    NRF_ADC->INTENCLR =  ADC_INTENCLR_END_Clear                             << ADC_INTENCLR_END_Pos;
#endif

    // Create battery timer.
    TimerTaskRegister(&s_stPowerTimerTCB, battery_level_meas_timeout_handler );
}

void battery_start( void )
{
    TimerTaskStart( &s_stPowerTimerTCB, BATTERY_LEVEL_MEAS_INTERVAL );
}

void battery_stop( void )
{
    TimerTaskStop( &s_stPowerTimerTCB );
}

uint8 battery_check( void )
{
    uint32   u32BatVol;
static    uint8    s_u8BatPercent = 100;
static    uint8    s_u8BatLowCnt  = 0;

    // 读取电池电压，单位mV
    u32BatVol = bat_vol_read();
//     DBGTL_LOG_DEC( "bat_vol_read", u32BatVol );

#if BOARDTYPE_TP    // TP板子检测的是实际电池电压
    // hotkey 按下
    if( u32BatVol < HOTKEY_ADC_THRESHOLD )
    {   // 本次检测无效，返回上次结果
        return s_u8BatPercent;
    }

    // 计算电池电量百分比
    if( u32BatVol > 4100 )
    {
        s_u8BatPercent = 100;
    }
    else if( u32BatVol > 4000 )
    {
        s_u8BatPercent = 80;
    }
    else if( u32BatVol > 3900 )
    {
        s_u8BatPercent = 60;
    }
    else if( u32BatVol > 3600 )
    {
        s_u8BatPercent = 40;
    }
    else if( u32BatVol > 3400 )
    {
        s_u8BatPercent = 20;
    }
    else
    {
        s_u8BatPercent = 5;
    }
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    if( u32BatVol > (g_pstProductCfg->m_u8BatLowVolt * 20) )
    {   // 电量正常
        s_u8BatPercent = 80;
    }
    else
    {   // 电量警告
        s_u8BatPercent = 15;
    }
#endif

    // 判断电池状态，设置LED。
    if( s_u8BatPercent > 20 )
    {   // 正常
        leds_event( LED_EVENT_BAT_LOW, 0 );
        s_u8BatLowCnt = 0;
    }
    else if( s_u8BatPercent > 10 )
    {   // 警告
        leds_event( LED_EVENT_BAT_LOW, 1 );
        s_u8BatLowCnt = 0;
    }
    else
    {   // 连续3次电池电量过低，则自动关机
        s_u8BatLowCnt ++;
        if( s_u8BatLowCnt > 2 )
        {   // 电量低关机只能特定键唤醒
            DBGTL_LOG_STR( "System power off !!!", "s_u8BatLowCnt" );
            PowerOff( PWROFF_MODE_SPECWAKE | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY );
        }
    }

    return s_u8BatPercent;
}

void PowerOffTickCntClear( void )
{
    s_u16PwrOffTickCnt = 0;
}

#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3     // tp和mx板子才有小红点
void PowerTpOffTickCntClear( void )
{
    s_u16TpPwrOffTickCnt = 0;
}
#endif

static void pwroff_rtc0_config(void)
{
    NRF_RTC0->PRESCALER = 4095;     // Set prescaler to a TICK of RTC_FREQUENCY. 8Hz.
    NRF_RTC0->CC[0]     = 3*8;      // 3 seconds.

    // Enable COMPARE0 event and COMPARE0 interrupt:
    NRF_RTC0->EVTENSET = RTC_EVTENSET_COMPARE0_Msk;
    NRF_RTC0->INTENSET = RTC_INTENSET_COMPARE0_Msk;

    NRF_RTC0->TASKS_START = 1;

    NVIC_EnableIRQ(RTC0_IRQn);      // Enable Interrupt for the RTC in the core.
}
static void pwroff_gpiote_config( void )
{
    int i;

    // 配置所有驱动pin为低
    for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
    {
        if( i < KEYBOARD_DRVSEN_MAXNUM )
        {
            nrf_gpio_cfg_output( g_pstProductCfg->m_au8DrvPinTbl[i] );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_au8DrvPinTbl[i] );
        }
        else
        {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
            nrf_gpio_cfg_output( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(i-KEYBOARD_DRVSEN_MAXNUM)-1] );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(i-KEYBOARD_DRVSEN_MAXNUM)-1] );
        }
    }

    // 配置所有感知pin感知低电平，当有任何按键按下后，CPU重启
    for( i=0; i<g_pstProductCfg->m_u8SenPinNum; i++ )
    {
        nrf_gpio_cfg_sense_input( g_pstProductCfg->m_au8SenPinTbl[i],
                                  NRF_GPIO_PIN_PULLUP,
                                  NRF_GPIO_PIN_SENSE_LOW);
    }
    // 配置Fn IO
    if( g_pstProductCfg->m_u8FnMode == KEYBOARD_FNMODE_IO )
    {
        nrf_gpio_cfg_sense_input( g_pstProductCfg->m_u8FnPinNumScanCode,
                                  NRF_GPIO_PIN_PULLUP,
                                  NRF_GPIO_PIN_SENSE_LOW);
    }

#if BOARDTYPE_TP3
    s_bGpioTeReset = 1;
#endif

    // Clear event.
    NRF_GPIOTE->EVENTS_PORT = 0;

    // 打开中断
    NVIC_EnableIRQ(GPIOTE_IRQn);
    NRF_GPIOTE->INTENSET  = GPIOTE_INTENSET_PORT_Set << GPIOTE_INTENSET_PORT_Pos;
}
void RTC0_IRQHandler( void )
{
    // Clear event.
    NRF_RTC0->EVENTS_COMPARE[0] = 0;
    NRF_RTC0->TASKS_STOP = 1;
    NRF_RTC0->EVTENCLR = RTC_EVTENSET_COMPARE0_Msk;
    NRF_RTC0->INTENCLR = RTC_INTENSET_COMPARE0_Msk;
    NVIC_DisableIRQ(RTC0_IRQn);      // Enable Interrupt for the RTC in the core.

    g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_RTC;
    SystemOffRestart();
}
#if BOARDTYPE_TP3
void GPIOTE_Reset( void )
{   // 三代TP板子红点用GPIOTE中断，用变量判断是否重启
    if( s_bGpioTeReset )
    {
#else
void GPIOTE_IRQHandler( void )
{   // 其它板子GPIOTE中断直接重启
    {
#endif
        // Clear event.
        NRF_GPIOTE->EVENTS_PORT = 0;
        NRF_GPIOTE->INTENCLR  = GPIOTE_INTENSET_PORT_Set << GPIOTE_INTENSET_PORT_Pos;
        NVIC_DisableIRQ(GPIOTE_IRQn);

        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_KEY;
        SystemOffRestart();
    }
}

void PowerOff( uint32 u32PwrOffMode )
{
    // 关闭各模块
    TimerTaskDeinit();
#if BOARDTYPE_MX | BOARDTYPE_MX60
    mx_bl_deinit();
#endif
    softdevice_handler_sd_disable();
    XyGzllDeinit();

    DBGTL_LOG_HEX( "PowerOff !!!", &u32PwrOffMode, sizeof(u32PwrOffMode) );
#if DBGTL_LOG_FILE_ENABLE
    nrf_delay_ms( 500 );
#endif

#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3     // tp板子控制mos管关闭下电
    // 先关闭TP电源
    TrackPointPwrOff();
#endif

    // 是否延时关闭
    if( u32PwrOffMode & PWROFF_MODE_LEDDELAY )
    {   // led全亮1秒钟
        leds_all_set( 1 );
        nrf_delay_ms( 1000 );
        leds_all_set( 0 );
    }

    // TP键盘关闭sta灯，防止低功耗后常亮
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
    if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_STALEDNOFLASH )
    {
        if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_STALEDOFF )
        {
            led_sta_set( 0 );
        }
        else
        {
            led_sta_set( 1 );
        }
    }
    else
    {
        led_sta_set( 0 );
    }
#endif

    // 是否关闭led和背光
    if(    (u32PwrOffMode & PWROFF_MODE_CLOSELEDBL)
        || !(g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_KeepLedOnSysoff) )
    {
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        // 关闭背光
        led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[0] );
#endif
        // 关闭LED
        leds_deinit();
    }

    // 是否等待所有按键抬起？
    if( u32PwrOffMode & PWROFF_MODE_WAITKEYUP )
    {
        KeyBoardWaitAllKeyUp();
    }

    // 最后关闭uart，用于打印信息
    app_uart_close( 0 );

//////////////////////////////////////////////////////////////////////////
    // 配置可以打开键盘的外设
#if BOARDTYPE_TP3
    // 三代TP板子配置通讯引脚拉低，且为高可以唤醒
    nrf_gpio_cfg_sense_input( UART_TRX_PIN_NUMBER,
                              NRF_GPIO_PIN_PULLDOWN,
                              NRF_GPIO_PIN_SENSE_HIGH);
#endif

    if( u32PwrOffMode & PWROFF_MODE_SPECWAKE )
    {
#if BOARDTYPE_TP     // tp板子控制mos管关闭下电
        // 无效ram中的配置
        memset( g_pstProductCfg, 0x00, sizeof(PRODUCT_CONFIG_T) );
        // 关闭总电源
        while( 1 )
        {
            nrf_gpio_cfg_output( POWER_CONTROL_PIN );
            nrf_gpio_pin_clear ( POWER_CONTROL_PIN );
        }
#endif

#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        uint32 u32DrvPin = 0xffffffff;
        uint32 u32SenPin = 0xffffffff;
        uint32 u32SpecKeyScanCode;

        u32SpecKeyScanCode = g_pstProductCfg->m_au8PwrOffKeyScancode[0];
        if( u32SpecKeyScanCode < KEYBOARD_KEY_MAXNUM )
        {   // 是有效扫描码，则只能用该按键唤醒
            if( u32SpecKeyScanCode >= (KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum) )
            {   // 直接接地按钮
                u32DrvPin = 0xffffffff;     // 不用驱动pin置低
                u32SenPin = u32SpecKeyScanCode - (KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum);
            }
            else if( u32SpecKeyScanCode < (g_pstProductCfg->m_u8DrvPinNum * g_pstProductCfg->m_u8SenPinNum) )
            {   // 在矩阵中
                u32DrvPin = u32SpecKeyScanCode % g_pstProductCfg->m_u8DrvPinNum;
                u32SenPin = u32SpecKeyScanCode / g_pstProductCfg->m_u8DrvPinNum;
            }
            else
            {   // 非法扫描码
                APP_ERROR_HANDLER( 0x8766 );
            }

            // 初始化驱动和感知pin为上拉
            SenPinInit();
            DrvPinInit();

            // 配置驱动pin为低
            if( u32DrvPin < g_pstProductCfg->m_u8DrvPinNum )
            {
                if( u32DrvPin < KEYBOARD_DRVSEN_MAXNUM )
                {
                    nrf_gpio_cfg_output( g_pstProductCfg->m_au8DrvPinTbl[u32DrvPin] );
                    nrf_gpio_pin_clear ( g_pstProductCfg->m_au8DrvPinTbl[u32DrvPin] );
                }
                else
                {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
                    nrf_gpio_cfg_output( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(u32DrvPin-KEYBOARD_DRVSEN_MAXNUM)-1] );
                    nrf_gpio_pin_clear ( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(u32DrvPin-KEYBOARD_DRVSEN_MAXNUM)-1] );
                }
            }
            // 配置感知pin低电平唤醒
            if( u32SenPin < g_pstProductCfg->m_u8SenPinNum )
            {
                nrf_gpio_cfg_sense_input( g_pstProductCfg->m_au8SenPinTbl[u32SenPin],
                                          NRF_GPIO_PIN_PULLUP,
                                          NRF_GPIO_PIN_SENSE_LOW);
            }
            else
            {
                APP_ERROR_HANDLER( 0x6432 );
            }

            // 进入SysOff模式，等待特定按键唤醒
            g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SPECKEY;    // 设置重启原因为SPECKEY，让应用程序重新加载配置和等待开机键释放
            SystemOff();
        }

        // 运行至此，表示没有配置特定按键唤醒，改为任意按键唤醒
        u32PwrOffMode |= PWROFF_MODE_GPIO;
#endif
    }
    // 配置IO，使用任意键唤醒
    if( u32PwrOffMode & PWROFF_MODE_GPIO )
    {
        pwroff_gpiote_config();
    }
    // 配置RTC唤醒，如果板子没有配置，必须RTC唤醒
    if( (u32PwrOffMode & PWROFF_MODE_RTC) || !CfgChkKbPinWritten() )
    {
        pwroff_rtc0_config();
    }
    else
    {   // 如果不用RTC唤醒，则直接进入SYSOFF模式，只能由按键唤醒重启
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_KEY;
        SystemOff();
    }

    // 配置低功耗时钟
    NRF_CLOCK->TASKS_HFCLKSTOP     = 1;                                                 // 停止HFCLK晶振，改用内部rc
    NRF_CLOCK->LFCLKSRC            = (CLOCK_LFCLKSRC_SRC_RC << CLOCK_LFCLKSRC_SRC_Pos); // 改用LFCLK为内部rc
    NRF_CLOCK->EVENTS_LFCLKSTARTED = 0;                                                 // 清除LFCLK事件
    NRF_CLOCK->TASKS_LFCLKSTART    = 1;                                                 // 启动LFCLK内部rc
    while (NRF_CLOCK->EVENTS_LFCLKSTARTED == 0);                                        // 等待LFCLK内部rc启动
    NRF_CLOCK->EVENTS_LFCLKSTARTED = 0;                                                 // 清除LFCLK事件

    // 等待中断
    while( 1 )
    {
        __WFE();
    }
}

#if BOARDTYPE_TP     // tp板子需要控制mos管导通上电
void TpPowerOn( void )
{
    nrf_gpio_cfg_output( POWER_CONTROL_PIN );
    nrf_gpio_pin_set   ( POWER_CONTROL_PIN );
}
#endif

bool chg_check( void )
{
    if( g_pstProductCfg->m_u8BatChgPin < 31 )
    {   // 有充电检测引脚
        nrf_gpio_cfg_input ( g_pstProductCfg->m_u8BatChgPin, NRF_GPIO_PIN_PULLUP );
        nrf_delay_us( 10 );
        return !nrf_gpio_pin_read( g_pstProductCfg->m_u8BatChgPin );
    }
    else
    {
        return false;
    }
}

#if BOARDTYPE_TP
uint8 TpGetFnSta( void )
{
    if( bat_vol_read() < HOTKEY_ADC_THRESHOLD )
    {
        return 1;
    }
    else
    {
        return 0;
    }
}
#endif
