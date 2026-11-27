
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

// app_common

// app
#include "main.h"   // from app

//////////////////////////////////////////////////////////////////////////
void XyGazellSendPkg( void *pvSendBuf, uint32_t u32SendLen );
void radio_recv_pack( void * p_event_data, uint16_t event_size );

#define XYGAZELL_AES_KEY                "xy3dg12xy3dg12xy"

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

#define RF_TIMER_INTERVAL               10

static TIMER_TASK_TCB                   s_stRfTimerTCB;

extern volatile bool                    g_bRfConSta;
extern bool                             g_bPkgIdxSync;

extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

//////////////////////////////////////////////////////////////////////////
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

static void RfSetAddr( uint8_t *pu8Addr )
{
    uint32_t u32Addr0;

    DBGTL_LOG_FUN_ENABLE( 1 );

    nrf_gzll_disable();
    while( true == nrf_gzll_is_enabled() );

    nrf_gzll_set_base_address_0( MAKE_U32_LITENDIAN(pu8Addr+1) );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );
    nrf_gzll_set_address_prefix_byte( 0, pu8Addr[0] );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    u32Addr0 = nrf_gzll_get_base_address_0();
    DBGTL_LOG_HEX( "ADDR0 : ", &u32Addr0, 4 );
    u32Addr0 = u32Addr0;    // make compiler happy

    nrf_gzll_enable();
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    DBGTL_LOG_FUN_RESTORE();
}

//////////////////////////////////////////////////////////////////////////
// If an ACK was received, we send another packet.
void  nrf_gzll_device_tx_success(uint32_t pipe, nrf_gzll_device_tx_info_t tx_info)
{
    uint8_t au8RecvBuf[32];
    uint32_t u32RecvLen = 32;

    DBGTL_LOG_FUN_ENABLE( 0 );

    DBGTL_LOG_DEC( "success", tx_info.num_tx_attempts );

    // 是否有返回数据
    if (tx_info.payload_received_in_ack)
    {
        // if data received attached to the ack, pop them.
        nrf_gzll_fetch_packet_from_rx_fifo(pipe, au8RecvBuf, &u32RecvLen);
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );
        DBGTL_LOG_HEX( "nrf_gzll_fetch_packet_from_rx_fifo", au8RecvBuf, u32RecvLen );

        if( g_bRfConSta )
        {   // 已连接，则发送收到的数据到应用层
            if( u32RecvLen < 32 )
            {
                APP_ERROR_CHECK( app_sched_event_put( au8RecvBuf, u32RecvLen, radio_recv_pack ) );
            }
        }
        else
        {   // 未连接，如果收到的是dongle地址，则设置为本机地址，设置连接标志
            if( u32RecvLen == 5 )
            {
                g_bRfConSta = true;
                RfSetAddr( au8RecvBuf );
                
                // 记录dongle地址
                memcpy( g_pstRunstaVarl->m_au8CurGzlAddr, au8RecvBuf, GZLL_ADDR_LEN );
            }
        }
    }

    DBGTL_LOG_FUN_RESTORE();
}

/* If the transmission failed, send a new packet.
 * This callback does not occur by default since NRF_GZLL_DEFAULT_MAX_TX_ATTEMPTS
 * is 0 (inifinite retransmits)
 */
void nrf_gzll_device_tx_failed(uint32_t pipe, nrf_gzll_device_tx_info_t tx_info)
{
    g_bRfConSta = false;

    DBGTL_LOG_DEC( "failed", tx_info.num_tx_attempts );
    DBGTL_LOG_DEC( "failed", tx_info.num_channel_switches );
}

void nrf_gzll_host_rx_data_ready(uint32_t pipe, nrf_gzll_host_rx_info_t rx_info)
{
    DBGTL_LOG_STR( "nrf_gzll_host_rx_data_ready", NULL );
}

// Callbacks not needed in this example.
void nrf_gzll_disabled(void)
{
    DBGTL_LOG_STR( "nrf_gzll_disabled", NULL );
}


//////////////////////////////////////////////////////////////////////////
static void rf_timeout_handler( void )
{
    uint8_t u8SendTemp;
extern uint16 g_u16PkgIdxWanted;

    if( g_bRfConSta )
    {   // 已连接，未开始升级则发送ping
        if( g_bPkgIdxSync )
        {
            //顺序递增u16PkgIdx
            XyGazellSendPkg( "\x04\x11\x22\x33\x44\x55\x66\x77\x88\x99\xaa\xbb\xcc\xdd\xee\xff", 16);
        }
        else
        {
            u8SendTemp = RF_PKGTYPE_PING;
            XyGazellSendPkg( &u8SendTemp, 1 );
        }
    }
    else
    {   // 未连接，发送req，获取dongle地址
        u8SendTemp = RF_PKGTYPE_REQ;
        XyGazellSendPkg( &u8SendTemp, 1 );
    }
}

void Boot_XyGzllInit( void )
{
static  uint8_t s_au8GzlChannelTable[] = NRF_GZLL_DEFAULT_CHANNEL_TABLE;

    g_bRfConSta = false;

    // Initialize Gazell
    nrf_gzll_init(NRF_GZLL_MODE_DEVICE);
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    nrf_gzll_set_tx_power( NRF_GZLL_TX_POWER_4_DBM );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    // Attempt sending every packet up to 300 times
    nrf_gzll_set_max_tx_attempts(300);
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    nrf_gzll_set_datarate( NRF_GZLL_DATARATE_1MBIT );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    nrf_gzll_set_timeslot_period( 700 );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    nrf_gzll_set_timeslots_per_channel( 5 );
    APP_ERROR_CHECK( nrf_gzll_get_error_code() );

    nrf_gzll_set_channel_table( s_au8GzlChannelTable, NRF_GZLL_DEFAULT_CHANNEL_TABLE_SIZE );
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

    // 启动Timer
    TimerTaskRegister( &s_stRfTimerTCB, rf_timeout_handler );

    // 设置AES加密
    nrf_ecb_init();
    nrf_ecb_set_key( XYGAZELL_AES_KEY );
}

void Boot_XyGzllStop( void )
{
    TimerTaskStop( &s_stRfTimerTCB );
}

void Boot_XyGzllStart( void )
{
    TimerTaskStart( &s_stRfTimerTCB, RF_TIMER_INTERVAL );
}

void XyGazellSendPkg( void *pvSendBuf, uint32_t u32SendLen )
{
    uint8 au8SendBufAes[16];

//     DBGTL_LOG_HEX( "XyGazellSendPkg", pvSendBuf, 4 );

    xygazell_random_numbers_generate( au8SendBufAes, sizeof(au8SendBufAes) );
    memcpy( au8SendBufAes, pvSendBuf, u32SendLen );
    nrf_ecb_crypt( au8SendBufAes, au8SendBufAes );
    if( false == nrf_gzll_add_packet_to_tx_fifo( 0,
                                                 au8SendBufAes,
                                                 16 ) )
    {
//         APP_ERROR_CHECK( nrf_gzll_get_error_code() );
        nrf_gzll_reset_error_code();
    }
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
