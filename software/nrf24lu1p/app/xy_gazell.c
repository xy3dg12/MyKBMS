
#define DBGTL_LOG_FILE_ENABLE       0

#include <string.h>

#include "stdint.h"
#include "stdbool.h"
#include "nordic_common.h"

#include "hal_nrf.h"
#include "hal_delay.h"
#include "hal_usb.h"
#include "hal_usb_hid.h"
#include "hal_aes.h"

#include "gzll_mcu.h"
#include "gzll.h"

#include "app_error.h"
#include "app_util.h"
#include "app_scheduler.h"
#include "app_timer.h"

#include "main.h"
#include "dbgtl_log.h"

//////////////////////////////////////////////////////////////////////////
#define RF_PKGTYPE_KB       0x01
#define RF_PKGTYPE_MS       0x02
#define RF_PKGTYPE_MM       0x03
#define RF_PKGTYPE_XY       0x04
#define RF_PKGTYPE_REQ      0xf0
#define RF_PKGTYPE_PING     0xf2

#define RF_TIMER_PERIOD     TIMER_MS_2_TICKS( 200 )    // 200ms

#define RF_RX_TIMEOUT_TICKS    3        // 接收有效数据超时计数器
#define RF_RECVREQ_TICKS       5        // 等待REQ超时计数器

#define INPUT_REPORT_KB_MAX_LEN             8                               /**< Maximum length of the Input Report characteristic. */
#define INPUT_REPORT_MS_MAX_LEN             4                               /**< Length of Mouse Input Report containing button data. */
#define INPUT_REPORT_MM_MAX_LEN             2                               // 多媒体控制器报告长度
#define INPUT_REPORT_XY_MAX_LEN             18                              // 自定义控制器报告长度

#define GZLL_ADDR_LEN        5

#define XYGZLL_RX_AES_LEN    16

//////////////////////////////////////////////////////////////////////////
static uint8_t s_u8RecvReqTicks;

static bool s_bRfCon = false;

static app_timer_id_t s_rfTimerID;
static uint8_t     s_u8RfRxTimeOutTicks;

static bool    s_bKbPressed = false;
static bool    s_bMsPressed = false;
static bool    s_bMmPressed = false;

static uint8_t xdata sc_au8RfAddr[GZLL_ADDR_LEN] = { 0xff, 0xff, 0xff, 0xff, 0xff };    // 上电先是广播地址
extern uint8_t xdata g_u8KeyboardLedSta;

//////////////////////////////////////////////////////////////////////////
static void RfGetMyAddr( void )
{
    INFEN = 1;
    memcpy( sc_au8RfAddr, (uint8_t xdata *)0x000b, GZLL_ADDR_LEN );     // CHIPID存放在INFO页0x0b位置
//    memcpy( sc_au8RfAddr, "\x00\x01\x02\x03\x04", GZLL_ADDR_LEN );         debug
    INFEN = 0;

    DBGTL_LOG_HEX( "Rf my addr : ", sc_au8RfAddr, GZLL_ADDR_LEN );
}

static void RfSetAddr( uint8_t *pu8Addr )
{
    gzll_goto_idle();
    gzll_set_address( HAL_NRF_PIPE0, pu8Addr );
    // Enter host mode (start monitoring for data)
    gzll_rx_start();                                          
}

uint32_t memchk( const void *cs, uint8_t val, uint32_t count)
{
    const uint8_t  *su1;
          uint32_t  res = 0;

    for( su1 = cs; 0 < count; ++su1, count--)
    {
        if ((res = *su1 - val) != 0)
        {
            break;
        }
    }

    return res;
}
static void radio_recv_pack(void * p_event_data, uint16_t event_size)
{
    uint8_t *pu8Ptr = p_event_data;
    static uint8_t s_au8KbPreRecv[INPUT_REPORT_KB_MAX_LEN+1] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,};
    static bool    s_bSendLedSta = true;

    // 解密数据
    if( event_size != XYGZLL_RX_AES_LEN )
    {
        DBGTL_LOG_HEX( "rff", &event_size, sizeof(event_size) );
        return;
    }

    DBGTL_LOG_HEX( "rf0", p_event_data, 4 );
    hal_aes_crypt( p_event_data, p_event_data );
    DBGTL_LOG_HEX( "rf1", p_event_data, 4 );

    // clear timeout
    s_u8RfRxTimeOutTicks = RF_RX_TIMEOUT_TICKS;

    s_bRfCon = true;

    // 根据包类型分别处理
    switch( *pu8Ptr )
    {
    case RF_PKGTYPE_KB:
        LedOper( LED_OPER_ON );
        // 是否是重复的包？
        if( memcmp( s_au8KbPreRecv, p_event_data, sizeof(s_au8KbPreRecv) ) )
        {
            // 不是重复包，备份并发送至PC
            memcpy( s_au8KbPreRecv, p_event_data, sizeof(s_au8KbPreRecv) );
            // skip report ID
            app_send_usb_in_data_1( pu8Ptr+1, INPUT_REPORT_KB_MAX_LEN );
            // 是否所有按键抬起？
            if( memchk( pu8Ptr+1, 0x00, INPUT_REPORT_KB_MAX_LEN ) )
            {
                s_bKbPressed = true;
            }
            else
            {
                s_bKbPressed = false;
            }
        }

        // 收到按键后返回键盘led状态，用于键盘sysoff后同步led状态
        radio_send_pack( &g_u8KeyboardLedSta, 1 );

        break;

    case RF_PKGTYPE_MS:
        LedOper( LED_OPER_ON );
        // skip report ID
        app_send_usb_in_data_3( pu8Ptr+1, INPUT_REPORT_MS_MAX_LEN );
        // 是否所有按键抬起？
        if( memchk( pu8Ptr+1, 0x00, INPUT_REPORT_MS_MAX_LEN ) )
        {
            s_bMsPressed = true;
        }
        else
        {
            s_bMsPressed = false;
        }
        break;

    case RF_PKGTYPE_MM:
        LedOper( LED_OPER_ON );
        // send with report ID
        *pu8Ptr = 0x01; // set report ID to 0x01
        app_send_usb_in_data_4( pu8Ptr, INPUT_REPORT_MM_MAX_LEN+1 );
        if( memchk( pu8Ptr+1, 0x00, INPUT_REPORT_MM_MAX_LEN ) )
        {
            s_bMmPressed = true;
        }
        else
        {
            s_bMmPressed = false;
        }
        break;

    case RF_PKGTYPE_XY:
        LedOper( LED_OPER_ON );
        // send with report ID
        *pu8Ptr = 0x02; // set report ID to 0x02
        // 需发送19字节，否则PC无法读取。由于只接受到16字节，所以后3字节内容不可用
        app_send_usb_in_data_4( pu8Ptr, INPUT_REPORT_XY_MAX_LEN+1 );
        break;

    case RF_PKGTYPE_REQ:
        // 发送本机地址
        if( false == gzll_ack_payload_write( sc_au8RfAddr, GZLL_ADDR_LEN, HAL_NRF_PIPE0 ) )
        {
            DBGTL_LOG_HEX( "gzll_ack_payload_write fail", NULL, 0 );
        }
        break;

    case RF_PKGTYPE_PING:
        s_u8RecvReqTicks = 0;
        s_bRfCon = true;

        // 收到ping后如果先前有按键按下，则向主机发送所有按键抬起命令
        // 只对普通按键处理，小红点和多媒体按键不会停止ping发送，中间会有PING命令
        // 防止按键全部抬起包丢失，直接收到ping命令，所以在此检测
        if( s_bKbPressed )
        {
            // 全部按键抬起
            memset( s_au8KbPreRecv, 0x00, sizeof(s_au8KbPreRecv) );

            s_bKbPressed = false;
            s_au8KbPreRecv[0] = 0x00;
            // skip report ID
            app_send_usb_in_data_1( s_au8KbPreRecv+1, INPUT_REPORT_KB_MAX_LEN );
        }

        // 隔次收到ping后返回键盘led状态，用于键盘sysoff后同步led状态
        if( s_bSendLedSta )
        {
            radio_send_pack( &g_u8KeyboardLedSta, 1 );
            s_bSendLedSta = false;
        }
        else
        {
            s_bSendLedSta = true;
        }

        break;

    default:
        break;
    }
}

static void RfTimerHandler( void )
{
    static uint8_t s_au8AllZero[INPUT_REPORT_KB_MAX_LEN+1] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,};

    // 等待配对超时
    if( s_u8RecvReqTicks > 0 )
    {
        s_u8RecvReqTicks --;
        if( s_u8RecvReqTicks == 0 )
        {
            // 等待配对结束，将广播地址改为本机地址，LED慢闪
            LedOper( LED_OPER_SLOW );
            DBGTL_LOG_HEX( "s_u8RecvReqTicks : ", sc_au8RfAddr, GZLL_ADDR_LEN );
            RfSetAddr( sc_au8RfAddr );
        }
    }

    // 是否在连接状态
    if( s_bRfCon )
    {
        LedOper( LED_OPER_OFF );

        // 接收是否超时？
        if( s_u8RfRxTimeOutTicks == 0 )
        {
            DBGTL_LOG_STR( "rft", NULL );

            // 在规定时间内没接收到有效数据，返回未链接状态
            // 设置未链接标志，LED慢闪
            s_bRfCon = false;
            LedOper( LED_OPER_SLOW );
            // 如果之前有按键按下，则向主机发送所有按键抬起
            memset( s_au8AllZero, 0x00, sizeof(s_au8AllZero) );
            if( s_bKbPressed )
            {
                s_bKbPressed = false;
                s_au8AllZero[0] = 0x00;
                // skip report ID
                app_send_usb_in_data_1( s_au8AllZero+1, INPUT_REPORT_KB_MAX_LEN );
            }
            if( s_bMsPressed )
            {
                s_bMsPressed = false;
                s_au8AllZero[0] = 0x00;
                app_send_usb_in_data_3( s_au8AllZero+1, INPUT_REPORT_MS_MAX_LEN );
            }
            if( s_bMmPressed )
            {
                s_bMmPressed = false;
                s_au8AllZero[0] = 0x01;
                app_send_usb_in_data_4( s_au8AllZero, INPUT_REPORT_MM_MAX_LEN+1 );
            }
        }
        else
        {   // 没超时，计时器减一
            s_u8RfRxTimeOutTicks --;
        }
    }
}

//////////////////////////////////////////////////////////////////////////
void radio_send_pack(void * p_event_data, uint16_t event_size)
{
    DBGTL_LOG_HEX( "rfs", p_event_data, event_size );
    if( s_bRfCon )
    {
        if( false == gzll_ack_payload_write( p_event_data, event_size, HAL_NRF_PIPE0 ) )
        {
            DBGTL_LOG_HEX( "gzll_ack_payload_write fail", NULL, 0 );
        }
    }
}

void RadioInit( void )
{

    s_bRfCon = false;
    s_u8RfRxTimeOutTicks = RF_RX_TIMEOUT_TICKS;
    s_u8RecvReqTicks     = RF_RECVREQ_TICKS;

    mcu_init();
    gzll_init();

    // 设置AES解密，密码为“xy3dg12xy3dg12xy”调用hal_aes_get_dec_key得来
    hal_aes_setup( true, ECB, "\xDC\xC3\x90\xEE\x65\x4D\xF8\xD5\xEC\x4E\x9A\xA6\xED\x3E\x7E\xCA", NULL );

    // 初始为广播地址
    RfSetAddr( sc_au8RfAddr );

    // 从infopage中获取唯一地址
    RfGetMyAddr();

    APP_ERROR_CHECK( app_timer_create( &s_rfTimerID, APP_TIMER_MODE_REPEATED, RfTimerHandler ) );
}

void RadioTimerStart( void )
{
    app_timer_start( s_rfTimerID, RF_TIMER_PERIOD );
}

void RadioExec( void )
{
    uint8_t au8RecvBuf[GZLL_MAX_PAYLOAD_LENGTH];
    uint8_t u8RecvLen;
    uint8_t u8RecvPipe;

    // If data received
    if( true == gzll_rx_fifo_read( au8RecvBuf, &u8RecvLen, &u8RecvPipe ) )
    {
        if( (u8RecvPipe == 0) && (u8RecvLen <= GZLL_MAX_PAYLOAD_LENGTH) )
        {
//                 DBGTL_LOG_HEX( "DR", payload, u8PayloadLen );
            APP_ERROR_CHECK( app_sched_event_put( au8RecvBuf, u8RecvLen, radio_recv_pack ) );
        }
    }
}
