
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// gazell
#include "nrf_gzll.h"

// chip
#include "nrf_ecb.h"
#include "nrf_delay.h"
#include "nrf_gpio.h"

// app_common

// app
#include "main.h"
#include "hids.h"

//////////////////////////////////////////////////////////////////////////
#define XYGZL_REPORT_KB_ID              1                               /**< Id of reference to Keyboard Input Report. */
#define XYGZL_REPORT_MS_ID              2                               /**< Id of reference to Mouse Input Report containing movement data. */
#define XYGZL_REPORT_MM_ID              3                               /**< Id of 多媒体控制器. */
#define XYGZL_REPORT_XY_ID              4                               /**< Id of 自定义控制器. */
#define XYGZL_REPORT_XY_MAX_LEN         15                              // 自定义控制器报告长度   只通过gazell发送，加报告ID一共16字节，由AES加密发送

#define RF_PKGTYPE_KB                   0x01
#define RF_PKGTYPE_MS                   0x02
#define RF_PKGTYPE_MM                   0x03
#define RF_PKGTYPE_REQ                  0xf0
#define RF_PKGTYPE_PING                 0xf2

#define RF_TXFAIL_CNT_MAX               4       // about 1s (0.2s*5)

#define RF_MAXATTEMPTS_CON              500     // 已连接状态发送最大重试次数
#define RF_MAXATTEMPTS_DISCON            80     // 未连接状态发送最大重试次数

//////////////////////////////////////////////////////////////////////////
static TIMER_TASK_TCB                   s_stRfTimerTCB;
static uint8_t                          s_u8TxFailCnt;
static uint32_t                         s_u32ReqSendCntMax;
static uint8                            s_au8KbSendBuf[INPUT_REPORT_KB_MAX_LEN+1];
static uint8                            s_u8ExtTimeOutBak;

       uint8                            g_au8RfInfo[3];

extern bool                             g_bRfConSta;
extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;
extern uint16                           g_u16CmdSta;
extern uint16                           g_u16PkgIdxWanted;

//////////////////////////////////////////////////////////////////////////
static void RfSetAddr( uint8_t *pu8Addr )
{
    uint32_t u32Addr0;

    nrf_gzll_flush_rx_fifo( 0 );
    nrf_gzll_flush_tx_fifo( 0 );
    nrf_gzll_reset_error_code();

    nrf_gzll_disable();
    while( true == nrf_gzll_is_enabled() );

    nrf_gzll_set_base_address_0( MAKE_U32_LITENDIAN(pu8Addr+1) );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );
    nrf_gzll_set_address_prefix_byte( 0, pu8Addr[0] );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    u32Addr0 = nrf_gzll_get_base_address_0();
//     DBGTL_LOG_HEX( "ADDR0 : ", &u32Addr0, 4 );
    u32Addr0 = u32Addr0;    // make compiler happy

    nrf_gzll_enable();
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );
}

static void RfSetAttempts( uint16_t u16MaxAttempts )
{
    nrf_gzll_flush_rx_fifo( 0 );
    nrf_gzll_flush_tx_fifo( 0 );
    nrf_gzll_reset_error_code();

    nrf_gzll_disable();
    while( true == nrf_gzll_is_enabled() );

    nrf_gzll_set_max_tx_attempts(u16MaxAttempts);
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    DBGTL_LOG_DEC( "nrf_gzll_get_max_tx_attempts : ", nrf_gzll_get_max_tx_attempts() );

    nrf_gzll_enable();
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );
}

static void xygazell_random_numbers_generate(uint8_t * dst, uint8_t n)
{
    uint8_t i;

    NRF_RNG->EVENTS_VALRDY=0;
    NRF_RNG->TASKS_START = 1;
    for(i = 0; i < n; i++)
    {
        while(NRF_RNG->EVENTS_VALRDY==0)
        {}
        dst[i] = (uint8_t)NRF_RNG->VALUE;
        NRF_RNG->EVENTS_VALRDY=0;
    }
    NRF_RNG->TASKS_STOP = 1;
}

static void XyGazellSendPkg( void *pvSendBuf, uint32_t u32SendLen )
{
    uint8 au8SendBufAes[16];

    xygazell_random_numbers_generate( au8SendBufAes, sizeof(au8SendBufAes) );
    memcpy( au8SendBufAes, pvSendBuf, u32SendLen );
    nrf_ecb_crypt( au8SendBufAes, au8SendBufAes );
    if( false == nrf_gzll_add_packet_to_tx_fifo( 0, au8SendBufAes, 16 ) )
    {
        DBGTL_LOG_DEC( "nrf_gzll_add_packet_to_tx_fifo error : ", nrf_gzll_get_error_code() );
        nrf_gzll_reset_error_code();
    }
}
/*****************************************************************************/
/** @name Gazell callback function definitions  */
/*****************************************************************************/


// If an ACK was received, we send another packet.
void  nrf_gzll_device_tx_success(uint32_t pipe, nrf_gzll_device_tx_info_t tx_info)
{
    uint8_t au8RecvBuf[32];
    uint32_t u32RecvLen = sizeof(au8RecvBuf);
#if BOARDTYPE_TP3
static bool s_bFirstSuccess = 1;
#endif

    // 清除发送失败计数器
    s_u8TxFailCnt = 0;

//     DBGTL_LOG_DEC( "rssi   ", tx_info.rssi );
//     DBGTL_LOG_DEC( "success", tx_info.num_tx_attempts );
//     DBGTL_LOG_DEC( "success", tx_info.num_channel_switches );
    g_au8RfInfo[0] = tx_info.rssi;
    g_au8RfInfo[1] = tx_info.num_tx_attempts;
    g_au8RfInfo[2] = tx_info.num_channel_switches;

    // 是否有返回数据
    if (tx_info.payload_received_in_ack)
    {
        // if data received attached to the ack, pop them.
        if( false == nrf_gzll_fetch_packet_from_rx_fifo(pipe, au8RecvBuf, &u32RecvLen) )
        {
            DBGTL_LOG_DEC( "nrf_gzll_fetch_packet_from_rx_fifo error : ", nrf_gzll_get_error_code() );
            DBGTL_LOG_DEC( "nrf_gzll_fetch_packet_from_rx_fifo error : ", u32RecvLen );
            nrf_gzll_reset_error_code();
        }
        DBGTL_LOG_HEX( "nrf_gzll_fetch_packet_from_rx_fifo", au8RecvBuf, u32RecvLen );

        if( XyGzllChkPaired() )
        {   // 已配对
            if( u32RecvLen < SCHED_MAX_EVENT_DATA_SIZE )    // PING或rep发送成功
            {   // 接收到数据
                APP_ERROR_CHECK( app_sched_event_put( au8RecvBuf, u32RecvLen, radio_recv_pack ) );
            }
        }
    }

#if BOARDTYPE_TP3
    if( s_bFirstSuccess )
    {
        s_bFirstSuccess = 0;
        // 打开红点uart
        TrackPointOpenUart();
        // 拉低通讯引脚
        nrf_gpio_cfg_input( UART_TRX_PIN_NUMBER, NRF_GPIO_PIN_PULLDOWN );
    }
#endif

    if( g_bRfConSta )
    {
        // 连接后在丢失，超时10秒后断电
        s_u8ExtTimeOutBak = 10;
    }
    else
    {   // REQ发送成功，应接收到dongle本机地址
        DBGTL_LOG_STR( "nrf_gzll_device_tx_success", "RF_STA_REQ" );

        if( u32RecvLen == GZLL_ADDR_LEN )
        {
            // 状态改为CON
            g_bRfConSta = 1;
            leds_event( LED_EVENT_CON, 0 );

            // 如果没配对，则记录新dongle地址
            if( !XyGzllChkPaired() )
            {
                // 记录dongle地址
                memcpy( g_pstRunstaVarl->m_au8CurGzlAddr, au8RecvBuf, GZLL_ADDR_LEN );
                // 如果键盘引脚没有配置过，则不写入flash
                if( CfgChkKbPinWritten() )
                {   // 将配对信息写入系统配置
                    APP_ERROR_CHECK( app_sched_event_put( NULL, 0, CfgWrite ) );
                }
                else
                {   
                    RfSetAddr( g_pstRunstaVarl->m_au8CurGzlAddr );
                }
            }

            // 给定地址和收到的地址不一样？
            if( 0 != memcmp( g_pstRunstaVarl->m_au8CurGzlAddr, au8RecvBuf, GZLL_ADDR_LEN ) )
            {
                 APP_ERROR_HANDLER( 0x5678 );
            }

            // 连接到主机，设置重发次数
            RfSetAttempts( RF_MAXATTEMPTS_CON );
        }
    }
}


/* If the transmission failed, send a new packet.
 * This callback does not occur by default since NRF_GZLL_DEFAULT_MAX_TX_ATTEMPTS
 * is 0 (inifinite retransmits)
 */
void nrf_gzll_device_tx_failed(uint32_t pipe, nrf_gzll_device_tx_info_t tx_info)
{
//     DBGTL_LOG_DEC( "rssi   ", tx_info.rssi );
//     DBGTL_LOG_DEC( "failed", tx_info.num_tx_attempts );
//     DBGTL_LOG_DEC( "failed", tx_info.num_channel_switches );
    g_au8RfInfo[0] = tx_info.rssi;
    g_au8RfInfo[1] = tx_info.num_tx_attempts;
    g_au8RfInfo[2] = tx_info.num_channel_switches;

    if( g_bRfConSta )
    {   // RF连接后发送失败次数过多，返回未连接状态
        DBGTL_LOG_DEC( "s_u8TxFailCnt", s_u8TxFailCnt );
        if( s_u8TxFailCnt > RF_TXFAIL_CNT_MAX )
        {
            g_bRfConSta = 0;
            leds_event( LED_EVENT_CON, RfPairedChk() | ((g_pstRunstaVarl->m_u8CurRadioMode)<<4) | g_pstRunstaVarl->m_u8CurRadioCentralNum );

             // 链接丢失，重置命令状态
            g_u16CmdSta       = 0x0000;
            g_u16PkgIdxWanted = 0;
            KeyBoardSendScanKeyCodeStop();
            KeyBoardStop();
            KeyBoardStart( 10 );

            // 连接丢失，设置重发次数
            RfSetAttempts( RF_MAXATTEMPTS_DISCON );

            // 已连接后丢失连接，设置超时时间10s
            XyGzllStop();
            XyGzllStart( 200, s_u8ExtTimeOutBak );
            s_u8ExtTimeOutBak = 10;
        }
        else
        {
            s_u8TxFailCnt ++;
        }
    }
    else
    {   // REQ发送失败，正常，可能没有donggle或距离过远
//         DBGTL_LOG_STR( "nrf_gzll_device_tx_failed", "RF_STA_REQ" );
    }
}

void nrf_gzll_host_rx_data_ready(uint32_t pipe, nrf_gzll_host_rx_info_t rx_info)
{
    DBGTL_LOG_STR( "nrf_gzll_host_rx_data_ready", NULL );
}

// Callbacks not needed in this example.
void nrf_gzll_disabled(void)
{
//     DBGTL_LOG_STR( "nrf_gzll_disabled", NULL );
}

//////////////////////////////////////////////////////////////////////////

static void rf_timer_handler( void )
{
    uint8_t u8SendData;
static uint32 s_u32SendReqCnt = 0;

    if( g_bRfConSta )
    {   // 已连接，发送PING或键盘报文
//        DBGTL_LOG_STR( "rf_timer_handler", "RF_STA_RDY" );
        // 清除req发送计数器
        s_u32SendReqCnt = 0;
        // 如果键盘有键按下，则发送键盘报文
        if( memchk( s_au8KbSendBuf+1, 0x00, INPUT_REPORT_KB_MAX_LEN ) )
        {   // 有按键按下，发送键盘报文
            XyGazellSendPkg( s_au8KbSendBuf, sizeof(s_au8KbSendBuf) );
        }
        else
        {   // 没有键被按下，发送ping
            u8SendData = RF_PKGTYPE_PING;
            XyGazellSendPkg( &u8SendData, 1 );
        }
    }
    else
    {   // 未链接
        DBGTL_LOG_DEC( "s_u32SendReqCnt", s_u32SendReqCnt );
        // 发送REQ
        u8SendData = RF_PKGTYPE_REQ;
        XyGazellSendPkg( &u8SendData, 1 );
        // 是否超时
        s_u32SendReqCnt ++;
        if( s_u32SendReqCnt > s_u32ReqSendCntMax )
        {   // 超时，关闭电源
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
    }
}

//////////////////////////////////////////////////////////////////////////
void XyGzllInit( uint8_t bGzllDongleDel )
{
    static  uint8_t s_au8GzllChTbl[] = NRF_GZLL_DEFAULT_CHANNEL_TABLE;

//     DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[0], GZLL_ADDR_LEN );
//     DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[1], GZLL_ADDR_LEN );
//     DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[2], GZLL_ADDR_LEN );
//     DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[3], GZLL_ADDR_LEN );

    if( bGzllDongleDel == RADIO_RFCH_CLEAR_ALL )
    {
        // 全部为广播地址
        memset( g_pstProductCfg->m_au8DongleAddrList, 0xff, sizeof(g_pstProductCfg->m_au8DongleAddrList) );
        memset( g_pstRunstaVarl->m_au8CurGzlAddr, 0xff, GZLL_ADDR_LEN             );
        APP_ERROR_CHECK( app_sched_event_put( NULL, 0, CfgWrite ) );
    }
    else if( bGzllDongleDel == RADIO_RFCH_CLEAR_CRU )
    {
        // 当天频道为广播地址
        memset( g_pstProductCfg->m_au8DongleAddrList[g_pstRunstaVarl->m_u8CurRadioCentralNum], 0xff, GZLL_ADDR_LEN );
        memset( g_pstRunstaVarl->m_au8CurGzlAddr, 0xff, GZLL_ADDR_LEN             );
        APP_ERROR_CHECK( app_sched_event_put( NULL, 0, CfgWrite ) );
    }
    else if( bGzllDongleDel == RADIO_RFCH_CLEAR_NONE )
    {
        // 从发送到报告失败的时间为重试次数乘以timeslot周期
        // 目前从发送到，成功约十次以内10ms左右，失败72ms

        // Initialize Gazell
        nrf_gzll_init(NRF_GZLL_MODE_DEVICE);
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        nrf_gzll_set_tx_power( NRF_GZLL_TX_POWER_4_DBM );
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        // Attempt sending every packet up to 100 times
        nrf_gzll_set_max_tx_attempts(RF_MAXATTEMPTS_DISCON);
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        nrf_gzll_set_datarate( NRF_GZLL_DATARATE_1MBIT );
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        nrf_gzll_set_timeslot_period( 900 );
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        nrf_gzll_set_timeslots_per_channel( 5 );
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        nrf_gzll_set_channel_table( s_au8GzllChTbl, NRF_GZLL_DEFAULT_CHANNEL_TABLE_SIZE );
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        nrf_gzll_set_device_channel_selection_policy(NRF_GZLL_DEVICE_CHANNEL_SELECTION_POLICY_USE_CURRENT);
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        // Asynchronous mode, more efficient for pairing.
        nrf_gzll_set_sync_lifetime(100000);
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        // 设置地址
        RfSetAddr( g_pstRunstaVarl->m_au8CurGzlAddr );

        // Enable Gazell to start sending over the air
        nrf_gzll_enable();
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );

        // 建立timer
        TimerTaskRegister( &s_stRfTimerTCB, rf_timer_handler );

        // 设置AES加密
        nrf_ecb_init();
        nrf_ecb_set_key( XYGAZELL_AES_KEY );

        // 为快速发送按键，默认连接状态
        g_bRfConSta  = 1;
        s_u8TxFailCnt = RF_TXFAIL_CNT_MAX + 1;  // 第一次发送必须成功，否则进入未连接状态
        leds_event( LED_EVENT_CON, 0 );
    }
    else
    {
        APP_ERROR_HANDLER( NRF_ERROR_INVALID_PARAM );
    }
}

void XyGzllDeinit( void )
{
    nrf_gzll_disable();
    while( true == nrf_gzll_is_enabled() );
}

void XyGzllStart( uint32 u32Interval, uint8 u8TimeOut )
{
    s_u32ReqSendCntMax = u8TimeOut * (1000/u32Interval);    // 超时时间换算成秒
    s_u8ExtTimeOutBak  = u8TimeOut;

    rf_timer_handler();                                     // 立即发送一次，检测rf状态
    TimerTaskStart( &s_stRfTimerTCB, u32Interval );
}

void XyGzllStop( void )
{
    TimerTaskStop( &s_stRfTimerTCB );
}

uint8 XyGzllChkPaired( void )
{
    // 判断是否已配对
    if( memchk( g_pstRunstaVarl->m_au8CurGzlAddr, 0xff, GZLL_ADDR_LEN ) )
    {   // 已配对
        return RFPAIRSTA_PAIRED;
    }
    else
    {   // 未配对
        return RFPAIRSTA_UNPAIRED;
    }
}

int XyGzllGettxFifoPacketCount( void )
{
    return nrf_gzll_get_tx_fifo_packet_count( 0 );
}

int XyGzllKbSendRep( uint8_t *pu8Rep )
{
    uint8 au8SendBuf[INPUT_REPORT_KB_MAX_LEN+1];

    DBGPIN_PULSE( 100 );

    // 组装数据
    au8SendBuf[0] = XYGZL_REPORT_KB_ID;
    memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_KB_MAX_LEN );
    // 连接状态则发送
    if( g_bRfConSta )
    {
        // 备份发送的数据，用于ping时重复发送
        memcpy( s_au8KbSendBuf, au8SendBuf, sizeof(s_au8KbSendBuf) );

        // Load data into TX queue
        XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
    }

    return 0;
}

int XyGzllTpSendRep( uint8_t *pu8Rep )
{
    uint8 au8SendBuf[INPUT_REPORT_MS_MAX_LEN+1];

    au8SendBuf[0] = XYGZL_REPORT_MS_ID;
    memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_MS_MAX_LEN );
    if( g_bRfConSta )
    {
        // Load data into TX queue
        XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
    }

    return 0;
}

int XyGzllMmSendRep( uint8_t *pu8Rep )
{
    uint8 au8SendBuf[INPUT_REPORT_MM_MAX_LEN+1];

    au8SendBuf[0] = XYGZL_REPORT_MM_ID;
    memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_MM_MAX_LEN );
    if( g_bRfConSta )
    {
        // Load data into TX queue
        XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
    }

    return 0;
}

int XyGzllXySendRep( uint8_t *pu8Rep, uint32 u32RepLen )
{
    uint8 au8SendBuf[XYGZL_REPORT_XY_MAX_LEN+1];

    if( u32RepLen > XYGZL_REPORT_XY_MAX_LEN )
    {
        APP_ERROR_HANDLER( 0x4567 );
    }
    memset( au8SendBuf, 0xcc, sizeof(au8SendBuf) );
    au8SendBuf[0] = XYGZL_REPORT_XY_ID;
    memcpy( au8SendBuf+1, pu8Rep, u32RepLen );
    if( g_bRfConSta )
    {
        // Load data into TX queue
        DBGTL_LOG_HEX( "au8SendBuf = ", au8SendBuf, sizeof(au8SendBuf) );
        XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
    }

    return 0;
}
