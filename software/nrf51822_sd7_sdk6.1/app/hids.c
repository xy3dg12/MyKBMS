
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
#include "hids.h"
#include "xy_device_manager.h"

//////////////////////////////////////////////////////////////////////////

       ble_hids_t                       m_hids;                             /**< Structure used to identify the HID service. */

extern bool                             g_bRfConSta;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

static const uint8_t report_map_data[] =
{
//-------------键盘部分报告描述符----------------
    //表示用途页为通用桌面设备
    0x05, 0x01,                             // USAGE_PAGE (Generic Desktop)
    //表示用途为键盘
    0x09, 0x06,                             // USAGE (Keyboard)

        //表示应用集合，必须要以END_COLLECTION来结束它，见最后的END_COLLECTION
        0xa1, 0x01,                         // COLLECTION (Application)
        //报告ID（报告ID 0是保留的）
        0x85, INPUT_REPORT_KB_REF_ID,       // Report ID (1)
        //表示用途页为按键
        0x05, 0x07,                         // USAGE_PAGE (Keyboard)

        //下面这这几项描述了一个输入用的字段，总共为8个bits，每个bit表示一个按键
        //分别从左ctrl键到右GUI键。这8个bits刚好构成一个字节，它位于报告的第一个字节。
        //它的最低位，即bit-0对应着左ctrl键，如果返回的数据该位为1，则表示左ctrl键被按下，
        //否则，左ctrl键没有按下。最高位，即bit-7表示右GUI键的按下情况。中间的几个位，
        //需要根据HID协议中规定的用途页表（HID Usage Tables）来确定。这里通常用来表示
        //特殊键，例如ctrl，shift，del键等
        //用途最小值，这里为左ctrl键
        0x19, 0xe0,                         // USAGE_MINIMUM (Keyboard LeftControl)
        //用途最大值，这里为右GUI键，即window键
        0x29, 0xe7,                         // USAGE_MAXIMUM (Keyboard Right GUI)
        //逻辑最小值为0
        0x15, 0x00,                         // LOGICAL_MINIMUM (0)
        //逻辑最大值为1
        0x25, 0x01,                         // LOGICAL_MAXIMUM (1)
        //报告大小（即这个字段的宽度）为1bit，所以前面的逻辑最小值为0，逻辑最大值为1
        0x75, 0x01,                         // REPORT_SIZE (1)
        //报告的个数为8，即总共有8个bits
        0x95, 0x08,                         // REPORT_COUNT (8)
        //输入用，变量，值，绝对值。像键盘这类一般报告绝对值，
        //而鼠标移动这样的则报告相对值，表示鼠标移动多少
        0x81, 0x02,                         // INPUT (Data,Var,Abs)

        //下面这8个bit是常量，设备必须返回0
        //每个段长度为8bits
        0x75, 0x08,                         // REPORT_SIZE (8)
        //这样的数据段个数为1
        0x95, 0x01,                         // REPORT_COUNT (1)
        //输入用，常量，值，绝对值
        0x81, 0x03,                         // INPUT (Cnst,Var,Abs)

        //以下定义了6个8bit宽的数组，每个8bit（即一个字节）用来表示一个按键，所以可以同时
        //有6个按键按下。没有按键按下时，全部返回0。如果按下的键太多，导致键盘扫描系统
        //无法区分按键时，则全部返回0x01，即6个0x01。如果有一个键按下，则这6个字节中的第一
        //个字节为相应的键值（具体的值参看HID Usage Tables），如果两个键按下，则第1、2两个
        //字节分别为相应的键值，以次类推。
        //用途页为按键
        0x05, 0x07,                         // USAGE_PAGE (Keyboard)
        //使用最小值为0
        0x19, 0x00,                         // USAGE_MINIMUM (Reserved (no event indicated))
        //使用最大值为0xff
        0x29, 0xff,                         // USAGE_MAXIMUM (Keyboard Application)
        //逻辑最小值0
        0x15, 0x00,                         // LOGICAL_MINIMUM (0)
        //逻辑最大值255
        0x25, 0xFF,                         // LOGICAL_MAXIMUM (255)
        //每个段大小为8bits
        0x75, 0x08,                         // REPORT_SIZE (8)
        //报告个数为6
        0x95, 0x06,                         // REPORT_COUNT (6)
        //输入用，变量，数组，绝对值
        0x81, 0x00,                         // INPUT (Data,Ary,Abs)

        // 下面定义了5bit输出，控制键盘LED
        //用途是LED，即用来控制键盘上的LED用的，因此下面会说明它是输出用
        0x05, 0x08,                         // USAGE_PAGE (LEDs)
        //用途最小值是Num Lock，即数字键锁定灯
        0x19, 0x01,                         // USAGE_MINIMUM (Num Lock)
        //用途最大值是Kana，这个是什么灯我也不清楚^_^
        0x29, 0x05,                         // USAGE_MAXIMUM (Kana)
        //每个段大小为1bit
        0x75, 0x01,                         // REPORT_SIZE (1)
        //这样的数据段个数为5
        0x95, 0x05,                         // REPORT_COUNT (5)
        //如前面所说，这个字段是输出用的，用来控制LED。变量，值，绝对值。
        //1表示灯亮，0表示灯灭
        0x91, 0x02,                         // OUTPUT (Data,Var,Abs)

        //由于要按字节对齐，而前面控制LED的只用了5个bit，
        //所以后面需要附加3个不用bit，设置为常量。
        //每个段大小为3bits
        0x75, 0x03,                         // REPORT_SIZE (3)
        //这样的数据段个数为1
        0x95, 0x01,                         // REPORT_COUNT (1)
        //输出用，常量，值，绝对
        0x91, 0x03,                         // OUTPUT (Cnst,Var,Abs)

        //关集合，跟上面的对应
        0xc0,                               // END_COLLECTION

//-----------------------鼠标部分报告描述符----------------------------
    //通用桌面设备
    0x05, 0x01,                             // USAGE_PAGE (Generic Desktop)
    //鼠标
    0x09, 0x02,                             // USAGE (Mouse)

        //集合
        0xa1, 0x01,                         // COLLECTION (Application)
        //报告ID（报告ID 0是保留的）
        0x85, INPUT_REPORT_MS_REF_ID,       // 报告ID (2)
        //指针设备
        0x09, 0x02,                         // USAGE (Mouse)

            //集合
            0xa1, 0x00,                     // COLLECTION (Physical)

            //按键
            0x05, 0x09,                     // USAGE_PAGE (Button)
            //使用最小值1
            0x19, 0x01,                     // USAGE_MINIMUM (Button 1)
            //使用最大值3。1表示左键，2表示右键，3表示中键
            0x29, 0x03,                     // USAGE_MAXIMUM (Button 3)
            //逻辑最小值0
            0x15, 0x00,                     // LOGICAL_MINIMUM (0)
            //逻辑最大值1
            0x25, 0x01,                     // LOGICAL_MAXIMUM (1)
            //大小为1bit
            0x75, 0x01,                     // REPORT_SIZE (1)
            //数量为3
            0x95, 0x03,                     // REPORT_COUNT (3)
            //输入，变量，数值，绝对值
            //以上3个bit分别表示鼠标的三个按键情况，最低位（bit-0）为左键
            //bit-1为右键，bit-2为中键，按下时对应的位值为1，释放时对应的值为0
            0x81, 0x02,                     // INPUT (Data,Var,Abs)

            //填充5个bit，补足一个字节
            0x75, 0x05,                     // REPORT_SIZE (5)
            0x95, 0x01,                     // REPORT_COUNT (1)
            0x81, 0x03,                     // INPUT (Cnst,Var,Abs)

            //用途页为通用桌面
            0x05, 0x01,                     // USAGE_PAGE (Generic Desktop)
            //用途为X
            0x09, 0x30,                     // USAGE (X)
            //用途为Y
            0x09, 0x31,                     // USAGE (Y)
            //用途为滚轮
            0x09, 0x38,                     // USAGE (Wheel)
            //逻辑最小值为-127
            0x15, 0x81,                     // LOGICAL_MINIMUM (-127)
            //逻辑最大值为+127
            0x25, 0x7f,                     // LOGICAL_MAXIMUM (127)
            //大小为8个bits
            0x75, 0x08,                     // REPORT_SIZE (8)
            //数量为3个，即分别代表x,y,滚轮
            0x95, 0x03,                     // REPORT_COUNT (3)
            //输入，变量，值，相对值
            0x81, 0x06,                     // INPUT (Data,Var,Rel)

            //关集合
            0xc0,                           // END_COLLECTION

        0xc0,                               // END_COLLECTION

//-----------------------多媒体部分报告描述符----------------------------
    0x05, 0x0c,                             // USAGE_PAGE (Consumer Page)
    0x09, 0x01,                             // USAGE (Consumer Control)

        0xa1, 0x01,                         // COLLECTION (Application)
        0x85, INPUT_REPORT_MM_REF_ID,       // Report ID (3)

        0x15, 0x00,                         // LOGICAL_MINIMUM (0)
        0x26, 0x80, 0x03,                   // LOGICAL_MAXIMUM (0380H)
        0x19, 0x00,                         // Usage Minimum (0)
        0x2a, 0x80, 0x03,                   // Usage Maximum (0380H)
        0x75, 0x10,                         // REPORT_SIZE (0x10) 2*16bit=2byte
        0x95, 0x01,                         // REPORT_COUNT (1)
        0x81, 0x00,                         // Input (Data,Ary,Abs) 可变量，数组，绝对值

        0xc0,                               // END_COLLECTION

//-----------------------自定义部分报告描述符----------------------------
    0x06, 0x00, 0xff,                       // USAGE_PAGE (Vendor defined page 1)
    0x09, 0x00,                             // USAGE (Vendor Usage 1)

        0xa1, 0x01,                         // COLLECTION (Application)
        0x85, INOUT_REPORT_XY_REF_ID,       // Report ID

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

static const uint8_t btcfg_report_map_data[] =
{
//-----------------------自定义部分报告描述符----------------------------
    0x06, 0x00, 0xff,                       // USAGE_PAGE (Vendor defined page 1)
    0x09, 0x00,                             // USAGE (Vendor Usage 1)

        0xa1, 0x01,                         // COLLECTION (Application)
        0x85, BTCFG_INOUT_REPORT_XY_REF_ID, // Report ID

        0x15, 0x00,                         // LOGICAL_MINIMUM (0)
        0x25, 0xff,                         // LOGICAL_MAXIMUM (255)
        0x75, 0x08,                         // REPORT_SIZE (8 bit)
        0x95, BTCFG_INOUT_REPORT_XY_MAX_LEN,// REPORT_COUNT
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

    DBGTL_LOG_DEC( "on_hid_rep_char_write rep_type    ", p_evt->params.char_write.char_id.rep_type  );
    DBGTL_LOG_DEC( "on_hid_rep_char_write report_index", p_evt->params.char_write.char_id.rep_index );

    if (p_evt->params.char_write.char_id.rep_type == BLE_HIDS_REP_TYPE_OUTPUT)
    {
        u16RecvLen = sizeof(au8RecvBuf);
        err_code = ble_hids_outp_rep_get(&m_hids,
                                         p_evt->params.char_write.char_id.rep_index,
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
        DBGTL_LOG_STR( "on_hids_evt", "BLE_HIDS_EVT_BOOT_MODE_ENTERED" );
        APP_ERROR_HANDLER( 0x1111 );
        break;

    case BLE_HIDS_EVT_REPORT_MODE_ENTERED:
        DBGTL_LOG_STR( "on_hids_evt", "BLE_HIDS_EVT_REPORT_MODE_ENTERED" );
        APP_ERROR_HANDLER( 0x2222 );
        break;

    case BLE_HIDS_EVT_REP_CHAR_WRITE:
        DBGTL_LOG_STR( "on_hids_evt", "BLE_HIDS_EVT_REP_CHAR_WRITE" );
        on_hid_rep_char_write(p_evt);
        break;

    case BLE_HIDS_EVT_NOTIF_ENABLED:
        DBGTL_LOG_STR( "on_hids_evt", "BLE_HIDS_EVT_NOTIF_ENABLED" );
        DBGTL_LOG_DEC( "BLE_HIDS_EVT_NOTIF_ENABLED rep_type ", p_evt->params.notification.char_id.rep_type  );
        DBGTL_LOG_DEC( "BLE_HIDS_EVT_NOTIF_ENABLED rep_index", p_evt->params.notification.char_id.rep_index );
        dm_paired_data_save_start();
        break;

    default:
        DBGTL_LOG_STR( "on_hids_evt", "default" );
        // No implementation needed.
        break;
    }
}


/**@brief Function for initializing HID Service.
 */
void hids_init( void )
{
    uint8_t                    hid_info_flags;
    uint32_t                   err_code;
    ble_hids_init_t            hids_init_obj;

    ble_hids_inp_rep_init_t    input_report_array[INPUT_REPORT_COUNT];
    ble_hids_inp_rep_init_t  * p_input_report;
    ble_hids_outp_rep_init_t   output_report_array[OUTPUT_REPORT_COUNT];
    ble_hids_outp_rep_init_t * p_output_report;

    if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG )
    {
        // Initialize HID Service
        // 自定义输入
        p_input_report                      = &input_report_array[BTCFG_INPUT_REPORT_XY_INDEX];
        p_input_report->max_len             = BTCFG_INOUT_REPORT_XY_MAX_LEN;
        p_input_report->rep_ref.report_id   = BTCFG_INOUT_REPORT_XY_REF_ID;
        p_input_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_INPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.cccd_write_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.write_perm);
        // 自定义输出
        p_output_report                      = &output_report_array[BTCFG_OUTPUT_REPORT_XY_INDEX];
        p_output_report->max_len             = BTCFG_INOUT_REPORT_XY_MAX_LEN;
        p_output_report->rep_ref.report_id   = BTCFG_INOUT_REPORT_XY_REF_ID;
        p_output_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_OUTPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_output_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_output_report->security_mode.write_perm);

        hid_info_flags = HID_INFO_FLAG_REMOTE_WAKE_MSK | HID_INFO_FLAG_NORMALLY_CONNECTABLE_MSK;

        memset(&hids_init_obj, 0, sizeof(hids_init_obj));

        hids_init_obj.evt_handler                    = on_hids_evt;
        hids_init_obj.error_handler                  = service_error_handler;
        hids_init_obj.is_kb                          = true;
        hids_init_obj.is_mouse                       = true;
        hids_init_obj.inp_rep_count                  = BTCFG_INPUT_REPORT_COUNT;
        hids_init_obj.p_inp_rep_array                = input_report_array;
        hids_init_obj.outp_rep_count                 = BTCFG_OUTPUT_REPORT_COUNT;
        hids_init_obj.p_outp_rep_array               = output_report_array;
        hids_init_obj.feature_rep_count              = 0;
        hids_init_obj.p_feature_rep_array            = NULL;
        hids_init_obj.rep_map.data_len               = sizeof(btcfg_report_map_data);
        hids_init_obj.rep_map.p_data                 = (uint8_t *)btcfg_report_map_data;
        hids_init_obj.hid_information.bcd_hid        = BASE_USB_HID_SPEC_VERSION;
        hids_init_obj.hid_information.b_country_code = 0;
        hids_init_obj.hid_information.flags          = hid_info_flags;
        hids_init_obj.included_services_count        = 0;
        hids_init_obj.p_included_services_array      = NULL;
    }
    else
    {
        // Initialize HID Service
        // 键盘输入
        p_input_report                      = &input_report_array[INPUT_REPORT_KB_INDEX];
        p_input_report->max_len             = INPUT_REPORT_KB_MAX_LEN;
        p_input_report->rep_ref.report_id   = INPUT_REPORT_KB_REF_ID;
        p_input_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_INPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.cccd_write_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.write_perm);
        // 鼠标输入
        p_input_report                      = &input_report_array[INPUT_REPORT_MS_INDEX];
        p_input_report->max_len             = INPUT_REPORT_MS_MAX_LEN;
        p_input_report->rep_ref.report_id   = INPUT_REPORT_MS_REF_ID;
        p_input_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_INPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.cccd_write_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.write_perm);
        // 多媒体控制器输入
        p_input_report                      = &input_report_array[INPUT_REPORT_MM_INDEX];
        p_input_report->max_len             = INPUT_REPORT_MM_MAX_LEN;
        p_input_report->rep_ref.report_id   = INPUT_REPORT_MM_REF_ID;
        p_input_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_INPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.cccd_write_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.write_perm);
        // 自定义输入
        p_input_report                      = &input_report_array[INPUT_REPORT_XY_INDEX];
        p_input_report->max_len             = INOUT_REPORT_XY_MAX_LEN;
        p_input_report->rep_ref.report_id   = INOUT_REPORT_XY_REF_ID;
        p_input_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_INPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.cccd_write_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_input_report->security_mode.write_perm);

        // LED控制输出
        p_output_report                      = &output_report_array[OUTPUT_REPORT_KB_INDEX];
        p_output_report->max_len             = OUTPUT_REPORT_KB_MAX_LEN;
        p_output_report->rep_ref.report_id   = OUTPUT_REPORT_KB_REF_ID;
        p_output_report->rep_ref.report_type = BLE_HIDS_REP_TYPE_OUTPUT;
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_output_report->security_mode.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_ENC_NO_MITM(&p_output_report->security_mode.write_perm);
        // 自定义输出
        p_output_report                      = &output_report_array[OUTPUT_REPORT_XY_INDEX];
        p_output_report->max_len             = INOUT_REPORT_XY_MAX_LEN;
        p_output_report->rep_ref.report_id   = INOUT_REPORT_XY_REF_ID;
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
        hids_init_obj.p_inp_rep_array                = input_report_array;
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
    }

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

int HidsKbSendRep( uint8_t *pu8Rep )
{
    uint32_t err_code;

    DBGTL_LOG_HEX( "HidsKbSendRep", pu8Rep, 4 );

    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG) )
    {
        if( g_bRfConSta )
        {
            err_code = ble_hids_inp_rep_send( &m_hids, INPUT_REPORT_KB_INDEX, INPUT_REPORT_KB_MAX_LEN, pu8Rep );
            DBGTL_LOG_HEX( "err_code", &err_code, 4 );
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

    return 0;
}

int HidsTpSendRep( uint8_t *pu8Rep )
{
    uint32_t err_code;

    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG) )
    {
        if( g_bRfConSta )
        {
            err_code = ble_hids_inp_rep_send( &m_hids, INPUT_REPORT_MS_INDEX, INPUT_REPORT_MS_MAX_LEN, pu8Rep );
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

    return 0;
}

int HidsMmSendRep( uint8_t *pu8Rep )
{
    uint32_t err_code;

    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG) )
    {
        if( g_bRfConSta )
        {
            err_code = ble_hids_inp_rep_send( &m_hids, INPUT_REPORT_MM_INDEX, INPUT_REPORT_MM_MAX_LEN, pu8Rep );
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

    return 0;
}

int HidsXySendRep( uint8_t *pu8Rep, uint32_t u32RepLen )
{
    uint32_t err_code;
    uint8    au8SendBuf[BTCFG_INOUT_REPORT_XY_MAX_LEN];

    if( u32RepLen > BTCFG_INOUT_REPORT_XY_MAX_LEN )
    {
        APP_ERROR_HANDLER( 0x4567 );
    }

    if( g_bRfConSta )
    {
        memset( au8SendBuf, 0xcc, sizeof(au8SendBuf) );
        memcpy( au8SendBuf, pu8Rep, u32RepLen );

        DBGTL_LOG_HEX( "HidsXySendRep", au8SendBuf, INOUT_REPORT_XY_MAX_LEN );
        if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG )
        {
            err_code = ble_hids_inp_rep_send( &m_hids,
                                              BTCFG_OUTPUT_REPORT_XY_INDEX,
                                              BTCFG_INOUT_REPORT_XY_MAX_LEN,
                                              au8SendBuf );
        }
        else
        {
            err_code = ble_hids_inp_rep_send( &m_hids,
                                              INPUT_REPORT_XY_INDEX,
                                              INOUT_REPORT_XY_MAX_LEN,
                                              au8SendBuf );
        }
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
