
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "nrf.h"
#include "nrf_drv_usbd.h"
#include "nrf_drv_clock.h"
#include "nrf_gpio.h"

#include "app_scheduler.h"
#include "app_usbd.h"
#include "app_usbd_core.h"
#include "app_usbd_hid_generic.h"
#include "app_usbd_hid_mouse.h"
#include "app_usbd_hid_kbd.h"
#include "app_error.h"

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

#include "main.h"

/**
 * @brief Mouse button count
 */
#define CONFIG_MOUSE_BUTTON_COUNT 3

/**
 * @brief Propagate SET_PROTOCOL command to other HID instance
 */
#define PROPAGATE_PROTOCOL  0

/**
 * @brief Number of reports defined in report descriptor.
 */
#define REPORT_IN_QUEUE_SIZE    1

/**
 * @brief Size of maximum output report. HID generic class will reserve
 *        this buffer size + 1 memory space. 
 *
 * Maximum value of this define is 63 bytes. Library automatically adds
 * one byte for report ID. This means that output report size is limited
 * to 64 bytes.
 */
#define REPORT_OUT_MAXSIZE  31

/**
 * @brief Feature report maximum size. HID generic class will reserve
 *        this buffer size + 1 memory space. 
 */
#define REPORT_FEATURE_MAXSIZE  31

/**
 * @brief List of HID generic class endpoints.
 * */
#define ENDPOINT_LIST()                                      \
(                                                            \
        NRF_DRV_USBD_EPIN4,                                  \
        NRF_DRV_USBD_EPOUT5                                  \
)

/**
 * @brief Example of USB HID mouse report descriptor for n button mouse.
 */
#define APP_USBD_HID_GENERIC_REPORT_DSC_BUTTON() {                \
    0x05, 0x0c,         \
    0x09, 0x01,         \
    0xa1, 0x01,         \
    0x85, 0x01,         \
    0x15, 0x00,         \
    0x26, 0x80, 0x03,   \
    0x19, 0x00,         \
    0x2a, 0x80, 0x03,   \
    0x75, 0x10,         \
    0x95, 0x01,         \
    0x81, 0x00,         \
    0xc0,               \
    0x06, 0x00, 0xff,   \
    0x09, 0x00,         \
    0xa1, 0x01,         \
    0x85, 0x02,         \
    0x15, 0x00,         \
    0x25, 0xff,         \
    0x75, 0x08,         \
    0x95, 18,           \
    0x09, 0x00,         \
    0x81, 0x02,         \
    0x09, 0x00,         \
    0x91, 0x02,         \
    0xc0,               \
}

/**
 * @brief Reuse HID generic report descriptor for HID generic class
 */
APP_USBD_HID_GENERIC_SUBCLASS_REPORT_DESC(generic_desc,APP_USBD_HID_GENERIC_REPORT_DSC_BUTTON());

static const app_usbd_hid_subclass_desc_t * reps[] = {&generic_desc};

/**
 * @brief USB composite interfaces
 */
#define APP_USBD_INTERFACE_KBD   0
#define APP_USBD_INTERFACE_MOUSE 1
#define HID_GENERIC_INTERFACE    2

/**
 * @brief User event handler, HID keyboard
 */
static void hid_kbd_user_ev_handler(app_usbd_class_inst_t const * p_inst,
                                    app_usbd_hid_user_event_t event);

/**
 * @brief User event handler, HID mouse
 */
static void hid_mouse_user_ev_handler(app_usbd_class_inst_t const * p_inst,
                                      app_usbd_hid_user_event_t event);

/**
 * @brief User event handler.
 * */
static void hid_user_ev_handler(app_usbd_class_inst_t const * p_inst,
                                app_usbd_hid_user_event_t event);

/*lint -save -e26 -e64 -e123 -e505 -e651*/

/**
 * @brief Global HID keyboard instance
 */
APP_USBD_HID_KBD_GLOBAL_DEF(m_app_hid_kbd,
                            APP_USBD_INTERFACE_KBD,
                            NRF_DRV_USBD_EPIN1,
                            hid_kbd_user_ev_handler,
                            APP_USBD_HID_SUBCLASS_BOOT
);

/**
 * @brief Global HID mouse instance
 */
APP_USBD_HID_MOUSE_GLOBAL_DEF(m_app_hid_mouse,
                              APP_USBD_INTERFACE_MOUSE,
                              NRF_DRV_USBD_EPIN3,
                              CONFIG_MOUSE_BUTTON_COUNT,
                              hid_mouse_user_ev_handler,
                              APP_USBD_HID_SUBCLASS_BOOT
);

/**
 * @brief Global HID generic instance
 */
APP_USBD_HID_GENERIC_GLOBAL_DEF(m_app_hid_generic,
                                HID_GENERIC_INTERFACE,
                                hid_user_ev_handler,
                                ENDPOINT_LIST(),
                                reps,
                                REPORT_IN_QUEUE_SIZE,
                                REPORT_OUT_MAXSIZE,
                                REPORT_FEATURE_MAXSIZE,
                                APP_USBD_HID_SUBCLASS_NONE,
                                APP_USBD_HID_PROTO_GENERIC);

/**
 * @brief Class specific event handler.
 *
 * @param p_inst    Class instance.
 * @param event     Class specific event.
 * */
static void hid_kbd_user_ev_handler(app_usbd_class_inst_t const * p_inst,
                                    app_usbd_hid_user_event_t event)
{
    UNUSED_PARAMETER(p_inst);
    DBGTL_LOG_DEC("hid_kbd_user_ev_handler", event);
    switch (event) {
        case APP_USBD_HID_USER_EVT_OUT_REPORT_READY:
            APP_ERROR_CHECK( app_sched_event_put( "\x01", 1, radio_recv_pack ) );
            app_usbd_hid_mouse_x_move( &m_app_hid_mouse, 11 );
            app_usbd_hid_mouse_y_move( &m_app_hid_mouse, 11 );
            break;
        case APP_USBD_HID_USER_EVT_IN_REPORT_DONE:
            break;
        case APP_USBD_HID_USER_EVT_SET_BOOT_PROTO:
            UNUSED_RETURN_VALUE(hid_kbd_clear_buffer(p_inst));
#if PROPAGATE_PROTOCOL
            hid_kbd_on_set_protocol(&m_app_hid_kbd, APP_USBD_HID_USER_EVT_SET_BOOT_PROTO);
#endif
            break;
        case APP_USBD_HID_USER_EVT_SET_REPORT_PROTO:
            UNUSED_RETURN_VALUE(hid_kbd_clear_buffer(p_inst));
#if PROPAGATE_PROTOCOL
            hid_kbd_on_set_protocol(&m_app_hid_kbd, APP_USBD_HID_USER_EVT_SET_REPORT_PROTO);
#endif
            break;
        default:
            break;
    }
}

/**
 * @brief Class specific event handler.
 *
 * @param p_inst    Class instance.
 * @param event     Class specific event.
 * */
static void hid_mouse_user_ev_handler(app_usbd_class_inst_t const * p_inst,
                                      app_usbd_hid_user_event_t event)
{
    UNUSED_PARAMETER(p_inst);
    DBGTL_LOG_DEC("hid_mouse_user_ev_handler", event);
    switch (event) {
        case APP_USBD_HID_USER_EVT_OUT_REPORT_READY:
            break;
        case APP_USBD_HID_USER_EVT_IN_REPORT_DONE:
            break;
        case APP_USBD_HID_USER_EVT_SET_BOOT_PROTO:
            UNUSED_RETURN_VALUE(hid_mouse_clear_buffer(p_inst));
#if PROPAGATE_PROTOCOL
            hid_mouse_on_set_protocol(&m_app_hid_mouse, APP_USBD_HID_USER_EVT_SET_BOOT_PROTO);
#endif
            break;
        case APP_USBD_HID_USER_EVT_SET_REPORT_PROTO:
            UNUSED_RETURN_VALUE(hid_mouse_clear_buffer(p_inst));
#if PROPAGATE_PROTOCOL
            hid_mouse_on_set_protocol(&m_app_hid_mouse, APP_USBD_HID_USER_EVT_SET_REPORT_PROTO);
#endif
            break;
        default:
            break;
    }
}

/**
 * @brief Class specific event handler.
 *
 * @param p_inst    Class instance.
 * @param event     Class specific event.
 * */
static void hid_user_ev_handler(app_usbd_class_inst_t const * p_inst,
                                app_usbd_hid_user_event_t event)
{
    size_t u32RepSize;
    uint8_t *pu8RepPtr;
    uint8_t  au8RepBuf[64];

    DBGTL_LOG_DEC("hid_user_ev_handler", event);
    switch (event)
    {
        case APP_USBD_HID_USER_EVT_OUT_REPORT_READY:
        {
            pu8RepPtr = (uint8_t *)app_usbd_hid_generic_out_report_get(&m_app_hid_generic, &u32RepSize);
            memcpy( au8RepBuf, pu8RepPtr, u32RepSize );
            APP_ERROR_CHECK( app_sched_event_put( au8RepBuf, 19, radio_recv_pack ) );
            break;
        }
        case APP_USBD_HID_USER_EVT_IN_REPORT_DONE:
        {
            break;
        }
        case APP_USBD_HID_USER_EVT_SET_BOOT_PROTO:
        {
            UNUSED_RETURN_VALUE(hid_generic_clear_buffer(p_inst));
            DBGTL_LOG_STR("SET_BOOT_PROTO", NULL);
            break;
        }
        case APP_USBD_HID_USER_EVT_SET_REPORT_PROTO:
        {
            UNUSED_RETURN_VALUE(hid_generic_clear_buffer(p_inst));
            DBGTL_LOG_STR("SET_REPORT_PROTO", NULL);
            break;
        }
        default:
            break;
    }
}

/**
 * @brief USBD library specific event handler.
 *
 * @param event     USBD library event.
 * */
static void usbd_user_ev_handler(app_usbd_event_type_t event)
{
    if( event != APP_USBD_EVT_DRV_SOF )
    {
        DBGTL_LOG_DEC("usbd_user_ev_handler", event);
    }
    
    switch (event)
    {
        case APP_USBD_EVT_DRV_SOF:
            break;
        case APP_USBD_EVT_DRV_SUSPEND:
            app_usbd_suspend_req(); // Allow the library to put the peripheral into sleep mode
            break;
        case APP_USBD_EVT_DRV_RESUME:
            break;
        case APP_USBD_EVT_STARTED:
            break;
        case APP_USBD_EVT_STOPPED:
            app_usbd_disable();
            break;
        case APP_USBD_EVT_POWER_DETECTED:
            DBGTL_LOG_STR("USB power detected", NULL);

            if (!nrf_drv_usbd_is_enabled())
            {
                app_usbd_enable();
            }
            break;
        case APP_USBD_EVT_POWER_REMOVED:
            DBGTL_LOG_STR("USB power removed", NULL);
            app_usbd_stop();
            break;
        case APP_USBD_EVT_POWER_READY:
            DBGTL_LOG_STR("USB ready", NULL);
            app_usbd_start();
            break;
        default:
            break;
    }
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
#define XYUSB_REPORT_MM_ID              1                               /**< Id of 多媒体控制器. */
#define XYUSB_REPORT_XY_ID              2                               /**< Id of 自定义控制器. */

#define INPUT_REPORT_KB_MAX_LEN         8                               /**< Maximum length of the Input Report characteristic. */
#define INPUT_REPORT_MS_MAX_LEN         4                               /**< Length of Mouse Input Report containing button data. */
#define INPUT_REPORT_MM_MAX_LEN         2                               // 多媒体控制器报告长度
#define INPUT_REPORT_XY_MAX_LEN         18                              // 自定义控制器报告长度

void XyUsbInit( void )
{
    ret_code_t ret;
    static const app_usbd_config_t usbd_config = {
        .ev_state_proc = usbd_user_ev_handler,
    };

    ret = app_usbd_init(&usbd_config);
    APP_ERROR_CHECK(ret);

    app_usbd_class_inst_t const * class_inst_kbd;
    class_inst_kbd = app_usbd_hid_kbd_class_inst_get(&m_app_hid_kbd);
    ret = app_usbd_class_append(class_inst_kbd);
    APP_ERROR_CHECK(ret);

    app_usbd_class_inst_t const * class_inst_mouse;
    class_inst_mouse = app_usbd_hid_mouse_class_inst_get(&m_app_hid_mouse);
    ret = app_usbd_class_append(class_inst_mouse);
    APP_ERROR_CHECK(ret);

    app_usbd_class_inst_t const * class_inst_generic;
    class_inst_generic = app_usbd_hid_generic_class_inst_get(&m_app_hid_generic);

    ret = app_usbd_class_append(class_inst_generic);
    APP_ERROR_CHECK(ret);

    ret = app_usbd_power_events_enable();
    APP_ERROR_CHECK(ret);
}

int XyUsbKbSendRep( uint8_t *pu8Rep )
{
//     uint8 au8SendBuf[INPUT_REPORT_KB_MAX_LEN+1];
// 
//     DBGPIN_PULSE( 100 );
// 
//     // 组装数据
//     au8SendBuf[0] = XYUSB_REPORT_KB_ID;
//     memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_KB_MAX_LEN );
//     // 连接状态则发送
//     if( g_bRfConSta )
//     {
//         // 备份发送的数据，用于ping时重复发送
//         memcpy( s_au8KbSendBuf, au8SendBuf, sizeof(s_au8KbSendBuf) );
// 
//         // Load data into TX queue
//         XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
//     }

    return 0;
}

int XyUsbTpSendRep( uint8_t *pu8Rep )
{
//     uint8 au8SendBuf[INPUT_REPORT_MS_MAX_LEN+1];
// 
//     au8SendBuf[0] = XYUSB_REPORT_MS_ID;
//     memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_MS_MAX_LEN );
//     if( g_bRfConSta )
//     {
//         // Load data into TX queue
//         XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
//     }

    return 0;
}

int XyUsbMmSendRep( uint8_t *pu8Rep )
{
//     uint8 au8SendBuf[INPUT_REPORT_MM_MAX_LEN+1];
// 
//     au8SendBuf[0] = XYUSB_REPORT_MM_ID;
//     memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_MM_MAX_LEN );
//     if( g_bRfConSta )
//     {
//         // Load data into TX queue
//         XyGazellSendPkg( au8SendBuf, sizeof(au8SendBuf) );
//     }

    return 0;
}

int XyUsbXySendRep( uint8_t *pu8Rep, uint32 u32RepLen )
{
    uint8 au8SendBuf[INPUT_REPORT_XY_MAX_LEN+1];

    if( u32RepLen > INPUT_REPORT_XY_MAX_LEN )
    {
        APP_ERROR_HANDLER( 0x4567 );
    }
    memset( au8SendBuf, 0xcc, sizeof(au8SendBuf) );
    au8SendBuf[0] = XYUSB_REPORT_XY_ID;
    memcpy( au8SendBuf+1, pu8Rep, u32RepLen );
    if( 1 )
    {
        // Load data into TX queue
        DBGTL_LOG_HEX( "au8SendBuf = ", au8SendBuf, sizeof(au8SendBuf) );
        app_usbd_hid_generic_in_report_set( &m_app_hid_generic, au8SendBuf, sizeof(au8SendBuf) );
    }

    return 0;
}
