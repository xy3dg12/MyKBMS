
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// ble
#include "ble_hids.h"

// chip

// app_common

// app
#include "main.h"

//////////////////////////////////////////////////////////////////////////
#define INPUT_REPORT_XY_INDEX               0
#define INPUT_REPORT_COUNT                  1                               /**< Number of input reports in this application. */

#define OUTPUT_REPORT_XY_INDEX              0
#define OUTPUT_REPORT_COUNT                 1                               /**< Number of out reports in this application. */

#define INOUT_REP_REF_XY_REF_ID             2                               /**< Id of 自定义控制器. */

#define INOUT_REPORT_XY_MAX_LEN             18                              // 自定义控制器报告长度   只通过gazell发送，加报告ID一共16字节，由AES加密发送

#define BASE_USB_HID_SPEC_VERSION       0x0101                              /**< Version number of base USB HID Specification implemented by this application. */

//////////////////////////////////////////////////////////////////////////

       ble_hids_t                       m_hids;                                     /**< Structure used to identify the HID service. */

extern volatile bool                    g_bRfConSta;

static const uint8_t report_map_data[] =
{
//-----------------------自定义部分报告描述符----------------------------
    0x06, 0x00, 0xff,                       // USAGE_PAGE (Vendor defined page 1)
    0x09, 0x00,                             // USAGE (Vendor Usage 1)

        0xa1, 0x01,                         // COLLECTION (Application)
        0x85, INOUT_REP_REF_XY_REF_ID,      // Report ID

        0x15, 0x00,                         // LOGICAL_MINIMUM (0)
        0x25, 0xff,                         // LOGICAL_MAXIMUM (255)
        0x75, 0x08,                         // REPORT_SIZE (8 bit)
        0x95, INOUT_REPORT_XY_MAX_LEN,      // REPORT_COUNT
        0x09, 0x00,                         // USAGE (Vendor Usage 1)
        0x81, 0x02,                         // INPUT (Data,Var,Abs)
        0x09, 0x00,                         // USAGE (Vendor Usage 1)
        0x91, 0x02,                         // OUTPUT (Data,Var,Abs)

        0xc0,                               // END_COLLECTION
};

//////////////////////////////////////////////////////////////////////////
/**@brief Function for handling the HID Report Characteristic Write event.
 *
 * @param[in]   p_evt   HID service event.
 */
static void on_hid_rep_char_write(ble_hids_evt_t *p_evt)
{
    uint32_t err_code;
    uint16_t u16RecvLen;
    uint8_t  au8RecvBuf[32];
    uint8_t  report_index = p_evt->params.char_write.char_id.rep_index;

//    DBGTL_LOG_HEX( "p_evt->params.char_write.char_id.rep_type", &(p_evt->params.char_write.char_id.rep_type), 1 );

    if (p_evt->params.char_write.char_id.rep_type == BLE_HIDS_REP_TYPE_OUTPUT)
    {

//        DBGTL_LOG_HEX( "report_index", &(report_index), 1 );
        u16RecvLen = sizeof(au8RecvBuf);
        err_code = ble_hids_outp_rep_get(&m_hids,
                                         report_index,
                                         &u16RecvLen,
                                         0,
                                         au8RecvBuf);
        APP_ERROR_CHECK(err_code);

        DBGTL_LOG_HEX( "ble_hids_outp_rep_get", au8RecvBuf, u16RecvLen );
        APP_ERROR_CHECK( app_sched_event_put( au8RecvBuf, u16RecvLen, radio_recv_pack ) );
    }
}

/**@brief Function for handling Service errors.
 *
 * @details A pointer to this function will be passed to each service which may need to inform the
 *          application about an error.
 *
 * @param[in]   nrf_error   Error code containing information about what went wrong.
 */
static void service_error_handler(uint32_t nrf_error)
{
    APP_ERROR_HANDLER(nrf_error);
}

/**@brief Function for handling HID events.
 *
 * @details This function will be called for all HID events which are passed to the application.
 *
 * @param[in]   p_hids  HID service structure.
 * @param[in]   p_evt   Event received from the HID service.
 */
static void on_hids_evt(ble_hids_t * p_hids, ble_hids_evt_t *p_evt)
{
    switch (p_evt->evt_type)
    {
    case BLE_HIDS_EVT_BOOT_MODE_ENTERED:
        APP_ERROR_HANDLER( 0x1111 );
        break;

    case BLE_HIDS_EVT_REPORT_MODE_ENTERED:
        APP_ERROR_HANDLER( 0x2222 );
        break;

    case BLE_HIDS_EVT_REP_CHAR_WRITE:
        on_hid_rep_char_write(p_evt);
        break;

    case BLE_HIDS_EVT_NOTIF_ENABLED:
        DBGTL_LOG_STR( "on_hids_evt", "BLE_HIDS_EVT_NOTIF_ENABLED" );
        DBGTL_LOG_DEC( "BLE_HIDS_EVT_NOTIF_ENABLED rep_type ", p_evt->params.notification.char_id.rep_type  );
        DBGTL_LOG_DEC( "BLE_HIDS_EVT_NOTIF_ENABLED rep_index", p_evt->params.notification.char_id.rep_index );
        break;

    default:
        // No implementation needed.
        break;
    }
}

/**@brief Function for initializing HID Service.
 */
void hids_init( void )
{
    uint32_t                   err_code;
    ble_hids_init_t            hids_init_obj;

    ble_hids_inp_rep_init_t   *p_input_report;
    ble_hids_inp_rep_init_t    inp_rep_array[INPUT_REPORT_COUNT];

    ble_hids_outp_rep_init_t   output_report_array[OUTPUT_REPORT_COUNT];
    ble_hids_outp_rep_init_t  *p_output_report;

    uint8_t                    hid_info_flags;

    // Initialize HID Service
    // 自定义输入
    p_input_report                      = &inp_rep_array[INPUT_REPORT_XY_INDEX];
    p_input_report->max_len             = INOUT_REPORT_XY_MAX_LEN;
    p_input_report->rep_ref.report_id   = INOUT_REP_REF_XY_REF_ID;
    p_input_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_INPUT;
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.cccd_write_perm);
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.write_perm);
    // 自定义输出
    p_output_report                      = &output_report_array[OUTPUT_REPORT_XY_INDEX];
    p_output_report->max_len             = INOUT_REPORT_XY_MAX_LEN;
    p_output_report->rep_ref.report_id   = INOUT_REP_REF_XY_REF_ID;
    p_output_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_OUTPUT;
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_output_report->security_mode.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_output_report->security_mode.write_perm);

    hid_info_flags = HID_INFO_FLAG_REMOTE_WAKE_MSK | HID_INFO_FLAG_NORMALLY_CONNECTABLE_MSK;

    memset(&hids_init_obj, 0, sizeof(hids_init_obj));

    hids_init_obj.evt_handler                    = on_hids_evt;
    hids_init_obj.error_handler                  = service_error_handler;
    hids_init_obj.is_kb                          = true;
    hids_init_obj.is_mouse                       = true;
    hids_init_obj.inp_rep_count                  = INPUT_REPORT_COUNT;
    hids_init_obj.p_inp_rep_array                = inp_rep_array;
    hids_init_obj.outp_rep_count                 = OUTPUT_REPORT_COUNT;
    hids_init_obj.p_outp_rep_array               = output_report_array;
    hids_init_obj.feature_rep_count              = 0;
    hids_init_obj.p_feature_rep_array            = NULL;
    hids_init_obj.rep_map.data_len               = sizeof(report_map_data);
    hids_init_obj.rep_map.p_data                 = (uint8_t *)report_map_data;
    hids_init_obj.hid_information.bcd_hid        = BASE_USB_HID_SPEC_VERSION;
    hids_init_obj.hid_information.b_country_code = 0;
    hids_init_obj.hid_information.flags          = hid_info_flags;
    hids_init_obj.included_services_count        = 0;
    hids_init_obj.p_included_services_array      = NULL;

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.rep_map.security_mode.read_perm                  );
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(    &hids_init_obj.rep_map.security_mode.write_perm                 );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.hid_information.security_mode.read_perm          );
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(    &hids_init_obj.hid_information.security_mode.write_perm         );

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_kb_inp_rep.cccd_write_perm    );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_kb_inp_rep.read_perm          );
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(    &hids_init_obj.security_mode_boot_kb_inp_rep.write_perm         );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_kb_outp_rep.read_perm         );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_kb_outp_rep.write_perm        );

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_mouse_inp_rep.cccd_write_perm );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_mouse_inp_rep.read_perm       );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_boot_mouse_inp_rep.write_perm      );

    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_protocol.read_perm                 );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_protocol.write_perm                );
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(    &hids_init_obj.security_mode_ctrl_point.read_perm               );
    BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(  &hids_init_obj.security_mode_ctrl_point.write_perm              );

    err_code = ble_hids_init(&m_hids, &hids_init_obj);
    APP_ERROR_CHECK(err_code);
}

int HidsXySendRep( uint8_t *pu8Rep, uint32_t u32RepLen )
{
    uint32_t err_code;
    uint8    au8SendBuf[INOUT_REPORT_XY_MAX_LEN];

    if( u32RepLen > INOUT_REPORT_XY_MAX_LEN )
    {
        APP_ERROR_HANDLER( 0x4567 );
    }

    if( g_bRfConSta )
    {
        memset( au8SendBuf, 0xcc, sizeof(au8SendBuf) );
        memcpy( au8SendBuf, pu8Rep, u32RepLen );

        DBGTL_LOG_HEX( "HidsXySendRep", au8SendBuf, INOUT_REPORT_XY_MAX_LEN );
        err_code = ble_hids_inp_rep_send( &m_hids, INPUT_REPORT_XY_INDEX, INOUT_REPORT_XY_MAX_LEN, pu8Rep );
        if ((err_code != NRF_SUCCESS) &&
            (err_code != NRF_ERROR_INVALID_STATE) &&
            (err_code != BLE_ERROR_NO_TX_BUFFERS) &&
            (err_code != BLE_ERROR_GATTS_SYS_ATTR_MISSING)
        )
        {
            APP_ERROR_HANDLER(err_code);
        }
    }

    return 0;
}
