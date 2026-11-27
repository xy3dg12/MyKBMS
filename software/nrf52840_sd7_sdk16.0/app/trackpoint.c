
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice

// chip
#include "nrf_delay.h"
#include "nrf_gpio.h"

// app_common
#include "app_uart.h"

// app
#include "main.h"
#include "hids.h"

//////////////////////////////////////////////////////////////////////////

#define MS_TIMEOUT_VAL                  50000

#define TP_WHEEL_MIN                    1

#define TP_RECV_TIMEOUT_PERIOD          8
#define TP_MkDc_TIMEOUT_PERIOD          500

#define TP_CLK_PIN_DIR_IN()             { nrf_gpio_pin_dir_set( TP_CLK_PIN_NUM, NRF_GPIO_PIN_DIR_INPUT );  nrf_gpio_cfg_input( TP_CLK_PIN_NUM, NRF_GPIO_PIN_PULLUP ); }
#define TP_CLK_PIN_GET()                nrf_gpio_pin_read( TP_CLK_PIN_NUM )
#define TP_CLK_PIN_SET_HIGH()           { nrf_gpio_pin_dir_set( TP_CLK_PIN_NUM, NRF_GPIO_PIN_DIR_OUTPUT ); nrf_gpio_pin_set( TP_CLK_PIN_NUM ); }
#define TP_CLK_PIN_SET_LOW()            { nrf_gpio_pin_dir_set( TP_CLK_PIN_NUM, NRF_GPIO_PIN_DIR_OUTPUT ); nrf_gpio_pin_clear( TP_CLK_PIN_NUM ); }

#define TP_DAT_PIN_DIR_IN()             { nrf_gpio_pin_dir_set( TP_DAT_PIN_NUM, NRF_GPIO_PIN_DIR_INPUT );  nrf_gpio_cfg_input( TP_DAT_PIN_NUM, NRF_GPIO_PIN_PULLUP ); }
#define TP_DAT_PIN_GET()                nrf_gpio_pin_read( TP_DAT_PIN_NUM )
#define TP_DAT_PIN_SET_HIGH()           { nrf_gpio_pin_dir_set( TP_DAT_PIN_NUM, NRF_GPIO_PIN_DIR_OUTPUT ); nrf_gpio_pin_set( TP_DAT_PIN_NUM ); }
#define TP_DAT_PIN_SET_LOW()            { nrf_gpio_pin_dir_set( TP_DAT_PIN_NUM, NRF_GPIO_PIN_DIR_OUTPUT ); nrf_gpio_pin_clear( TP_DAT_PIN_NUM ); }

static TIMER_TASK_TCB                   s_stTpMkDcTimerTCB;                          /**< Trackpoint timer. */

static bool                             s_bMidKeyDoubleClick = false;
static bool                             s_bMidKeyDoubleClickSend = false;

static uint8                            s_u8BtnStaTp;
static uint8                            s_u8BtnStaMs;
static uint8                            s_u8BtnStaKb;

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

//////////////////////////////////////////////////////////////////////////
// 指针设备公用函数，没有tp或ms的板子可以用键盘模拟指针设备
static void TpMkDcTimeoutHandler( void *pvContex )
{
    s_bMidKeyDoubleClick = 0;
    TimerTaskStop( &s_stTpMkDcTimerTCB );
}

void PointDevInit( void )
{
    // Create double click timeout timer.
    TimerTaskRegister( &s_stTpMkDcTimerTCB, APP_TIMER_MODE_REPEATED, TpMkDcTimeoutHandler );
}

void PoinitDevProc( void *p_event_data, uint16_t event_size )
{
    uint8   *pu8Data = p_event_data;
    uint8   u8Btn;
    int8    i8X, i8Y, i8Z;
    bool    bTpInStm32 = false;
    bool    bNeedSend = false;
    uint8_t au8SendBuf[INPUT_REPORT_MS_MAX_LEN];
static int32 s_i32WheelRepCnt = 0;
static int32 s_i32WheelRepSum = 0;
static bool  s_bMsMidKeyUp = true;

    // 判断数据来源，备份按钮信息
    if( event_size == PNTDEV_EVENTSIZE_KB )
    {
        s_u8BtnStaKb = pu8Data[0] & 0x7;
    }
    else if( event_size == PNTDEV_EVENTSIZE_TP )
    {
        pu8Data[3]   = 0x00;    // tp没有滚轮，键码表可能会有滚轮，所以先清零
        s_u8BtnStaTp = KeyboardProcTpBtn( &pu8Data[0] );
    }
    else
    {
        APP_ERROR_HANDLER( 0x8762 );
    }

    // 根据发送者分别处理数据
    if( (event_size == PNTDEV_EVENTSIZE_TP) || ( event_size == PNTDEV_EVENTSIZE_KB ) || bTpInStm32 )
    {   // 来自kb或tp，提取信息
        u8Btn = s_u8BtnStaKb | s_u8BtnStaTp;
        if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_TpInvXY )
        {
            i8X   = -(int8)pu8Data[1];
            i8Y   = -(int8)pu8Data[2];
        }
        else
        {
            i8X   = (int8)pu8Data[1];
            i8Y   = (int8)pu8Data[2];
        }
        i8Z   = (int8)pu8Data[3];

        // 组装按钮字节
        au8SendBuf[0] = s_u8BtnStaKb | s_u8BtnStaTp;
        if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_TpWheelEnable )
        {   // 使能中间滚轮
            au8SendBuf[0] &= ~BIT8(2);
        }
        // 按钮字节还需或上鼠标按键状态
        au8SendBuf[0] |= s_u8BtnStaMs;
        if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_MsMkBackspace )
        {   // 使能中键模拟backspace
            pu8Data[0] &= ~BIT8(2);
        }

        // 组装x，y，z
        // 中键是否为滚轮且被按下
        if( (g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_TpWheelEnable) && (u8Btn & BIT8(2)) )
        {
            au8SendBuf[1] = 0x00;
            au8SendBuf[2] = 0x00;
            au8SendBuf[3] = 0x00;

            // 是否有移动
            if( i8X || i8Y )
            {   // 中键按下且有移动，则发送滚轮信息
                // 是否为漂移?
                if( (i8Y > TP_WHEEL_MIN) || ((i8Y < -TP_WHEEL_MIN)) )
                {
                    // 累加Y方向
                    s_i32WheelRepSum += i8Y;

                    // 每8次发送一次报告，防止报告发送过频繁
                    s_i32WheelRepCnt ++;
                    if( s_i32WheelRepCnt > 7 )
                    {
                        s_i32WheelRepCnt = 0;

                        // 通过累加值和滚动速度计算
                        au8SendBuf[3] = ( s_i32WheelRepSum * (g_pstProductCfg->m_i8WheelSpeed) ) / 64;
                        if( au8SendBuf[3] != 0 )
                        {   //若本次结果不为0，则清零累加值，发送数据
                            s_i32WheelRepSum = 0;
                            bNeedSend        = true;
                        }
                    }

                    s_bMidKeyDoubleClick = false;
                }
            }
            else
            {   // 没有移动,是否中键双击,双击则发送backspace
                if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_TpMkBackspace )
                {
                    if( s_bMidKeyDoubleClick )
                    {   // 检测到双击中键
                        KeyBoardSendBackkey();
                        s_bMidKeyDoubleClick = false;
                        s_bMidKeyDoubleClickSend = true;
                    }
                    else
                    {   // 第一次按下，启动双击检测计时器
                        s_bMidKeyDoubleClick = true;
                        TimerTaskStart( &s_stTpMkDcTimerTCB, TP_MkDc_TIMEOUT_PERIOD, NULL );
                    }
                }
            }
        }
        else
        {   // 不在滚轮状态，发送原始数据
            au8SendBuf[1] = i8X;
            au8SendBuf[2] = -i8Y;
            au8SendBuf[3] = i8Z;

            s_i32WheelRepCnt = 0;
            s_i32WheelRepSum = 0;

            if( u8Btn != 0 )
            {
                s_bMidKeyDoubleClick = false;
            }

            if( !s_bMidKeyDoubleClick && !s_bMidKeyDoubleClickSend )
            {
                bNeedSend            = true;
            }

            if( s_bMidKeyDoubleClickSend )
            {
                s_bMidKeyDoubleClickSend = false;
            }
        }
    }
    else
    {   // 来自usb鼠标，
        u8Btn = s_u8BtnStaMs;

        //  中键按下             使能中键模拟backspace                                          一次按下只发送一次backspace
        if( ( u8Btn&BIT8(2) ) && (g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_MsMkBackspace) && s_bMsMidKeyUp )
        {   // 中间按下，且中键作为backspace
            KeyBoardSendBackkey();

            s_bMsMidKeyUp = false;
        }
        else
        {   // 中键未按下或不使用此功能，直接发送原始数据
            // 中键是否抬起
            if( ( u8Btn&BIT8(2) ) == 0x00 )
            {
                s_bMsMidKeyUp = true;
            }

            // 组装新的按钮信息，先取kb和tp
            au8SendBuf[0] = s_u8BtnStaKb | s_u8BtnStaTp;
            if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_TpWheelEnable )
            {   // 使能中间滚轮
                au8SendBuf[0] &= ~BIT8(2);
            }
            // 或上ms，先根据是否使能中键模拟backspace去掉中键
            if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_MsMkBackspace )
            {   // 使能中键模拟backspace，去掉中键
                u8Btn &= ~BIT8(2);
            }
            au8SendBuf[0] |= u8Btn;

            au8SendBuf[1] = pu8Data[1];
            au8SendBuf[2] = pu8Data[2];
            au8SendBuf[3] = pu8Data[3];

            bNeedSend = true;
        }
    }

    if( bNeedSend )
    {
//        DBGTL_LOG_HEX( "", au8SendBuf, 4 );
        switch( g_pstRunstaVarl->m_u8CurRadioMode )
        {
        case RADIO_MODE_BLE:
            HidsTpSendRep( au8SendBuf );
            break;
        case RADIO_MODE_GZL:
            XyGzllTpSendRep( au8SendBuf );
            break;
        case RADIO_MODE_USB:
            XyUsbTpSendRep( au8SendBuf );
            break;
        default:
            APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
            break;
        }
    }

    // 清除自动断电计数器
    PowerOffTickCntClear();
#if BOARDTYPE_TP2     // tp和mx板子才有小红点
    PowerTpOffTickCntClear();
#endif
}

//////////////////////////////////////////////////////////////////////////
#if BOARDTYPE_TP2 // tp和mx板子才有小红点

//////////////////////////////////////////////////////////////////////////

static TIMER_TASK_TCB                   s_stTpTimerTCB;

static uint8                            s_u8InCnt = 0;

static uint8                            s_u8TpStarted = 0;

//////////////////////////////////////////////////////////////////////////
uint8 MSSendByte( uint8 dat )
{
    uint8  parityCnt = 0;
    uint8  i;
    uint16 timeCnt   = 0;

    if( TP_CLK_PIN_GET() )
    {
        nrf_delay_ms( 1 );
        if( TP_CLK_PIN_GET() )
        {
            // 1) 把时钟线拉低至少100 微秒
            TP_CLK_PIN_SET_LOW();
            nrf_delay_us( 200 );

            // 2) 把数据线拉低
            TP_DAT_PIN_SET_LOW();
            // 3) 释放时钟线
            TP_CLK_PIN_DIR_IN();

            // 发送8位数据
            for( i=0; i<8; i++ )
            {
                // 4) 等待设备把时钟线拉低
                while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
                {
                    timeCnt++;
                }
                // 5) 设置/复位数据线发送第一个数据位
                if( dat & BIT8(i) )
                {
                    TP_DAT_PIN_SET_HIGH();
                    parityCnt++;
                }
                else
                {
                    TP_DAT_PIN_SET_LOW();
                }
                // 6) 等待设备把时钟拉高
                while( !TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
                {
                    timeCnt++;
                }
            }

            // 7) 等待设备把时钟拉低
            while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            // 发送校验位
            if( parityCnt & 0x01 )
            {
                TP_DAT_PIN_SET_LOW();
            }
            else
            {
                TP_DAT_PIN_SET_HIGH();
            }
            while( !TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }

            // 9) 释放数据线
            TP_DAT_PIN_DIR_IN();
            // 10) 等待设备把数据线拉低
            while( TP_DAT_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            // 11) 等待设备把时钟线拉低
            while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }

            // 12) 等待设备释放数据线和时钟线
            while( !TP_DAT_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            while( !TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }

            if( timeCnt >= MS_TIMEOUT_VAL )
            {
                return 1;   // 发送超时
            }
            else
            {
                return 0;   // 发送成功
            }
        }
        else
        {
            return 2;       // 设备占用总线
        }
    }
    else
    {
        return 3;           // 设备占用总线
    }
}

//////////////////////////////////////////////////////////////////////////
static void TpRecvTimeoutHandler( void *pvContex )
{
    s_u8InCnt = 0;
    TimerTaskStop( &s_stTpTimerTCB );
}

// static void tp_uart_evt_handler(app_uart_evt_t * p_app_uart_event)
// {
//        uint8 u8RecvDat;
// static uint8 s_au8InBuf[PNTDEV_EVENTSIZE_ST];
// 
//     if( p_app_uart_event->evt_type == APP_UART_DATA_READY )
//     {   // recv data
//         while( app_uart_get( &u8RecvDat ) == NRF_SUCCESS )
//         {   // proc data
//             if( s_u8TpStarted )
//             {
//                 // 如果是第一个数据则设置超时timer，防止数据错位
//                 if( s_u8InCnt == 0 )
//                 {
//                     TimerTaskStart( &s_stTpTimerTCB, TP_RECV_TIMEOUT_PERIOD, NULL );
//                 }
// 
//                 // 数据存入缓存
//                 s_au8InBuf[s_u8InCnt++] = u8RecvDat;
//                 // tp每包3字节，stm32每包5字节
//                 if( s_u8InCnt == ((g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT) ? PNTDEV_EVENTSIZE_TP : PNTDEV_EVENTSIZE_ST) )
//                 {   // 接收到完整包，开始处理
//                     if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn )
//                     {
//                         app_sched_event_put( s_au8InBuf, s_u8InCnt, PoinitDevProc );
//                     }
//                     s_u8InCnt = 0;
//                 }
//             }
//         }
//     }
// }

//////////////////////////////////////////////////////////////////////////
int TrackpointInit( void )
{
    int i;
    uint32_t u32TpBaudrate;

    // Create recv timeout timer.
    TimerTaskRegister( &s_stTpTimerTCB, APP_TIMER_MODE_REPEATED, TpRecvTimeoutHandler );

    // 初始化小红点。
    // TP板子如果没有小红点则为带stm32的，通讯协议有区别。
    // mx板子如果没有小红点则为一般机械键盘，可以深度休眠。
    TP_CLK_PIN_DIR_IN();
    TP_DAT_PIN_DIR_IN();
    for( i=0; i<3; i++ )
    {
        // enable report
        if( MSSendByte( 0xf4 ) )
        {
            g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_TPPRESENT;
        }
        else
        {
            g_pstRunstaVarl->m_u8RunSta0 |= CFG_RUNSTA_TPPRESENT;
        }
        // skip reponse
        nrf_delay_ms( 10 );

        if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT )
        {
            MSSendByte( 0xf5 );     // 禁止报告
            nrf_delay_ms( 10 );

            MSSendByte( 0xe2 );
            nrf_delay_ms( 10 );
            MSSendByte( 0x81 );
            nrf_delay_ms( 10 );

            MSSendByte( 0x4a );     // 设置灵敏度
            nrf_delay_ms( 10 );
            MSSendByte( g_pstProductCfg->m_u8TpMoveSpeed );     // 灵敏度
            nrf_delay_ms( 10 );
            MSSendByte( 0xf4 );     // 允许报告
            nrf_delay_ms( 10 );

            break;
        }
    }

    s_u8TpStarted = 0;
    if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT )
    {   // 不带USB接口
        // 目前nordic没有公开51822的波特率算法，只能用判断形式计算
        switch( g_pstProductCfg->m_u16TpBaudrate )
        {
        case 14400:
            u32TpBaudrate = UART_BAUDRATE_BAUDRATE_Baud14400;
            break;

        default:
            u32TpBaudrate = UART_BAUDRATE_BAUDRATE_Baud14400;
            break;
        }
        // 初始化串口，ps2时序和带校验位的串口时序类似
        UartOpen( UART_TX_PIN_NUMBER,
                  TP_DAT_PIN_NUM,
                  true,
                  u32TpBaudrate,
                  NULL );
                  //tp_uart_evt_handler );
    }

    return 0;
}

void TrackPointStart( void )
{
    s_u8TpStarted = 1;
}
void TrackPointStop( void )
{
    s_u8TpStarted = 0;
}

int TrackPointPwrOff( void )
{
    nrf_gpio_cfg_output( TP_PW_PIN_NUM );
#if BOARDTYPE_TP2
    NRF_UART0->PSELRXD = 0xff;
    NRF_GPIO->PIN_CNF[TP_DAT_PIN_NUM] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;
    NRF_GPIO->PIN_CNF[TP_CLK_PIN_NUM] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;

    nrf_gpio_pin_clear( TP_PW_PIN_NUM );
#endif
    return 0;
}

int TrackPointPwrOn( void )
{
    nrf_gpio_cfg_output( TP_PW_PIN_NUM );
#if BOARDTYPE_TP2
    nrf_gpio_pin_set  ( TP_PW_PIN_NUM );
#endif

    TP_CLK_PIN_DIR_IN();
    TP_DAT_PIN_DIR_IN();
    return 0;
}

int TrackPointRestart( void )
{
    g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SW;
    SystemOffRestartLedFlash();

    return 0;
}

#endif
