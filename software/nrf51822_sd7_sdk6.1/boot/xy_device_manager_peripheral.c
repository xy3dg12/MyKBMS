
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

// app_common

// app
#include "main.h"
#include "hids.h"
#include "xy_device_manager.h"

#include "codetostring.h"

//////////////////////////////////////////////////////////////////////////

#define UNASSIGNED              0xFF        /**< Peer instance is unassigned/unused. */
#define IRK_ENTRY               0x01        /**< Peer instance has IRK as identification information. */
#define ADDR_ENTRY              0x02        /**< Peer instance has address as identification information. */

#define INVALID_ADDR_TYPE       0xFF        /**< Identifier for an invalid address type. */
#define DIV_INIT_VAL            0xFFFF      /**< Initial value for diversifier. */

//////////////////////////////////////////////////////////////////////////

static peer_id_t                        s_stPeerID;         /**< Table to maintain bonded devices' identification information, an instance is allocated in the table when a device is bonded and freed when bond information is deleted. */
static bond_context_t                   s_stBondContex;     /**< Table to maintain bond information for active peers. */
static dm_gatts_context_t               s_stGattsContex;    /**< Table for service information for active connection instances. */

static uint16_t                         s_hConnHandle;

static TIMER_TASK_TCB                   s_stPairedDataSaveTimerTCB;

//////////////////////////////////////////////////////////////////////////
#if DBGTL_LOG_FILE_ENABLE
void dm_paired_data_disp( void )
{
    uint8_t  sys_data[DM_GATT_SERVER_ATTR_MAX_SIZE];
    uint16_t attr_len;

    DBGTL_LOG_HEX( "s_hConnHandle", &s_hConnHandle, sizeof(s_hConnHandle) );

    attr_len = DM_GATT_SERVER_ATTR_MAX_SIZE;
    APP_ERROR_CHECK( sd_ble_gatts_sys_attr_get( s_hConnHandle, sys_data, &attr_len) );

    DBGTL_LOG_DEC( "attr_len  ", attr_len );
    DBGTL_LOG_HEX( "attributes", sys_data, attr_len );
}
#endif

static void dm_paired_data_save( void )
{
    uint8_t  sys_data[DM_GATT_SERVER_ATTR_MAX_SIZE];
    uint16_t attr_len;

    TimerTaskStop( &s_stPairedDataSaveTimerTCB );

    attr_len = DM_GATT_SERVER_ATTR_MAX_SIZE;
    APP_ERROR_CHECK( sd_ble_gatts_sys_attr_get( s_hConnHandle, sys_data, &attr_len) );

    s_stGattsContex.size = attr_len;
    memcpy( s_stGattsContex.attributes, sys_data, attr_len );
    DBGTL_LOG_DEC( "size", s_stGattsContex.size );
    DBGTL_LOG_MEMDUMP8( "attributes", (uint32_t)s_stGattsContex.attributes, s_stGattsContex.size );
}

void dm_ble_evt_handler(ble_evt_t * p_ble_evt)
{
    switch (p_ble_evt->header.evt_id)
    {
    case BLE_GAP_EVT_CONNECTED:
        DBGTL_LOG_DEC( "irk_match    ", p_ble_evt->evt.gap_evt.params.connected.irk_match );
        DBGTL_LOG_DEC( "irk_match_idx", p_ble_evt->evt.gap_evt.params.connected.irk_match_idx );
        DBGTL_LOG_HEX( "peer_addr    ", &(p_ble_evt->evt.gap_evt.params.connected.peer_addr), sizeof(p_ble_evt->evt.gap_evt.params.connected.peer_addr) );
        s_hConnHandle        = p_ble_evt->evt.gap_evt.conn_handle;
        s_stPeerID.peer_addr = p_ble_evt->evt.gap_evt.params.connected.peer_addr;
        break;

    case BLE_GAP_EVT_DISCONNECTED:
        DBGTL_LOG_DEC( "disconnected.reason", p_ble_evt->evt.gap_evt.params.disconnected.reason );
        DBGTL_LOG_STR( "disconnected.reason", (char *)apcHciErrCodeString[p_ble_evt->evt.gap_evt.params.disconnected.reason] );
        break;

    case BLE_GAP_EVT_SEC_INFO_REQUEST:
        DBGTL_LOG_HEX( "local_enc_info", &(s_stBondContex.local_enc_info), sizeof(&s_stBondContex.local_enc_info) );
        APP_ERROR_CHECK( sd_ble_gap_sec_info_reply(p_ble_evt->evt.gap_evt.conn_handle,
                                                   &s_stBondContex.local_enc_info,
                                                   NULL) );
        break;

    case BLE_GAP_EVT_AUTH_STATUS:
        if( p_ble_evt->evt.gap_evt.params.auth_status.auth_status == BLE_GAP_SEC_STATUS_SUCCESS )
        {
            s_stPeerID.div = p_ble_evt->evt.gap_evt.params.auth_status.periph_keys.enc_info.div;

            if (s_stPeerID.peer_addr.addr_type != BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_RESOLVABLE)
            {
                s_stPeerID.id_bitmap &= (~ADDR_ENTRY);
            }
            if (p_ble_evt->evt.gap_evt.params.auth_status.central_kex.irk == 1)
            {
                s_stPeerID.irk = p_ble_evt->evt.gap_evt.params.auth_status.central_keys.irk;
                s_stPeerID.id_bitmap &= (~IRK_ENTRY);
            }
            DBGTL_LOG_HEX( "irk      ", &(s_stPeerID.irk),       sizeof(s_stPeerID.irk)       );
            DBGTL_LOG_HEX( "peer_addr", &(s_stPeerID.peer_addr), sizeof(s_stPeerID.peer_addr) );
            DBGTL_LOG_HEX( "div      ", &(s_stPeerID.div),       sizeof(s_stPeerID.div)       );
            DBGTL_LOG_HEX( "id_bitmap", &(s_stPeerID.id_bitmap), sizeof(s_stPeerID.id_bitmap) );

            s_stBondContex.peer_kex       = p_ble_evt->evt.gap_evt.params.auth_status.central_kex;
            s_stBondContex.local_kex      = p_ble_evt->evt.gap_evt.params.auth_status.periph_kex;
            s_stBondContex.local_enc_info = p_ble_evt->evt.gap_evt.params.auth_status.periph_keys.enc_info;
            DBGTL_LOG_HEX( "peer_kex      ", &(s_stBondContex.peer_kex),       sizeof(s_stBondContex.peer_kex)       );
            DBGTL_LOG_HEX( "local_kex     ", &(s_stBondContex.local_kex),      sizeof(s_stBondContex.local_kex)      );
            DBGTL_LOG_HEX( "local_enc_info", &(s_stBondContex.local_enc_info), sizeof(s_stBondContex.local_enc_info) );

            TimerTaskStart( &s_stPairedDataSaveTimerTCB, 10*1000 );
        }
        else
        {
            switch( p_ble_evt->evt.gap_evt.params.auth_status.auth_status )
            {
            case BLE_GAP_SEC_STATUS_SUCCESS             :     /**< Successful parameters. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_SUCCESS" );
                break;
            case BLE_GAP_SEC_STATUS_TIMEOUT             :     /**< Procedure timed out. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_TIMEOUT" );
                break;
            case BLE_GAP_SEC_STATUS_PDU_INVALID         :     /**< Invalid PDU received. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_PDU_INVALID" );
                break;
            case BLE_GAP_SEC_STATUS_PASSKEY_ENTRY_FAILED:     /**< Passkey entry failed (user cancelled or other). */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_PASSKEY_ENTRY_FAILED" );
                break;
            case BLE_GAP_SEC_STATUS_OOB_NOT_AVAILABLE   :     /**< Out of Band Key not available. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_OOB_NOT_AVAILABLE" );
                break;
            case BLE_GAP_SEC_STATUS_AUTH_REQ            :     /**< Authentication requirements not met. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_AUTH_REQ" );
                break;
            case BLE_GAP_SEC_STATUS_CONFIRM_VALUE       :     /**< Confirm value failed. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_CONFIRM_VALUE" );
                break;
            case BLE_GAP_SEC_STATUS_PAIRING_NOT_SUPP    :     /**< Pairing not supported.  */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_PAIRING_NOT_SUPP" );
                break;
            case BLE_GAP_SEC_STATUS_ENC_KEY_SIZE        :     /**< Encryption key size. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_ENC_KEY_SIZE" );
                break;
            case BLE_GAP_SEC_STATUS_SMP_CMD_UNSUPPORTED :     /**< Unsupported SMP command. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_SMP_CMD_UNSUPPORTED" );
                break;
            case BLE_GAP_SEC_STATUS_UNSPECIFIED         :     /**< Unspecified reason. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_UNSPECIFIED" );
                break;
            case BLE_GAP_SEC_STATUS_REPEATED_ATTEMPTS   :     /**< Too little time elapsed since last attempt. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_REPEATED_ATTEMPTS" );
                break;
            case BLE_GAP_SEC_STATUS_INVALID_PARAMS      :     /**< Invalid parameters. */
                DBGTL_LOG_STR( "auth_status", "BLE_GAP_SEC_STATUS_INVALID_PARAMS" );
                break;
            default:
                DBGTL_LOG_STR( "auth_status", "default" );
                APP_ERROR_HANDLER(0x4579);
                break;
            }
        }
        break;

    case BLE_GAP_EVT_CONN_SEC_UPDATE:
    case BLE_GATTS_EVT_SYS_ATTR_MISSING:
        if( s_stGattsContex.size )
        {
            APP_ERROR_CHECK( sd_ble_gatts_sys_attr_set( s_hConnHandle, s_stGattsContex.attributes, s_stGattsContex.size ) );
        }
        else
        {
            APP_ERROR_CHECK( sd_ble_gatts_sys_attr_set( s_hConnHandle, NULL, 0 ) );
        }
        break;

    default:
        break;
    }
}

void dm_init( uint8_t bonds_delete )
{
    s_hConnHandle = BLE_CONN_HANDLE_INVALID;

    memset(s_stPeerID.peer_addr.addr, 0, BLE_GAP_ADDR_LEN   );
    memset(s_stPeerID.irk.irk,        0, BLE_GAP_SEC_KEY_LEN);
    //Initialize the address type to invalid.
    s_stPeerID.peer_addr.addr_type = INVALID_ADDR_TYPE;
    //Initialize the identification bit map to unassigned.
    s_stPeerID.id_bitmap           = UNASSIGNED;
    // Initialize diversifier.
    s_stPeerID.div                 = DIV_INIT_VAL;

    memset( &s_stBondContex,  0xff, sizeof(s_stBondContex)  );

    memset( &s_stGattsContex, 0x00, sizeof(s_stGattsContex) );

    DBGTL_LOG_DEC( "s_stPeerID     ", sizeof(s_stPeerID)      );
    DBGTL_LOG_DEC( "s_stBondContex ", sizeof(s_stBondContex)  );
    DBGTL_LOG_DEC( "s_stGattsContex", sizeof(s_stGattsContex) );

    TimerTaskRegister( &s_stPairedDataSaveTimerTCB, dm_paired_data_save );
}

void dm_whitelist_create( ble_gap_whitelist_t *p_whitelist )
{
    uint32_t addr_count = 0;
    uint32_t irk_count  = 0;

    if ((s_stPeerID.id_bitmap & IRK_ENTRY) == 0)
    {
        p_whitelist->pp_irks[irk_count] = &s_stPeerID.irk;
        irk_count++;
    }

    if ((s_stPeerID.id_bitmap & ADDR_ENTRY) == 0)
    {
        p_whitelist->pp_addrs[addr_count] = &s_stPeerID.peer_addr;
        addr_count++;
    }

    p_whitelist->addr_count = addr_count;
    p_whitelist->irk_count  = irk_count;
}
