/* Copyright (c) 2012 Nordic Semiconductor. All Rights Reserved.
 *
 * The information contained herein is property of Nordic Semiconductor ASA.
 * Terms and conditions of usage are described in detail in NORDIC
 * SEMICONDUCTOR STANDARD SOFTWARE LICENSE AGREEMENT.
 *
 * Licensees are granted free, non-transferable use of the information. NO
 * WARRANTY of ANY KIND is provided. This heading must NOT be removed from
 * the file.
 *
 */

/** @file
 *
 * @defgroup ble_sdk_app_hids_mouse_main main.c
 * @{
 * @ingroup ble_sdk_app_hids_mouse
 * @brief HID Mouse Sample Application main file.
 *
 * This file contains is the source code for a sample application using the HID, Battery and Device
 * Information Service for implementing a simple mouse functionality. This application uses the
 * @ref app_scheduler.
 *
 * Also it would accept pairing requests from any peer device. This implementation of the
 * application will not know whether a connected central is a known device or not.
 */

#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// s110
#include "ble_hci.h"

// ble
#include "ble.h"
#include "ble_hids.h"
#include "ble_bas.h"
#include "ble_dis.h"
#include "ble_conn_params.h"
#include "ble_advdata.h"

// chip
#include "nrf_gpio.h"

// app_common

// app
#include "main.h"
#include "hids.h"
#include "xy_device_manager.h"

#include "codetostring.h"

//////////////////////////////////////////////////////////////////////////

#define MANUFACTURER_NAME               "xy3dg12"                                   /**< Manufacturer. Will be passed to Device Information Service. */

#define IS_SRVC_CHANGED_CHARACT_PRESENT 0                                           /**< Include or not the service_changed characteristic. if not enabled, the server's database cannot be changed for the lifetime of the device*/

#define APP_ADV_INTERVAL_FAST           0x0028                                      /**< Fast advertising interval (in units of 0.625 ms. This value corresponds to 25 ms.). */

#define PNP_ID_VENDOR_ID_SOURCE         0x02                                        /**< Vendor ID Source. */
#define PNP_ID_VENDOR_ID                0x5859                                      /**< Vendor ID. */
#define PNP_ID_PRODUCT_ID               0x0002                                      /**< Product ID. */
#define PNP_ID_PRODUCT_VERSION          0x0201                                      /**< Product Version. */

/*lint -emacro(524, MIN_CONN_INTERVAL) // Loss of precision */
#define MIN_CONN_INTERVAL               MSEC_TO_UNITS(7.5, UNIT_1_25_MS)            /**< Minimum connection interval (7.5 ms). */
#define MAX_CONN_INTERVAL               MSEC_TO_UNITS(15, UNIT_1_25_MS)             /**< Maximum connection interval (15 ms). */
#define SLAVE_LATENCY                   25                                          /**< Slave latency. */
#define CONN_SUP_TIMEOUT                MSEC_TO_UNITS(3000, UNIT_10_MS)             /**< Connection supervisory timeout (300 ms). */

#define FIRST_CONN_PARAMS_UPDATE_DELAY  5000                                        /**< Time from initiating event (connect or start of notification) to first time sd_ble_gap_conn_param_update is cal (5 seconds). */
#define NEXT_CONN_PARAMS_UPDATE_DELAY   30000                                       /**< Time between each call to sd_ble_gap_conn_param_update after the first call (30 seconds). */
#define MAX_CONN_PARAM_UPDATE_COUNT     3                                           /**< Number of attempts before giving up the connection parameter negotiation. */

#define SEC_PARAM_TIMEOUT               30                                          /**< Timeout for Pairing Request or Security Request (in seconds). */
#define SEC_PARAM_BOND                  1                                           /**< Perform bonding. */
#define SEC_PARAM_MITM                  0                                           /**< Man In The Middle protection not required. */
//#define SEC_PARAM_IO_CAPABILITIES       BLE_GAP_IO_CAPS_NONE                        /**< No I/O capabilities. */
#define SEC_PARAM_OOB                   0                                           /**< Out Of Band data not available. */
#define SEC_PARAM_MIN_KEY_SIZE          7                                           /**< Minimum encryption key size. */
#define SEC_PARAM_MAX_KEY_SIZE          16                                          /**< Maximum encryption key size. */

#define DEAD_BEEF                       0xDEADBEEF                                  /**< Value used as error code on stack dump, can be used to identify stack location on stack unwind. */

//////////////////////////////////////////////////////////////////////////

static bool                             s_bBleGapAuthKeyReply = false;
static uint8_t                          s_au8BleGapAuthKeyBuf[6];

static uint16_t                         m_conn_handle = BLE_CONN_HANDLE_INVALID;

static uint16_t                         s_u16FastAdvTimeout = 60;

static ble_gap_sec_params_t             m_sec_params;

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;
extern ble_hids_t                       m_hids;                                     /**< Structure used to identify the HID service. */
extern ble_bas_t                        m_bas;                                      /**< Structure used to identify the battery service. */
extern bool                             g_bRfConSta;

//////////////////////////////////////////////////////////////////////////
// 输入配对码
bool BleGapAuthKeyInput( uint8_t u8Key )
{
    int             i;
    uint32_t        err_code;
    const uint8_t c_au8DigitAsciiTable[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', };

    if( s_bBleGapAuthKeyReply )
    {   // 在配对码输入模式
        DBGTL_LOG_HEX( "BleGapAuthKeyInput", &u8Key, 1 );

        if( (u8Key == Keyboard_Return) || (u8Key == Keypad_ENTER) )
        {
            // 未输入的填充'0'
            for( i=0; i<sizeof(s_au8BleGapAuthKeyBuf); i++ )
            {
                if( s_au8BleGapAuthKeyBuf[i] == 0x00 )
                {
                    s_au8BleGapAuthKeyBuf[i] = '0';
               }
            }
            // 发送配对码
            DBGTL_LOG_HEX( "BleGapAuthKeyInput", s_au8BleGapAuthKeyBuf, sizeof(s_au8BleGapAuthKeyBuf) );
            err_code = sd_ble_gap_auth_key_reply(m_conn_handle, BLE_GAP_AUTH_KEY_TYPE_PASSKEY, s_au8BleGapAuthKeyBuf );
            APP_ERROR_CHECK(err_code);
            s_bBleGapAuthKeyReply = false;
            return true;
        }

        //将新配对码放在buffer最后
        if( (u8Key>=Keyboard_1) && (u8Key<=Keyboard_0) )
        {   // 输入区数字，转为ASCII码
            memcpy( s_au8BleGapAuthKeyBuf, s_au8BleGapAuthKeyBuf+1, 5 );
            s_au8BleGapAuthKeyBuf[5] = c_au8DigitAsciiTable[u8Key-Keyboard_1];
        }
        else if( (u8Key>=Keypad_1) && (u8Key<=Keypad_0) )
        {   // 小键盘数字，转为ASCII码
            memcpy( s_au8BleGapAuthKeyBuf, s_au8BleGapAuthKeyBuf+1, 5 );
            s_au8BleGapAuthKeyBuf[5] = c_au8DigitAsciiTable[u8Key-Keypad_1];
        }
        else
        {   // 无效按键，忽略
        }

        return true;
    }
    else
    {   // 不在配对码输入模式
        return false;
    }
}

//////////////////////////////////////////////////////////////////////////

/**@brief Callback function for asserts in the SoftDevice.
 *
 * @details This function will be called in case of an assert in the SoftDevice.
 *
 * @warning This handler is an example only and does not fit a final product. You need to analyze
 *          how your product is supposed to react in case of Assert.
 * @warning On assert from the SoftDevice, the system can only recover on reset.
 *
 * @param[in]   line_num   Line number of the failing ASSERT call.
 * @param[in]   file_name  File name of the failing ASSERT call.
 */
void assert_nrf_callback(uint16_t line_num, const uint8_t * p_file_name)
{
    app_error_handler(DEAD_BEEF, line_num, p_file_name);
}

/**@brief Function for handling a Connection Parameters error.
 *
 * @param[in]   nrf_error   Error code containing information about what went wrong.
 */
static void conn_params_error_handler(uint32_t nrf_error)
{
    APP_ERROR_HANDLER(nrf_error);
}


/**@brief Function for handling the Application's BLE Stack events.
 *
 * @param[in]   p_ble_evt   Bluetooth stack event.
 */
static void on_ble_evt(ble_evt_t * p_ble_evt)
{
    uint32_t        err_code;

    switch (p_ble_evt->header.evt_id)
    {
    case BLE_GAP_EVT_CONNECTED:
        DBGTL_LOG_STR( "on_ble_evt : ", "CONNECTED" );
        m_conn_handle      = p_ble_evt->evt.gap_evt.conn_handle;
        // 链接成功，设置LED状态
        leds_event( LED_EVENT_CON, 0 );
        g_bRfConSta = 1;
#if BOARDTYPE_TP3
        // 打开红点uart
        TrackPointOpenUart();
        // 拉低通讯引脚
        nrf_gpio_cfg_input( UART_TRX_PIN_NUMBER, NRF_GPIO_PIN_PULLDOWN );
#endif
        break;

    case BLE_EVT_TX_COMPLETE:
//            DBGTL_LOG_STR( "on_ble_evt : ", "COMPLETE" );
        break;

    case BLE_GAP_EVT_CONN_PARAM_UPDATE:
        DBGTL_LOG_STR( "on_ble_evt : ", "PARAM_UPDATE" );
        break;

    case BLE_GAP_EVT_DISCONNECTED:
        DBGTL_LOG_STR( "on_ble_evt : ", "DISCONNECTED" );
        // set led
        leds_event( LED_EVENT_CON, RfPairedChk() | (g_pstRunstaVarl->m_u8CurRadioMode<<4) | g_pstRunstaVarl->m_u8CurRadioCentralNum );
        g_bRfConSta = 0;
        s_bBleGapAuthKeyReply = false;
        m_conn_handle = BLE_CONN_HANDLE_INVALID;
        advertising_start( s_u16FastAdvTimeout / 6 );
        break;

    case BLE_GAP_EVT_SEC_PARAMS_REQUEST:
        DBGTL_LOG_STR( "on_ble_evt : ", "BLE_GAP_EVT_SEC_PARAMS_REQUEST" );
        err_code = sd_ble_gap_sec_params_reply(m_conn_handle,
                                               BLE_GAP_SEC_STATUS_SUCCESS,
                                               &m_sec_params);
        APP_ERROR_CHECK(err_code);
        break;

    case BLE_GAP_EVT_AUTH_KEY_REQUEST:
        DBGTL_LOG_STR( "on_ble_evt : ", "KEY_REQUEST" );
        // 需要输入配对码，先清除buffer
        memset( s_au8BleGapAuthKeyBuf, 0x00, sizeof(s_au8BleGapAuthKeyBuf) );
        s_bBleGapAuthKeyReply = true;
        break;

    case BLE_GAP_EVT_TIMEOUT:
        DBGTL_LOG_STR( "on_ble_evt : ", "GAP_EVT_TIMEOUT" );
        if (p_ble_evt->evt.gap_evt.params.timeout.src == BLE_GAP_TIMEOUT_SRC_ADVERTISEMENT)
        {
            DBGTL_LOG_STR( "System power off !!!", "BLE_GAP_EVT_TIMEOUT" );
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
        break;

    case BLE_GATTC_EVT_TIMEOUT:
        DBGTL_LOG_STR( "on_ble_evt : ", "GATTC_EVT_TIMEOUT" );
    case BLE_GATTS_EVT_TIMEOUT:
        DBGTL_LOG_STR( "on_ble_evt : ", "GATTS_EVT_TIMEOUT" );
        // Disconnect on GATT Server and Client timeout events.
        err_code = sd_ble_gap_disconnect(m_conn_handle,
                                         BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
        APP_ERROR_CHECK(err_code);
        break;

    default:
        // No implementation needed.
        break;
    }
}

/**@brief Function for dispatching a BLE stack event to all modules with a BLE stack event handler.
 *
 * @details This function is called from the scheduler in the main loop after a BLE stack
 *          event has been received.
 *
 * @param[in]   p_ble_evt   Bluetooth stack event.
 */
static void ble_evt_dispatch(ble_evt_t * p_ble_evt)
{
//     if( p_ble_evt->header.evt_id != BLE_EVT_TX_COMPLETE )
    {
        DBGTL_LOG_STR( "\r\nble_evt_dispatch ---------------- ", (char *)apcBleEventString[p_ble_evt->header.evt_id] );
    }

    on_ble_evt(p_ble_evt);
    dm_ble_evt_handler(p_ble_evt);
    ble_conn_params_on_ble_evt(p_ble_evt);
    ble_hids_on_ble_evt(&m_hids, p_ble_evt);
    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG) )
    {
        ble_bas_on_ble_evt(&m_bas, p_ble_evt);
    }

    {
        DBGTL_LOG_STR( "ble_evt_dispatch ---------------- ", "Done" );
    }
}


/**@brief Function for dispatching a system event to interested modules.
 *
 * @details This function is called from the System event interrupt handler after a system
 *          event has been received.
 *
 * @param[in]   sys_evt   System stack event.
 */
static void sys_evt_dispatch(uint32_t sys_evt)
{
    DBGTL_LOG_STR( "\r\nsys_evt_dispatch ++++++++++++++++ ", (char *)apcSysEventString[sys_evt] );

    sd_flash_event_handler( sys_evt );

    DBGTL_LOG_STR( "sys_evt_dispatch ++++++++++++++++ ", "Done" );
}

//////////////////////////////////////////////////////////////////////////
/**@brief Function for initializing the BLE stack.
 *
 * @details Initializes the SoftDevice and the BLE event interrupt.
 */
void ble_stack_init( void )
{
    uint32_t err_code;
    ble_enable_params_t ble_enable_params;

    // Initialize the SoftDevice handler module.
    SOFTDEVICE_HANDLER_INIT(NRF_CLOCK_LFCLKSRC_SYNTH_250_PPM, true);

    // Enable BLE stack
    memset(&ble_enable_params, 0, sizeof(ble_enable_params));
    ble_enable_params.gatts_enable_params.service_changed = IS_SRVC_CHANGED_CHARACT_PRESENT;
    err_code = sd_ble_enable(&ble_enable_params);
    APP_ERROR_CHECK(err_code);

    // Register with the SoftDevice handler module for BLE events.
    err_code = softdevice_ble_evt_handler_set(ble_evt_dispatch);
    APP_ERROR_CHECK(err_code);

    // Register with the SoftDevice handler module for BLE events.
    err_code = softdevice_sys_evt_handler_set(sys_evt_dispatch);
    APP_ERROR_CHECK(err_code);
}


/**@brief Function for the Device Manager initialization.
 */
void device_manager_init( uint8_t bonds_delete )
{
    // Clear all bonded centrals if the "delete all bonds" button is pushed.
    dm_init( bonds_delete );

    memset(&m_sec_params, 0, sizeof(ble_gap_sec_params_t));
    m_sec_params.timeout      = SEC_PARAM_TIMEOUT;
    m_sec_params.bond         = SEC_PARAM_BOND;
    m_sec_params.mitm         = SEC_PARAM_MITM;
    if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_BlePairCode )
    {   // 需要输入配对码(解决CSR协议栈问题)
        m_sec_params.io_caps  = BLE_GAP_IO_CAPS_KEYBOARD_ONLY;
    }
    else
    {   // 不需输入配对码
        m_sec_params.io_caps  = BLE_GAP_IO_CAPS_NONE;
    }
    if( !CfgChkKbPinWritten() )
    {   // 如果没有下载过引脚配置，则不能输入配对码
        m_sec_params.io_caps  = BLE_GAP_IO_CAPS_NONE;
    }
#if DBGTL_LOG_FILE_ENABLE
#if BOARDTYPE_NONE
    m_sec_params.io_caps  = BLE_GAP_IO_CAPS_KEYBOARD_ONLY;
#endif
#endif
    m_sec_params.oob          = SEC_PARAM_OOB;
    m_sec_params.min_key_size = SEC_PARAM_MIN_KEY_SIZE;
    m_sec_params.max_key_size = SEC_PARAM_MAX_KEY_SIZE;
}

/**@brief Function for initializing the Connection Parameters module.
 */
void conn_params_init( void )
{
    uint32_t               err_code;
    ble_conn_params_init_t cp_init;

    memset(&cp_init, 0, sizeof(cp_init));

    cp_init.p_conn_params                  = NULL;
    cp_init.first_conn_params_update_delay = FIRST_CONN_PARAMS_UPDATE_DELAY;
    cp_init.next_conn_params_update_delay  = NEXT_CONN_PARAMS_UPDATE_DELAY;
    cp_init.max_conn_params_update_count   = MAX_CONN_PARAM_UPDATE_COUNT;
    cp_init.start_on_notify_cccd_handle    = BLE_GATT_HANDLE_INVALID;
    cp_init.disconnect_on_fail             = false;
    cp_init.evt_handler                    = NULL;
    cp_init.error_handler                  = conn_params_error_handler;

    err_code = ble_conn_params_init(&cp_init);
    APP_ERROR_CHECK(err_code);
}

/**@brief Function for starting advertising.
 */
void advertising_start( uint32_t u32TimeOut )
{
    uint32_t             err_code;
    ble_gap_adv_params_t adv_params;

    DBGTL_LOG_DEC( "advertising_start", u32TimeOut );

    // Initialize advertising parameters with defaults values
    memset(&adv_params, 0, sizeof(adv_params));

    adv_params.type        = BLE_GAP_ADV_TYPE_ADV_IND;
    adv_params.p_peer_addr = NULL;
    adv_params.fp          = BLE_GAP_ADV_FP_ANY;
    adv_params.p_whitelist = NULL;

    //////////////////////////////////////////////////////////////////////////
    ble_gap_whitelist_t  whitelist;
    ble_gap_addr_t       * p_whitelist_addr[BLE_GAP_WHITELIST_ADDR_MAX_COUNT];
    ble_gap_irk_t        * p_whitelist_irk[BLE_GAP_WHITELIST_IRK_MAX_COUNT];

    whitelist.addr_count = BLE_GAP_WHITELIST_ADDR_MAX_COUNT;
    whitelist.irk_count  = BLE_GAP_WHITELIST_IRK_MAX_COUNT;
    whitelist.pp_addrs   = p_whitelist_addr;
    whitelist.pp_irks    = p_whitelist_irk;
    dm_whitelist_create( &whitelist );

    DBGTL_LOG_DEC( "addr_count : ", whitelist.addr_count );
    DBGTL_LOG_DEC( "irk_count  : ", whitelist.irk_count );

    if ((whitelist.addr_count != 0) || (whitelist.irk_count != 0))
    {
        adv_params.fp          = BLE_GAP_ADV_FP_FILTER_SCANREQ;
        adv_params.p_whitelist = &whitelist;

        advertising_init(BLE_GAP_ADV_FLAG_BR_EDR_NOT_SUPPORTED);
    }

    //////////////////////////////////////////////////////////////////////////
    adv_params.interval    = APP_ADV_INTERVAL_FAST;
    adv_params.timeout     = u32TimeOut;

    // Start advertising.
    DBGTL_LOG_DEC( "adv_params.interval ", adv_params.interval );
    DBGTL_LOG_DEC( "adv_params.timeout  ", adv_params.timeout  );
    err_code = sd_ble_gap_adv_start(&adv_params);
    APP_ERROR_CHECK(err_code);
}

/**@brief Function for the GAP initialization.
 *
 * @details This function sets up all the necessary GAP (Generic Access Profile) parameters of the
 *          device including the device name, appearance, and the preferred connection parameters.
 */
void gap_params_init( void )
{
    uint32_t                err_code;
    ble_gap_conn_params_t   gap_conn_params;
    ble_gap_conn_sec_mode_t sec_mode;
    char                    acBleName[32];

    memset( acBleName, 0x00, sizeof(acBleName) );
    if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG )
    {
        strcpy( acBleName, "XYKbms Config" );
    }
    else
    {
        strcpy( acBleName, g_pstProductCfg->m_acBleName );
        acBleName[strlen(acBleName)] = ' ';
        acBleName[strlen(acBleName)] = '1' + g_pstRunstaVarl->m_u8CurRadioCentralNum;
    }
    DBGTL_LOG_STR( "gap_params_init", acBleName );

    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&sec_mode);
    err_code = sd_ble_gap_device_name_set(&sec_mode, (const uint8_t *)acBleName, strlen(acBleName) );
    APP_ERROR_CHECK(err_code);

    err_code = sd_ble_gap_appearance_set(BLE_APPEARANCE_HID_KEYBOARD);
    APP_ERROR_CHECK(err_code);

    memset(&gap_conn_params, 0, sizeof(gap_conn_params));

    gap_conn_params.min_conn_interval = MIN_CONN_INTERVAL;
    gap_conn_params.max_conn_interval = MAX_CONN_INTERVAL;
    gap_conn_params.slave_latency     = SLAVE_LATENCY;
    gap_conn_params.conn_sup_timeout  = CONN_SUP_TIMEOUT;

    err_code = sd_ble_gap_ppcp_set(&gap_conn_params);
    APP_ERROR_CHECK(err_code);
}


/**@brief Function for initializing the Advertising functionality.
 *
 * @details Encodes the required advertising data and passes it to the stack.
 *          Also builds a structure to be passed to the stack when starting advertising.
 *
 * @param[in]  adv_flags  Indicates which type of advertisement to use, see @ref BLE_GAP_DISC_MODES.
 */
void advertising_init( uint8_t adv_flags )
{
    uint32_t      err_code;
    ble_advdata_t advdata;
    ble_gap_addr_t                    m_ble_addr;                                    /**< Variable for getting and setting of BLE device address. */

    ble_uuid_t adv_uuids[] =
{
    { BLE_UUID_HUMAN_INTERFACE_DEVICE_SERVICE, BLE_UUID_TYPE_BLE },
    { BLE_UUID_BATTERY_SERVICE,                BLE_UUID_TYPE_BLE }
};

static bool s_bBleAddrSet = false;

    DBGTL_LOG_FUN_ENABLE( 1 );

    DBGTL_LOG_DEC( "advertising_init", adv_flags );

    // 5个信道需要5个地址
    if( !s_bBleAddrSet )
    {
        s_bBleAddrSet = true;

        err_code = sd_ble_gap_address_get(&m_ble_addr);
        APP_ERROR_CHECK(err_code);

        DBGTL_LOG_HEX( "m_ble_addr.addr_type", &m_ble_addr.addr_type, sizeof(m_ble_addr.addr_type) );
        DBGTL_LOG_HEX( "m_ble_addr.addr     ",  m_ble_addr.addr,      sizeof(m_ble_addr.addr)      );

        if( m_ble_addr.addr[5] < 0xf0 )
        {
            m_ble_addr.addr[5] += g_pstRunstaVarl->m_u8CurRadioCentralNum;
        }
        else
        {
            m_ble_addr.addr[5] -= g_pstRunstaVarl->m_u8CurRadioCentralNum;
        }
        DBGTL_LOG_HEX( "m_ble_addr.addr     ",  m_ble_addr.addr,       sizeof(m_ble_addr.addr)     );

        err_code = sd_ble_gap_address_set(BLE_GAP_ADDR_CYCLE_MODE_NONE, &m_ble_addr);
        APP_ERROR_CHECK(err_code);
    }

    // Build and set advertising data
    memset(&advdata, 0, sizeof(advdata));

    advdata.name_type               = BLE_ADVDATA_FULL_NAME;
    advdata.include_appearance      = true;
    advdata.flags.size              = sizeof(adv_flags);
    advdata.flags.p_data            = &adv_flags;
    advdata.uuids_complete.uuid_cnt = sizeof(adv_uuids) / sizeof(adv_uuids[0]);
    advdata.uuids_complete.p_uuids  = adv_uuids;

    err_code = ble_advdata_set(&advdata, NULL);
    APP_ERROR_CHECK(err_code);

    DBGTL_LOG_FUN_RESTORE();
}


/**@brief Function for initializing Device Information Service.
 */
void dis_init( void )
{
    uint32_t         err_code;
    ble_dis_init_t   dis_init_obj;
    ble_dis_pnp_id_t pnp_id;

    pnp_id.vendor_id_source = PNP_ID_VENDOR_ID_SOURCE;
    pnp_id.vendor_id        = PNP_ID_VENDOR_ID;
    pnp_id.product_id       = PNP_ID_PRODUCT_ID;
    pnp_id.product_version  = PNP_ID_PRODUCT_VERSION;

    memset(&dis_init_obj, 0, sizeof(dis_init_obj));

    ble_srv_ascii_to_utf8(&dis_init_obj.manufact_name_str, MANUFACTURER_NAME);
    dis_init_obj.p_pnp_id = &pnp_id;

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&dis_init_obj.dis_attr_md.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS  (&dis_init_obj.dis_attr_md.write_perm);

    err_code = ble_dis_init(&dis_init_obj);
    APP_ERROR_CHECK(err_code);
}

uint8 BleChkPaired( void )
{
    ble_gap_whitelist_t  whitelist;
    ble_gap_addr_t       * p_whitelist_addr[BLE_GAP_WHITELIST_ADDR_MAX_COUNT];
    ble_gap_irk_t        * p_whitelist_irk[BLE_GAP_WHITELIST_IRK_MAX_COUNT];

    DBGTL_LOG_STR( "BleChkPaired", NULL );

    whitelist.addr_count = BLE_GAP_WHITELIST_ADDR_MAX_COUNT;
    whitelist.irk_count  = BLE_GAP_WHITELIST_IRK_MAX_COUNT;
    whitelist.pp_addrs   = p_whitelist_addr;
    whitelist.pp_irks    = p_whitelist_irk;
    dm_whitelist_create( &whitelist );

    DBGTL_LOG_DEC( "addr_count : ", whitelist.addr_count );
    DBGTL_LOG_DEC( "irk_count  : ", whitelist.irk_count );

    if ((whitelist.addr_count != 0) || (whitelist.irk_count != 0))
    {
        return RFPAIRSTA_PAIRED;
    }
    else
    {
        return RFPAIRSTA_UNPAIRED;
    }
}
