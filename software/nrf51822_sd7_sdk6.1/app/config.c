
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// chip
#include "nrf_delay.h"

// app_common

// app
#include "main.h"
#include "hids.h"

//////////////////////////////////////////////////////////////////////////

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

static const uint16 sc_au16PwrOffTicks[] =
{
    15,     // 15 minutes
    30,     // 30 minutes
    45,     // 45 minutes
    60,     // 1 hour
    120,    // 2 hours
    180,    // 3 hours
    240,    // 4 hours
    300,    // 5 hours
    360,    // 6 hours
    0xffff, // no auto power off
};

static const int8 sc_ai8TpWheelSpeed[] =
{
    1, 2, 3, 4, 5, 7, 9, 12, 15
};

static const uint8 sc_au8TpMoveSpeed[] =
{
    0x63, 0x71, 0x7f, 0x8d, 0x93, 0xa9, 0xb7, 0xc5, 0xd3
};

// static const uint32 sc_au32TpBaudrate[] =
// {
//     14400,
// };

//////////////////////////////////////////////////////////////////////////
static void CfgParaInit( uint8 u8RstPinCfg )
{
    // 是否重置引脚配置
    if( u8RstPinCfg )
    {
        memset( g_pstProductCfg, 0xff, sizeof(PRODUCT_CONFIG_T) );

        // 初始化板子参数
        g_pstProductCfg->m_u8NumCapPin          = LED_NUMCAP_PIN;
        g_pstProductCfg->m_u8CapPin             = LED_CAP_PIN;
        g_pstProductCfg->m_u8ScrPin             = LED_SCR_PIN;
        g_pstProductCfg->m_u8BatLowVolt         = 0;                            // 电量低阀值默认0V
        g_pstProductCfg->m_u8BatChgPin          = CHG_STATE_PIN;
        g_pstProductCfg->m_u8BlPwmPin           = 0xff;
        g_pstProductCfg->m_u8DrvPinNum          = 0;
        g_pstProductCfg->m_u8SenPinNum          = 0;
        g_pstProductCfg->m_u8FnMode             = KEYBOARD_FNMODE_NONE;
        g_pstProductCfg->m_u8CfgPinVer          = CFG_VERSION;
    }

    // 初始化功能参数
    g_pstProductCfg->m_u8CfgVer             = CFG_VERSION;                      // 配置结构体版本
    g_pstProductCfg->m_u8BoardTypeCode      = GetBoardTypeCode();               // 硬件板子型号
    g_pstProductCfg->m_u16PwrOffTicks       = 60;                               // 自动关机时间
    g_pstProductCfg->m_u16TpPwrOffTicks     = 0xffff;                           // 不自动关闭小红点
    g_pstProductCfg->m_u16TpBaudrate        = 14400;                            // 小红点波特率
    g_pstProductCfg->m_i8WheelSpeed         = 7;                                // 滚动速度
    g_pstProductCfg->m_u8TpMoveSpeed        = 155;                              // 小红点移动速度
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_TpWheelEnable;        // 使能tp中键滚轮
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_TpMkBackspace;        // 使能tp中键双击模拟backspace
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_MsMkBackspace;        // 使能鼠标中模拟模拟backspace
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_KeepLedOnSysoff;     // SYSOFF后不点亮LED
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_WinkeyDisable;       // 使能win键
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_TpPwrOnPwrUp;         // 键盘上电时打开小红点
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_TpInvXY;             // 默认tp XY不取反
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_USBLOWPOWER;         // USB接收器模式下无按键是否进入低功耗状态
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_STALEDNOFLASH;       // 禁止正常模式下STA闪烁
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_STALEDOFF;           // STA不闪烁时长灭
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_TPSWAPFNCTRL;        // 不交换Fn和LCTRL
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_BlePairCode;         // 禁止蓝牙配对码(Win7下CSR协议栈需要)
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_SPECKEYONONLY;       // 禁止只能由特定按键开机
    strcpy( g_pstProductCfg->m_acBleName, "XY Keyboard" );                      // 蓝牙设备名称
#if BOARDTYPE_TP3
    g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_URT;                   // 默认有线usb模式
#else
    g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_GZL;                   // 默认usb接收器模式
#endif
    g_pstProductCfg->m_u8RadioCentralNum    = 0;                                // 信道0
    // 全部为广播地址
    memset( g_pstProductCfg->m_au8DongleAddrList, 0xff, sizeof(g_pstProductCfg->m_au8DongleAddrList) );

    // 初始化高端ram的静态变量
    g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_NumKeyEna;
    g_pstRunstaVarl->m_u8LedNumCapScr   = 0x00;
    g_pstRunstaVarl->m_u8RunSta0       |= CFG_RUNSTA_TpPwrOn;
    g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_BTCFG;
    g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_WinkeyDisable;
    g_pstRunstaVarl->m_u8CfgProcSta     = CFGPROC_STA_IDLE;
    g_pstRunstaVarl->m_u8CfgProcKeyCnt  = 0;
    g_pstRunstaVarl->m_u8RfChSelKeyCnt  = 0;
    g_pstRunstaVarl->m_u8CfgFunKey      = 0x00;
    g_pstRunstaVarl->m_u8BlPwmPtr       = 0;
    g_pstRunstaVarl->m_u16BootResRtcCnt = 0;
    g_pstRunstaVarl->m_u8CurKeyCodelayer= 0;

    // 由于此函数可能在CfgInit中调用，还没有初始化调度器，所以不能app_sched_event_put
    // 此函数不返回
    CfgWrite( NULL, 0 );
}

static void CfgSet( uint8 u8Fun, uint8 u8Para )
{
    uint8 u8ParaOffset;
    bool  bNeedWriteFlash = false;

    // 检查参数
    if( (u8Para<Keyboard_1) || (u8Para>Keyboard_0) )
    {
        if( (u8Para<Keypad_1) || (u8Para>Keypad_0) )
        {
            return;
        }
    }

    // 修改
    if( u8Para > Keypad_1 )
    {
        u8ParaOffset = u8Para - Keypad_1;
    }
    else
    {
        u8ParaOffset = u8Para - Keyboard_1;
    }
    // 由CfgWrite统一计算crc
    switch( u8Fun )
    {
    case Keyboard_F1:   // 自动关机时间
        if( u8ParaOffset < ARR_SIZE(sc_au16PwrOffTicks) )
        {
            g_pstProductCfg->m_u16PwrOffTicks = sc_au16PwrOffTicks[u8ParaOffset];
            bNeedWriteFlash = true;
        }
        break;

    case Keyboard_F2:   // 小红点自动关闭时间
        if( u8ParaOffset < ARR_SIZE(sc_au16PwrOffTicks) )
        {
            g_pstProductCfg->m_u16TpPwrOffTicks = sc_au16PwrOffTicks[u8ParaOffset];
            bNeedWriteFlash = true;
        }
        break;

    case Keyboard_F3:   // 上电链接主机
        switch( u8Para )
        {
        case Keyboard_1:
        case Keyboard_2:
        case Keyboard_3:
        case Keyboard_4:
            g_pstProductCfg->m_u8RadioMode = RADIO_MODE_BLE;
            g_pstProductCfg->m_u8RadioCentralNum = u8Para - Keyboard_1;
            bNeedWriteFlash = true;
            break;

        case Keyboard_5:
        case Keyboard_6:
        case Keyboard_7:
        case Keyboard_8:
            g_pstProductCfg->m_u8RadioMode = RADIO_MODE_GZL;
            g_pstProductCfg->m_u8RadioCentralNum = u8Para - Keyboard_5;
            bNeedWriteFlash = true;
            break;

        default:
            break;
        }
        break;

    case Keyboard_F4:   // 滚轮速度
        if( u8ParaOffset < ARR_SIZE(sc_ai8TpWheelSpeed) )
        {
            g_pstProductCfg->m_i8WheelSpeed  = sc_ai8TpWheelSpeed[u8ParaOffset];
            g_pstProductCfg->m_u8OptByte0   |= CFG_OPTBYTE_TpWheelEnable;     // 使能中间滚轮
        }
        else
        {
            g_pstProductCfg->m_u8OptByte0 &= ~CFG_OPTBYTE_TpWheelEnable;    // 禁止中间滚轮
        }
        bNeedWriteFlash = true;
        break;

    case Keyboard_F5:   // 使能鼠标中键模拟Backspace
        if( u8ParaOffset == 0 )
        {
            g_pstProductCfg->m_u8OptByte0 |= CFG_OPTBYTE_MsMkBackspace;     // 使能鼠标中间模拟backspace
        }
        else
        {
            g_pstProductCfg->m_u8OptByte0 &= ~CFG_OPTBYTE_MsMkBackspace;     // 禁止鼠标中间模拟backspace
        }
        bNeedWriteFlash = true;
        break;

    case Keyboard_F6:   // 小红点移动速度
        if( u8ParaOffset < ARR_SIZE(sc_au16PwrOffTicks) )
        {
            g_pstProductCfg->m_u8TpMoveSpeed = sc_au8TpMoveSpeed[u8ParaOffset];
            bNeedWriteFlash = true;
        }
        break;

    case Keyboard_r:    // 重置所有配置
        CfgParaInit( 0 );   // 此函数不返回
        break;

    // 以下选项需重启后执行
    case Keyboard_a:    // 清除所有配对信息
        if( u8Para == Keyboard_1 )
        {
            // 置重启标志
            g_pstRunstaVarl->m_u16BootKey = BOOTKEY_CLRA;
            // 重启
            SystemOffRestartLedFlash();
        }
        break;

    case Keyboard_s:    // 清除当前信道配对信息
        if( u8Para == Keyboard_1 )
        {
            // 置重启标志
            g_pstRunstaVarl->m_u16BootKey = BOOTKEY_CLRS;
            // 重启
            SystemOffRestartLedFlash();
        }
        break;

    case Keyboard_b:    // 启动到boot
        if( u8Para == Keyboard_1 )
        {
            // 置重启标志
            g_pstRunstaVarl->m_u16BootKey =
                ( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL ) ? BOOTKEY_ENBOOTGZL : BOOTKEY_ENBOOTBLE;
            // 重启
            SystemOffRestartLedFlash();
        }
        break;

    default:
        break;
    }

    // 写入新配置
    if( bNeedWriteFlash )
    {
        APP_ERROR_CHECK( app_sched_event_put( NULL, 0, CfgWrite ) );
    }
}

// 是有效信道则返回1(其实直接重启)，否则返回0
static int CfgSetRfCh( uint8 u8RfCh )
{
    // 先发送全部按键抬起，再改变无线模式和信道。
    KeyboardSendKey( 0x00, 0x00 );
    nrf_delay_ms( 5 );

    switch( u8RfCh )
    {
    case Keyboard_1:    // 数字键
    case Keyboard_2:
    case Keyboard_3:
    case Keyboard_4:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_BLE;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = u8RfCh - Keyboard_1;
        break;
    case Keyboard_5:
    case Keyboard_6:
    case Keyboard_7:
    case Keyboard_8:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = u8RfCh - Keyboard_5;
        memcpy( g_pstRunstaVarl->m_au8CurGzlAddr,
                g_pstProductCfg->m_au8DongleAddrList[g_pstRunstaVarl->m_u8CurRadioCentralNum],
                GZLL_ADDR_LEN );
        break;
#if BOARDTYPE_TP3
    case Keyboard_9:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_URT;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
        break;
#endif

    case Keypad_1:      // 小键盘
    case Keypad_2:
    case Keypad_3:
    case Keypad_4:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_BLE;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = u8RfCh - Keypad_1;
        break;
    case Keypad_5:
    case Keypad_6:
    case Keypad_7:
    case Keypad_8:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = u8RfCh - Keypad_5;
        memcpy( g_pstRunstaVarl->m_au8CurGzlAddr,
                g_pstProductCfg->m_au8DongleAddrList[g_pstRunstaVarl->m_u8CurRadioCentralNum],
                GZLL_ADDR_LEN );
        break;
#if BOARDTYPE_TP3
    case Keypad_9:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_URT;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
        break;
#endif

#if BOARDTYPE_MX60 | BOARDTYPE_MX602
    case Keyboard_F1:   // 功能键，用于MX60键盘
    case Keyboard_F2:
    case Keyboard_F3:
    case Keyboard_F4:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_BLE;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = u8RfCh - Keyboard_F1;
        break;
    case Keyboard_F5:
    case Keyboard_F6:
    case Keyboard_F7:
    case Keyboard_F8:
        g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = u8RfCh - Keyboard_F5;
        memcpy( g_pstRunstaVarl->m_au8CurGzlAddr,
                g_pstProductCfg->m_au8DongleAddrList[g_pstRunstaVarl->m_u8CurRadioCentralNum],
                GZLL_ADDR_LEN );
        break;
#endif

    case Keyboard_a:    // 清除所有配对信息
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_CLRA;
        break;

    case Keyboard_s:    // 清除当前信道配对信息
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_CLRS;
        break;

    case Keyboard_b:    // 启动到boot
        g_pstRunstaVarl->m_u16BootKey =
            ( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL ) ? BOOTKEY_ENBOOTGZL : BOOTKEY_ENBOOTBLE;
        break;

    case Keyboard_c:    // 启动到蓝牙配置模式
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_BTCFG;
        break;

    default:
        return 0;      // 不是有效信道
        // break;
    }

    // default没有返回，则重启
    SystemOffRestartLedFlash();

    return 1;
}

//////////////////////////////////////////////////////////////////////////
int CfgInit( void )
{
    PRODUCT_CONFIG_T  *pstProductCfg = (PRODUCT_CONFIG_T  *)FLASH_DATA_SYSCFG;
    uint32            u32Crc;

    if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_WRFLASH )
    {
        return 0;
    }

    // 检查FLASH中CRC是否正确
    u32Crc = Crc32( 0xffffffff, (uint8_t *)pstProductCfg, CFGCRC_LENGTH );
    u32Crc ^= 0xffffffff;
    if( u32Crc != pstProductCfg->m_u32CfgCrc )
    {   // 不正确，初始化默认配置
        DBGTL_LOG_STR( "CfgInit", "CRC error" );
        CfgParaInit( 1 );
        return -1;
    }

    // 检查参数合法性
    if(    (pstProductCfg->m_u8RadioMode != RADIO_MODE_BLE)
        && (pstProductCfg->m_u8RadioMode != RADIO_MODE_GZL)
#if BOARDTYPE_TP3
        && (pstProductCfg->m_u8RadioMode != RADIO_MODE_URT)
#endif
        )
    {   // 无线模式不对
        DBGTL_LOG_STR( "CfgInit", "m_u8RadioMode" );
        CfgParaInit( 1 );
        return -1;
    }
    if( pstProductCfg->m_u8RadioCentralNum >= RADIO_RFCH_NUM )
    {   // 无线信道不对
        DBGTL_LOG_STR( "CfgInit", "m_u8RadioCentralNum" );
        CfgParaInit( 1 );
        return -1;
    }

    if( (pstProductCfg->m_u8NumCapPin > 30) && (pstProductCfg->m_u8NumCapPin != 0xff) )
    {   // led引脚不对
        DBGTL_LOG_STR( "CfgInit", "m_u8NumCapPin" );
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8CapPin > 30) && (pstProductCfg->m_u8CapPin < 0xf0) )
    {   // led引脚不对
        DBGTL_LOG_STR( "CfgInit", "m_u8CapPin" );
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8ScrPin > 30) && (pstProductCfg->m_u8ScrPin != 0xff) )
    {   // led引脚不对
        DBGTL_LOG_STR( "CfgInit", "m_u8ScrPin" );
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8BatChgPin > 30) && (pstProductCfg->m_u8BatChgPin != 0xff) )
    {   // 电池充电检测引脚不对
        DBGTL_LOG_STR( "CfgInit", "m_u8BatChgPin" );
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8BlPwmPin > 30) && (pstProductCfg->m_u8BlPwmPin < 0xf0) )
    {   // 背光控制引脚不对
        DBGTL_LOG_STR( "CfgInit", "m_u8BlPwmPin" );
        CfgParaInit( 1 );
        return -1;
    }

    if( (pstProductCfg->m_u8DrvPinNum + pstProductCfg->m_u8SenPinNum) > (KEYBOARD_DRVSEN_MAXNUM + KEYBOARD_DRVSEN_MAXNUM) )
    {   // 驱动引脚数量不对
        DBGTL_LOG_STR( "CfgInit", "m_u8DrvPinNum + m_u8SenPinNum" );
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8DrvPinNum * pstProductCfg->m_u8SenPinNum) > KEYBOARD_KEY_MAXNUM )
    {   // 感知引脚数量不对
        DBGTL_LOG_STR( "CfgInit", "m_u8DrvPinNum * m_u8SenPinNum" );
        CfgParaInit( 1 );
        return -1;
    }

    if( (pstProductCfg->m_u8FnMode > KEYBOARD_FNMODE_ARRAY) && (pstProductCfg->m_u8FnMode != KEYBOARD_FNMODE_NONE) )
    {   // 电池检测引脚不对
        DBGTL_LOG_STR( "CfgInit", "m_u8FnMode" );
        CfgParaInit( 1 );
        return -1;
    }

    // 正确，从flash中拷贝到高端ram
    DBGTL_LOG_STR( "CfgInit", "ok" );
    memcpy( g_pstProductCfg, (uint8_t *)pstProductCfg, sizeof(PRODUCT_CONFIG_T) );

    return 0;
}

// 是有效快捷配置则返回1(键盘模块不再继续处理按键)，否则返回0
int CfgProc( uint8 *pu8Keys, uint8 u8FnKey )
{
    int iRet = 0;

    DBGTL_LOG_FUN_ENABLE( 1 );

    DBGTL_LOG_HEX( "CfgProc", pu8Keys, 3 );

    // 只处理有效按键
    if( pu8Keys[2] == Keyboard_NULL )
    {
        return 0;
    }

    // 快速选择主机?
    switch( g_pstProductCfg->m_au8RfChSelMode )
    {
    case RFCHSEL_MODE_FN:
        if( u8FnKey )
        {   // 如果是有效数字则选择新信道并重启，否则无效果
            iRet = CfgSetRfCh( pu8Keys[2] );
        }
        break;
    case RFCHSEL_MODE_CTRL:
        if( pu8Keys[0] == g_pstProductCfg->m_au8RfChSelCtrlKeycode )
        {   // 如果是有效数字则选择新信道并重启，否则无效果
            iRet = CfgSetRfCh( pu8Keys[2] );
        }
        break;
    case RFCHSEL_MODE_FNCTRL:
        if( u8FnKey && (pu8Keys[0] == g_pstProductCfg->m_au8RfChSelCtrlKeycode) )
        {   // 如果是有效数字则选择新信道并重启，否则无效果
            iRet = CfgSetRfCh( pu8Keys[2] );
        }
        break;
    default:
        break;
    }

    // 有按键按下
    switch( g_pstRunstaVarl->m_u8CfgProcSta )
    {
    case CFGPROC_STA_IDLE:
        if( pu8Keys[2] == g_pstProductCfg->m_u8CfgKeycode )
        {   // 按6次 键进入配置模式
            g_pstRunstaVarl->m_u8CfgProcKeyCnt ++;
            if( g_pstRunstaVarl->m_u8CfgProcKeyCnt > 5 )
            {
                DBGTL_LOG_DEC( "m_u8CfgProcKeyCnt", g_pstRunstaVarl->m_u8CfgProcKeyCnt );
                g_pstRunstaVarl->m_u8CfgProcSta = CFGPROC_STA_FUN;
                leds_event( LED_EVENT_CFG, 1 ); // 选择功能
                iRet = 1;
            }
        }
        else if( pu8Keys[2] == g_pstProductCfg->m_u8RfsKeycode )
        {   // 按3次 键进入选择RF通道模式
            g_pstRunstaVarl->m_u8RfChSelKeyCnt ++;
            if( g_pstRunstaVarl->m_u8RfChSelKeyCnt > 2 )
            {
                DBGTL_LOG_DEC( "m_u8RfChSelKeyCnt", g_pstRunstaVarl->m_u8RfChSelKeyCnt );
                g_pstRunstaVarl->m_u8CfgProcSta = CFGPROC_STA_RFCH;
                leds_event( LED_EVENT_CFG, 2 ); // 选择参数
                iRet = 1;
            }
        }
        else
        {   // 清除计数器
            g_pstRunstaVarl->m_u8CfgProcKeyCnt = 0;
            g_pstRunstaVarl->m_u8RfChSelKeyCnt = 0;
        }
        break;

    case CFGPROC_STA_FUN:
        DBGTL_LOG_DEC( "CFGPROC_STA_FUN", pu8Keys[2] );
        g_pstRunstaVarl->m_u8CfgFunKey = pu8Keys[2];
        g_pstRunstaVarl->m_u8CfgProcSta = CFGPROC_STA_PARA;
        leds_event( LED_EVENT_CFG, 2 );
        iRet = 1;
        break;

    case CFGPROC_STA_PARA:
        DBGTL_LOG_DEC( "CFGPROC_STA_PARA", pu8Keys[2] );
        g_pstRunstaVarl->m_u8CfgProcSta    = CFGPROC_STA_IDLE;
        g_pstRunstaVarl->m_u8CfgProcKeyCnt = 0;
        leds_event( LED_EVENT_CFG, 0 );
        CfgSet( g_pstRunstaVarl->m_u8CfgFunKey, pu8Keys[2] );
        iRet = 1;
        break;

    case CFGPROC_STA_RFCH:
        DBGTL_LOG_DEC( "CFGPROC_STA_RFCH", pu8Keys[2] );
        g_pstRunstaVarl->m_u8CfgProcSta    = CFGPROC_STA_IDLE;
        g_pstRunstaVarl->m_u8RfChSelKeyCnt = 0;
        leds_event( LED_EVENT_CFG, 0 );
        iRet = CfgSetRfCh( pu8Keys[2] );
        break;

    default:
        g_pstRunstaVarl->m_u8CfgProcSta    = CFGPROC_STA_IDLE;
        g_pstRunstaVarl->m_u8CfgProcKeyCnt = 0;
        g_pstRunstaVarl->m_u8RfChSelKeyCnt = 0;
        break;
    }

    DBGTL_LOG_FUN_RESTORE();

    return iRet;
}

// 此函数不返回
void CfgWrite(void * p_event_data, uint16_t event_size)
{
    DBGTL_LOG_STR( "CfgWrite", NULL );

    // 检查配置结构体版本
    if( g_pstProductCfg->m_u8CfgVer    != CFG_VERSION )
    {
        APP_ERROR_HANDLER( 0x7654 );
    }
    if( g_pstProductCfg->m_u8CfgPinVer != CFG_VERSION )
    {
        APP_ERROR_HANDLER( 0x7654 );
    }
    // 检查板子类型
    if(    (GetBoardTypeCode() != g_pstProductCfg->m_u8BoardTypeCode)
        && (GetBoardTypeCode() != 0x00000000)
        && (g_pstProductCfg->m_u8BoardTypeCode != 0x00000000) )
    {
        APP_ERROR_HANDLER( 0x7654 );
    }
    // 如果是gzl模式，则记录当前接收器地址
    if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL )
    {
        memcpy( g_pstProductCfg->m_au8DongleAddrList[g_pstRunstaVarl->m_u8CurRadioCentralNum],
                g_pstRunstaVarl->m_au8CurGzlAddr,
                GZLL_ADDR_LEN );
    }
#if BOARDTYPE_TP3
    // 如果是uart模式，则记录当前接收器地址
    if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_URT )
    {
        memcpy( g_pstProductCfg->m_au8DongleAddrList[g_pstRunstaVarl->m_u8CurRadioCentralNum],
                g_pstRunstaVarl->m_au8CurGzlAddr,
                GZLL_ADDR_LEN );
    }
#endif

    // 算新CRC
    CfgUpdateCrc();
    // 置写入标志
    g_pstRunstaVarl->m_u16BootKey = BOOTKEY_WRFLASH;
    // 重启后由CfgWriteFlash实际写入flash
    SystemOffRestartLedFlash();
}

// 设置BOOTKEY_WRFLASH重启后，调用此函数写入flash
void CfgWriteFlash( void )
{
    DBGTL_LOG_HEX( "CfgWriteFlash : ", &(g_pstProductCfg->m_u32CfgCrc), sizeof(g_pstProductCfg->m_u32CfgCrc) );

    // 清除原数据
    sd_flash_erase_wait( FLASH_DATA_SYSCFG );

    // 写入新数据
    sd_flash_write_wait( FLASH_DATA_SYSCFG, (uint32_t *)g_pstProductCfg, sizeof(PRODUCT_CONFIG_T) );
}

void CfgUpdateCrc( void )
{
    g_pstProductCfg->m_u32CfgCrc = Crc32( 0xffffffff, (uint8_t *)g_pstProductCfg, CFGCRC_LENGTH );
    g_pstProductCfg->m_u32CfgCrc ^= 0xffffffff;
}

// 检查是否下载过配置，用于防止没有下载过配置的键盘休眠无法唤醒等
bool CfgChkKbPinWritten( void )
{
    if( g_pstProductCfg->m_u8SenPinNum == 0 )
    {
        return 0;
    }
    return 1;
}
