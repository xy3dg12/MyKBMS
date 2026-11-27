
#define DBGTL_LOG_FILE_ENABLE       0

#include <string.h>

#include "stdint.h"
#include "stdbool.h"

#include "nordic_common.h"

#include "nrf24lu1p.h"

#include "app_error.h"
#include "app_util.h"
#include "app_scheduler.h"
#include "app_timer.h"

#include "hal_uart.h"
#include "hal_usb.h"
#include "hal_usb_hid.h"
#include "hal_delay.h"
#include "hal_flash.h"

#include "main.h"
#include "dbgtl_log.h"

#include "gzll_mcu.h"
#include "gzll.h"

#include "usb_map.h"
//////////////////////////////////////////////////////////////////////////
static bool xdata app_pending_usb_write  = false;

uint8_t xdata g_u8KeyboardLedSta = 0;

// Global variables
//////////////////////////////////////////////////////////////////////////
void usb_hidkb_set_led(uint8_t *adr_ptr, uint8_t* size) large reentrant
{
    g_u8KeyboardLedSta = *adr_ptr;
    APP_ERROR_CHECK( app_sched_event_put( adr_ptr, *size, radio_send_pack ) );
}

hal_usb_dev_req_resp_t device_req_cb(hal_usb_device_req* req, uint8_t** data_ptr, uint8_t* size) large reentrant
{
    hal_usb_dev_req_resp_t retval;

    if( hal_usb_hid_device_req_proc(req, data_ptr, size, &retval) == true ) 
    {
        // The request was processed with the result stored in the retval variable
        return retval;
    }
    else
    {
        // The request was *not* processed by the HID subsystem
        return STALL;   
    }
    return STALL;   
}

void suspend_cb(uint8_t allow_remote_wu) large reentrant
{
    USBSLP = 1; // Disable USB clock (auto clear)
    allow_remote_wu = 0;  
}

void resume_cb(void) large reentrant
{
}

void reset_cb(void) large reentrant
{
}

uint8_t ep_1_in_cb(uint8_t *adr_ptr, uint8_t* size) large reentrant
{  
    adr_ptr = adr_ptr;
    size = size;

    app_pending_usb_write = false;
    return 0x60; // NAK
}

// uint8_t ep_2_out_cb(uint8_t *adr_ptr, uint8_t* size) large reentrant
// {
//     adr_ptr = adr_ptr;
//     size = size;
//     APP_ERROR_CHECK( app_sched_event_put( adr_ptr, *size, radio_send_pack ) );
//     return 0xff; // ACK
// }

uint8_t ep_3_in_cb(uint8_t *adr_ptr, uint8_t* size) large reentrant
{  
    adr_ptr = adr_ptr;
    size = size;

    app_pending_usb_write = false;
    return 0x60; // NAK
}

uint8_t ep_4_in_cb(uint8_t *adr_ptr, uint8_t* size) large reentrant
{  
    adr_ptr = adr_ptr;
    size = size;

    app_pending_usb_write = false;
    return 0x60; // NAK
}

uint8_t ep_5_out_cb(uint8_t *adr_ptr, uint8_t* size) large reentrant
{
    APP_ERROR_CHECK( app_sched_event_put( adr_ptr, *size, radio_send_pack ) );
    return 0xff; // ACK
}

//////////////////////////////////////////////////////////////////////////
static void app_wait_while_usb_pending()
{    
    uint16_t timeout = 500000;   // Will equal ~ 50-100 ms timeout 
    while(timeout--)
    {
        if(!app_pending_usb_write)
        {
            break;
        }
    }    
}

// Send data to host  
void app_send_usb_in_data_1(uint8_t * buf, uint8_t size)
{
    hal_usb_wakeup();
    if( hal_usb_get_state() ==  CONFIGURED )
    {
        app_wait_while_usb_pending();
        app_pending_usb_write = true;  
        hal_usb_send_data(1, buf, size);
    }
}

void app_send_usb_in_data_3(uint8_t * buf, uint8_t size)
{
    hal_usb_wakeup();
    if( hal_usb_get_state() ==  CONFIGURED )
    {
        app_wait_while_usb_pending();
        app_pending_usb_write = true;  
        hal_usb_send_data(3, buf, size);
    }
}

void app_send_usb_in_data_4(uint8_t * buf, uint8_t size)
{
    hal_usb_wakeup();
    if( hal_usb_get_state() ==  CONFIGURED )
    {
        app_wait_while_usb_pending();
        app_pending_usb_write = true;  
        hal_usb_send_data(4, buf, size);
    }
}

//////////////////////////////////////////////////////////////////////////
/**@brief Function for error handling, which is called when an error has occurred.
 *
 * @warning This handler is an example only and does not fit a final product. You need to analyze
 *          how your product is supposed to react in case of error.
 *
 * @param[in] error_code  Error code supplied to the handler.
 * @param[in] line_num    Line number where the handler is called.
 * @param[in] p_file_name Pointer to the file name.
 */
void app_error_handler(uint8_t error_code, uint32_t line_num, uint8_t * p_file_name)
{
    CRITICAL_REGION_ENTER();

    error_code  = error_code;
    line_num    = line_num;
    p_file_name = p_file_name;
    // This call can be used for debug purposes during application development.
    // @note CAUTION: Activating this code will write the stack to flash on an error.
    //                This function should NOT be used in a final product.
    //                It is intended STRICTLY for development/debugging purposes.
    //                The flash write will happen EVEN if the radio is active, thus interrupting
    //                any communication.
    //                Use with care. Un-comment the line below to use.
    // ble_debug_assert_handler(error_code, line_num, p_file_name);

    // On assert, the system can only recover on reset.
    DBGTL_LOG_DEC( "error_code", error_code );
    DBGTL_LOG_DEC( "line_num  ", line_num );
    DBGTL_LOG_STR( "file name ", (char *)p_file_name );

    while( 1 );
    CRITICAL_REGION_EXIT();
}

static void UsbInit( void )
{
    // USB HAL initialization
    hal_usb_init( true, device_req_cb, reset_cb, resume_cb, suspend_cb );   
    hal_usb_endpoint_config( 0x81, EP12345_PACKET_SIZE, ep_1_in_cb );  // Configure 32 byte IN endpoint 1
//     hal_usb_endpoint_config( 0x02, EP12345_PACKET_SIZE, ep_2_out_cb);  // Configure 32 byte OUT endpoint 2
    hal_usb_endpoint_config( 0x83, EP12345_PACKET_SIZE, ep_3_in_cb );  // Configure 32 byte IN endpoint 3
    hal_usb_endpoint_config( 0x84, EP12345_PACKET_SIZE, ep_4_in_cb );  // Configure 32 byte IN endpoint 4
    hal_usb_endpoint_config( 0x05, EP12345_PACKET_SIZE, ep_5_out_cb ); // Configure 32 byte OUT endpoint 5
}

//////////////////////////////////////////////////////////////////////////
static xdata uint8_t rdismb _at_ 0x0023;                // Readback Disable byte in InfoPage
void SetRDisMb( void )
{

    INFEN = 1;
    if (rdismb == 0xff)
    {
        hal_flash_byte_write((uint16_t)&rdismb, 0x00);
    }
    INFEN = 0;
}

//////////////////////////////////////////////////////////////////////////
void main(void)
{
    DBGTL_LOG_FUN_ENABLE( 1 );

    // USB断开连接
    hal_usb_bus_disconnect();

    // 检查禁止spi读出位
    SetRDisMb();
    
    // USB 最高中断优先级
    IP0 = BIT_4;
    IP1 = BIT_4;
    // Enable global interrupt
    EA = 1;

    // 所有IO为输入
    P0DIR = 0xff;

    // 初始化UART，打印trace
    hal_uart_init( UART_BAUD_57K6 );
    DBGTL_LOG_STR( "\n\r\n\r\n\r\n\r\n\rchip start ...", NULL );
    
    // 系统服务初始化
    APP_SCHED_INIT(SCHED_MAX_EVENT_DATA_SIZE, SCHED_QUEUE_SIZE);

    // 初始化app_timer
    app_timer_init();

    // 初始化功能模块
    RadioInit();
    LedInit();
    UsbInit();

    // main loop
    DBGTL_LOG_STR( "main loop start ...", NULL );

    app_timer_init_start();
    RadioTimerStart();
    LedOper( LED_OPER_FAST );
    for(;;)
    {      
        app_sched_execute();
        RadioExec();
    } 
}
