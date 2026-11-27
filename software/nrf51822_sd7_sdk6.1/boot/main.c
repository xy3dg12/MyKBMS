//                           _ooOoo_                           //
//                          o8888888o                          //
//                          88" . "88                          //
//                          (| -_- |)                          //
//                          O\  =  /O                          //
//                       ____/`---'\____                       //
//                     .'  \\|     |//  `.                     //
//                    /  \\|||  :  |||//  \                    //
//                   /  _||||| -:- |||||-  \                   //
//                   |   | \\\  -  /// |   |                   //
//                   | \_|  ''\---/''  |   |                   //
//                   \  .-\__  `-`  ___/-. /                   //
//                 ___`. .'  /--.--\  `. . __                  //
//              ."" '<  `.___\_<|>_/___.'  >'"".               //
//             | | :  `- \`.;`\ _ /`;.`/ - ` : | |             //
//             \  \ `-.   \_ __\ /__ _/   .-` /  /             //
//        ======`-.____`-.___\_____/___.-`____.-'======        //
//                           `=---='                           //
//                                                             //
//        ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^        //
//                   佛祖保佑       永不死机                   //
//                   心外无法       法外无心                   //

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

#include "des.h"

// softdevice
#include "softdevice_handler.h"
#include "nrf_mbr.h"

// gazell
#include "nrf_gzll.h"

// chip
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_nvmc.h"

// app_common
#include "app_uart.h"

// app
#include "main.h"   // from app
#include "hids.h"

//////////////////////////////////////////////////////////////////////////
void Boot_XyGzllInit( void );
void Boot_XyGzllStop( void );
void Boot_XyGzllStart( void );
int  XyGzllXySendRep( uint8_t *pu8Rep, uint32 u32RepLen );

//////////////////////////////////////////////////////////////////////////

#define BOOT_RESTART_CNT                0x80000         // 大约30s

#if DBGTL_LOG_FILE_ENABLE
uint32_t                                g_u32PwrDnTimerCnt = BOOT_RESTART_CNT;
#else
uint32_t                                g_u32PwrDnTimerCnt = BOOT_RESTART_CNT;
#endif

PRODUCT_CONFIG_T                       *g_pstProductCfg = (PRODUCT_CONFIG_T *)(0x20004000 - sizeof(PRODUCT_CONFIG_T));
RUNSTA_VAR_T                           *g_pstRunstaVarl = (RUNSTA_VAR_T     *)(0x20004000 - sizeof(PRODUCT_CONFIG_T) - sizeof(RUNSTA_VAR_T));

volatile bool                           g_bRfConSta   = FALSE;
bool                                    g_bPkgIdxSync = FALSE;

static volatile uint8                   s_u8SdFlashBusy = 0;
#if BOARDTYPE_TP3
static volatile uint8                   s_u8UartTxBusy  = 0;
#endif
static bool                             s_bPOR;

//////////////////////////////////////////////////////////////////////////
#if BOARDTYPE_TP     // tp板子上电检测蓝键
static void TpPowerOn( void )
{
    nrf_gpio_cfg_output( POWER_CONTROL_PIN );
    nrf_gpio_pin_set   ( POWER_CONTROL_PIN );
}

static void PwrKeyWaitRelease( void )
{
    volatile uint32 u32PortVal;

    while( 1 )
    {
        u32PortVal = (NRF_GPIO->IN >> 11) & 0xff;
        if( u32PortVal == 0xff )
        {
            break;
        }
    }
}

static bool GetThinkVantageKey( void )
{
#define KEYBOARD_SENPIN_NUMS            8
static const uint8 sc_au8SenPinMap[KEYBOARD_SENPIN_NUMS] = { 18, 17, 16, 15, 14, 13, 12, 11 };
    int i;
    uint32 u32PortVal;

    // clear DriPin 7
    nrf_gpio_cfg_output( 2 );
    nrf_gpio_pin_clear ( 2 );

    // SenPin input
    for( i=0; i<KEYBOARD_SENPIN_NUMS; i++ )
    {
        nrf_gpio_cfg_input( sc_au8SenPinMap[i], NRF_GPIO_PIN_PULLUP );
    }

    // read SenPin
    nrf_delay_us( 1000 );
    u32PortVal = (NRF_GPIO->IN >> 11) & 0xff;
    DBGTL_LOG_HEX( "GetThinkVantageKey", &u32PortVal, 4 );

    // config DriPin as input
    nrf_gpio_cfg_input( 2, NRF_GPIO_PIN_PULLUP );

    // is ThinkVantage pressed ?
    return (u32PortVal == 0x7e);
}
#endif  // BOARDTYPE_TP

#if BOARDTYPE_TP | BOARDTYPE_TP2 |BOARDTYPE_TP3    // tp板子检测Fn按键，按下则重启
static bool TpFnCheck( void )
{
    nrf_gpio_cfg_input( 2, NRF_GPIO_PIN_PULLUP );
    nrf_gpio_cfg_input( 6, NRF_GPIO_PIN_PULLUP );

    if( !nrf_gpio_pin_read( 2 ) )
    {
        return TRUE;
    }
    if( !nrf_gpio_pin_read( 6 ) )
    {
        return TRUE;
    }

    return FALSE;
}
#endif

static void LedInit( void )
{
    nrf_gpio_cfg_output( LED_NUMCAP_PIN );
    nrf_gpio_pin_clear ( LED_NUMCAP_PIN );
}

static void LedInvNumCap( void )
{
    nrf_gpio_pin_toggle( LED_NUMCAP_PIN );
}

void LedSetNumCap( bool bSta )
{
    if( bSta )
    {
        nrf_gpio_pin_clear ( LED_NUMCAP_PIN );
    }
    else
    {
        nrf_gpio_pin_set ( LED_NUMCAP_PIN );
    }
}

static void SysOffRestart( void )
{
    // 重新启动
    LedSetNumCap( false );
    softdevice_handler_sd_disable();
    nrf_gpio_cfg_sense_input( SYSOFF_RESTART_PIN_NUM,
                              NRF_GPIO_PIN_PULLUP,
                              NRF_GPIO_PIN_SENSE_HIGH);
    NRF_POWER->SYSTEMOFF = (POWER_SYSTEMOFF_SYSTEMOFF_Enter << POWER_SYSTEMOFF_SYSTEMOFF_Pos);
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
void app_error_handler(uint32_t error_code, uint32_t line_num, const uint8_t * p_file_name)
{
//    nrf_gpio_pin_set(ASSERT_LED_PIN_NO);

    // This call can be used for debug purposes during application development.
    // @note CAUTION: Activating this code will write the stack to flash on an error.
    //                This function should NOT be used in a final product.
    //                It is intended STRICTLY for development/debugging purposes.
    //                The flash write will happen EVEN if the radio is active, thus interrupting
    //                any communication.
    //                Use with care. Un-comment the line below to use.
    // ble_debug_assert_handler(error_code, line_num, p_file_name);

    // On assert, the system can only recover on reset.

    DBGTL_LOG_HEX( "\r\nerror_code", &error_code, 4 );
    DBGTL_LOG_DEC( "line_num  ", line_num );
    DBGTL_LOG_STR( "file name ", (char *)p_file_name );

    DBGTL_LOG_STR( "app_error_handler !!!", "PowerOff" );
    nrf_delay_ms( 10*1000 );
    SysOffRestart();
}

//////////////////////////////////////////////////////////////////////////

void UartOpen( uint8 u8TxPin, uint8 u8RxPin, bool bParity, uint32 u32Baudrate, void *pvUartEvtHandler )
{
    uint32_t err_code;
    app_uart_comm_params_t params;

    params.baud_rate = u32Baudrate;
    params.rx_pin_no = u8RxPin;
    params.tx_pin_no = u8TxPin;
    params.use_parity = bParity;
    params.flow_control = APP_UART_FLOW_CONTROL_DISABLED;

    APP_UART_FIFO_INIT( &params, 16, 512, (app_uart_event_handler_t)pvUartEvtHandler, APP_IRQ_PRIORITY_LOW, err_code );
    APP_ERROR_CHECK(err_code);
}

int dbgtl_uart_write( void *pvBuf, uint32 u32Len )
{
    uint8 *pu8 = pvBuf;

    while( u32Len -- )
    {
#if BOARDTYPE_TP3
#define BD14400_DELAY_US    67
#define TP3_DBGTL_TXPIN     20

        int i;
        nrf_gpio_cfg_output( TP3_DBGTL_TXPIN );

        // 0 ETU
        // 发送起始位
        //__disable_irq();
        nrf_gpio_pin_clear( TP3_DBGTL_TXPIN );
        nrf_delay_us( BD14400_DELAY_US );

        // 1 ETU
        // 发送8位数据
        for( i=0; i<8; i++ )
        {
            if( *pu8 & BIT8( i ) )
            {
                nrf_gpio_pin_set( TP3_DBGTL_TXPIN );
            } 
            else
            {
                nrf_gpio_pin_clear( TP3_DBGTL_TXPIN );
            }
            nrf_delay_us( BD14400_DELAY_US );
        }

        // 9 STOP
        nrf_gpio_pin_set( TP3_DBGTL_TXPIN );
        nrf_delay_us( BD14400_DELAY_US*2 );
        //__enable_irq();

        pu8++;
#else
        app_uart_put( *pu8++ );
#endif
    }

    return 0;
}

#if DBGTL_LOG_FILE_ENABLE
#if BOARDTYPE_NONE
static void Uart_BleGapAuthKeyInput(void * p_event_data, uint16_t event_size)
{
    if( BleGapAuthKeyInput( *(uint8_t *)p_event_data ) )
    {
    }
    else
    {
    }
}

static void Uart_DispStack(void * p_event_data, uint16_t event_size)
{
    uint8_t  *pu8Ptr;
extern uint32_t Stack_Mem;

    // 获取堆栈底
    pu8Ptr = (uint8_t *)((uint32_t)&Stack_Mem);
    while( *pu8Ptr == 0x55 )
    {
        pu8Ptr ++;
    }

    DBGTL_LOG_DEC( "stack unused = ", (uint32_t)pu8Ptr - ((uint32_t)&Stack_Mem) );
}
#endif
#endif

#if BOARDTYPE_TP3
void uart_send_pkg( uint8 *pu8Src, uint32 u32Len )
{
//    DBGTL_LOG_HEX( "uart_send_pkg", pu8Src, 8 );
    
    NRF_UART0->PSELRXD = 255;
    NRF_UART0->PSELTXD = UART_TRX_PIN_NUMBER;

    s_u8UartTxBusy = 1;

    // 0x55 RepID data
    app_uart_put( 0x55 );   // header
    app_uart_put( 0x04 );   // XYGZL_REPORT_XY_ID
    while( u32Len -- )
    {
        app_uart_put( *pu8Src++ );
    }

    while( s_u8UartTxBusy )
    {
    }

    NRF_UART0->PSELTXD = 255;
    NRF_UART0->PSELRXD = UART_TRX_PIN_NUMBER;
}
#endif

void uart_evt_handler(app_uart_evt_t * p_app_uart_event)
{
    uint8 u8RecvDat;

    if( p_app_uart_event->evt_type == APP_UART_DATA_READY )
    {   // recv data
        while( app_uart_get( &u8RecvDat ) == NRF_SUCCESS )
        {   // proc data
            // DBGTL_LOG_HEX( "app_uart_get", s_au8RecvBuf, 4 );
#if BOARDTYPE_TP3
static uint8 s_u8RecvCnt = 0;
static uint8 s_au8RecvBuf[20];

            // 0xaa RepID data
            s_au8RecvBuf[s_u8RecvCnt] = u8RecvDat;
            s_u8RecvCnt ++;
            if( s_u8RecvCnt == 20 )
            {
                APP_ERROR_CHECK( app_sched_event_put( s_au8RecvBuf, 20, radio_recv_pack ) );
                s_u8RecvCnt = 0;
            }
#else   // BOARDTYPE_TP3
#if DBGTL_LOG_FILE_ENABLE
#if BOARDTYPE_NONE
const uint8_t au8KeyTbl[] = {Keyboard_0, Keyboard_1, Keyboard_2, Keyboard_3, Keyboard_4,
                             Keyboard_5, Keyboard_6, Keyboard_7, Keyboard_8, Keyboard_9 };
void dm_paired_data_disp( void );

            if( u8RecvDat == 0x0d )
            {
                u8RecvDat = Keyboard_Return;
                APP_ERROR_CHECK( app_sched_event_put( &u8RecvDat, 1, Uart_BleGapAuthKeyInput ) );
            }
            else if( (u8RecvDat >= '0') && (u8RecvDat <= '9') )
            {
                u8RecvDat = au8KeyTbl[u8RecvDat - '0'];
                APP_ERROR_CHECK( app_sched_event_put( &u8RecvDat, 1, Uart_BleGapAuthKeyInput ) );
            }
            else if( u8RecvDat == 't' )
            {
                APP_ERROR_CHECK( app_sched_event_put( &u8RecvDat, 1, Uart_DispStack ) );
            }
            DBGTL_LOG_HEX( "\r\napp_uart_get", &u8RecvDat, 1 );
#endif  // BOARDTYPE_NONE
#endif  // DBGTL_LOG_FILE_ENABLE
#endif  // BOARDTYPE_TP3
        }
    }
#if BOARDTYPE_TP3
    else if( p_app_uart_event->evt_type == APP_UART_TX_EMPTY )
    {
        s_u8UartTxBusy = 0;
    }
#endif
}

//////////////////////////////////////////////////////////////////////////
#define MAX_NUMBER_INTERRUPTS   32                      /**< Maximum number of interrupts available. */
#define IRQ_ENABLED             0x01                    /**< Field identifying if an interrupt is enabled. */

static void interrupts_disable(void)
{
    uint32_t interrupt_setting_mask;
    uint32_t irq = 0; // We start from first interrupt, i.e. interrupt 0.

    // Fetch the current interrupt settings.
    interrupt_setting_mask = NVIC->ISER[0];

    for (; irq < MAX_NUMBER_INTERRUPTS; irq++)
    {
        if (interrupt_setting_mask & (IRQ_ENABLED << irq))
        {
            // The interrupt was enabled, and hence disable it.
            NVIC_DisableIRQ((IRQn_Type)irq);
        }
    }
}

/**
 * @brief Function for aborting current handler mode and jump to to other application/bootloader.
 *
 * @details This functions will use the address provide (reset handler) to be executed after
 *          handler mode is exited. It creates an initial stack to ensure correct reset behavior
 *          when the reset handler is executed.
 *
 * @param[in]  reset_handler  Address of the reset handler to be executed when handler mode exits.
 *
 * @note This function must never be called directly from 'C' but is intended only to be used from
 *       \ref bootloader_util_reset. This function will never return but issue a reset into
 *       provided address.
 */
__asm void isr_abort(uint32_t reset_handler)
{
xPSR_RESET      EQU 0x21000000  ; Default value of xPSR after System Reset.
EXC_RETURN_CMD  EQU 0xFFFFFFF9  ; EXC_RETURN for ARM Cortex. When loaded to PC the current interrupt service routine (handler mode) willl exit and the stack will be popped. Execution will continue in thread mode.

    LDR   R4,=MASK_ONES         ; Fill with ones before jumping to reset handling. We be popped as R12 when exiting ISR (Cleaning up the registers).
    LDR   R5,=MASK_ONES         ; Fill with ones before jumping to reset handling. We be popped as LR when exiting ISR. Ensures no return to application.
    MOV   R6, R0                ; Move address of reset handler to R6. Will be popped as PC when exiting ISR. Ensures the reset handler will be executed when exist ISR.
    LDR   R7,=xPSR_RESET        ; Move reset value of xPSR to R7. Will be popped as xPSR when exiting ISR.
    PUSH  {r4-r7}               ; Push everything to new stack to allow interrupt handler to fetch it on exiting the ISR.

    LDR   R4,=MASK_ZEROS        ; Fill with zeros before jumping to reset handling. We be popped as R0 when exiting ISR (Cleaning up of the registers).
    LDR   R5,=MASK_ZEROS        ; Fill with zeros before jumping to reset handling. We be popped as R1 when exiting ISR (Cleaning up of the registers).
    LDR   R6,=MASK_ZEROS        ; Fill with zeros before jumping to reset handling. We be popped as R2 when exiting ISR (Cleaning up of the registers).
    LDR   R7,=MASK_ZEROS        ; Fill with zeros before jumping to reset handling. We be popped as R3 when exiting ISR (Cleaning up of the registers).
    PUSH  {r4-r7}               ; Push zeros (R4-R7) to stack to prepare for exiting the interrupt routine.

    LDR   R0,=EXC_RETURN_CMD    ; Load the execution return command into register.
    BX    R0                    ; No return - Handler mode will be exited. Stack will be popped and execution will continue in reset handler initializing other application.
    ALIGN
}

/**
 * @brief Function for aborting current application/bootloader jump to to other app/bootloader.
 *
 * @details This functions will use the address provide to swap the stack pointer and then load
 *          the address of the reset handler to be executed. It will check current system mode
 *          (thread/handler) and if in thread mode it will reset into other application.
 *          If in handler mode \ref isr_abort will be executed to ensure correct exit of handler
 *          mode and jump into reset handler of other application.
 *
 * @param[in]  start_addr  Start address of other application. This address must point to the
               initial stack pointer of the application.
 *
 * @note This function will never return but issue a reset into provided application.
 */
__asm static void bootloader_util_reset(uint32_t start_addr)
{
MASK_ONES       EQU 0xFFFFFFFF  ; Ones, to be loaded into register as default value before reset.
MASK_ZEROS      EQU 0x00000000  ; Zeros, to be loaded into register as default value before reset.

    LDR   R1, [R0]              ; Get App initial MSP for bootloader.
    MSR   MSP, R1               ; Set the main stack pointer to the applications MSP.
    LDR   R0,[R0, #0x04]        ; Load Reset handler into register 0.

    LDR   R2, =MASK_ZEROS       ; Load zeros to R2
    MRS   R3, IPSR              ; Load IPSR to R3 to check for handler or thread mode
    CMP   R2, R3                ; Compare, if 0 then we are in thread mode and can continue to reset handler of bootloader
    BNE   isr_abort             ; If not zero we need to exit current ISR and jump to reset handler of bootloader

    LDR   R4, =MASK_ONES        ; Load ones to R4 to be placed in Link Register.
    MOV   LR, R4                ; Clear the link register and set to ones to ensure no return.
    BX    R0                    ; Branch to reset handler of bootloader
    ALIGN
}

void app_start( uint32_t u32AppAddr )
{
    uint32_t err_code;

    DBGTL_LOG_HEX( "app_start : ", &u32AppAddr, sizeof(u32AppAddr) );
#if DBGTL_LOG_FILE_ENABLE
    nrf_delay_ms( 400 );
#endif

    softdevice_handler_sd_disable();
    interrupts_disable();
    err_code = sd_softdevice_vector_table_base_set(u32AppAddr);
    APP_ERROR_CHECK(err_code);

    bootloader_util_reset(u32AppAddr);
}

//////////////////////////////////////////////////////////////////////////

//
void sd_flash_event_handler(uint32_t sys_evt)
{
    switch(sys_evt)
    {
    case NRF_EVT_FLASH_OPERATION_SUCCESS:
        s_u8SdFlashBusy = 0;
        break;

    case NRF_EVT_FLASH_OPERATION_ERROR:
    default:
        break;
    }
}

//
void boot_flash_write_page( uint32 *pu32Src, uint32 u32Addr )
{
    // 检查写入地址
    if(    ( u32Addr < FLASH_APP_START )
        && ( u32Addr > (FLASH_BOOT_START-FLASH_PAGE_SIZE) ) )
    {
        DBGTL_LOG_HEX( "升级写入地址不对:", &u32Addr, 4 );
        // 升级失败，关机
        SysOffRestart();
    }

    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        // 擦除该页
        DBGTL_LOG_HEX( "nrf_nvmc_page_erase", &u32Addr, 4 );
        s_u8SdFlashBusy = 1;
        sd_flash_page_erase( u32Addr / FLASH_PAGE_SIZE );
        while( s_u8SdFlashBusy )
        {
            app_sched_execute();
        }
        // 解密数据，写入FLASH
        DBGTL_LOG_HEX( "sd_flash_write", pu32Src, 16 );
        Single_DES( 0,                   // 解密
                    "xy3dg12xy3dg12xy",  // 秘钥
                    FLASH_PAGE_SIZE,     // 长度
                    (uint8 *)pu32Src,    // 密文
                    (uint8 *)pu32Src );  // 明文
        DBGTL_LOG_HEX( "sd_flash_write", pu32Src, 16 );
        s_u8SdFlashBusy = 1;
        sd_flash_write( (uint32 *)u32Addr, pu32Src, FLASH_PAGE_SIZE/4 );
        while( s_u8SdFlashBusy )
        {
            app_sched_execute();
        }
        break;

    case RADIO_MODE_GZL:
#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
#endif
        // 停止gazell，否则无法操作flash
        // 先关闭gzl，再用des解密，des需要较大堆栈空间
        nrf_gzll_disable();
        while( true == nrf_gzll_is_enabled() );

        // 擦除该页
        DBGTL_LOG_HEX( "nrf_nvmc_page_erase", &u32Addr, 4 );
        nrf_nvmc_page_erase( u32Addr );

        // 解密数据，写入FLASH
        DBGTL_LOG_HEX( "sd_flash_write", pu32Src, 16 );
        Single_DES( 0,                   // 解密
                    "xy3dg12xy3dg12xy",  // 秘钥
                    FLASH_PAGE_SIZE,     // 长度
                    (uint8 *)pu32Src,    // 密文
                    (uint8 *)pu32Src );  // 明文
        nrf_nvmc_write_words( u32Addr, pu32Src, FLASH_PAGE_SIZE/4 );
        DBGTL_LOG_HEX( "sd_flash_write", pu32Src, 16 );

        // 使能gazell
        nrf_gzll_enable();
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );
        break;

    default:
        APP_ERROR_CHECK( 0x8542 );
        break;
    }
}

static void boot_flash_erease_userdata( void )
{
    uint32 u32Addr;

    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        for( u32Addr = FLASH_DATA_START; u32Addr < FLASH_BOOT_START; u32Addr += FLASH_PAGE_SIZE )
        {
            DBGTL_LOG_HEX( "boot_flash_erease_userdata", &u32Addr, sizeof(u32Addr) );
            s_u8SdFlashBusy = 1;
            sd_flash_page_erase( u32Addr / FLASH_PAGE_SIZE );
            while( s_u8SdFlashBusy )
            {
                app_sched_execute();
            }
        }
        break;

    case RADIO_MODE_GZL:
#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
#endif
        // 停止gazell，否则无法操作flash
        nrf_gzll_disable();
        while( true == nrf_gzll_is_enabled() );

        for( u32Addr = FLASH_DATA_START; u32Addr < FLASH_BOOT_START; u32Addr += FLASH_PAGE_SIZE )
        {
            DBGTL_LOG_HEX( "boot_flash_erease_userdata", &u32Addr, sizeof(u32Addr) );
            nrf_nvmc_page_erase( u32Addr );
        }

        // 使能gazell
        nrf_gzll_enable();
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );
        break;

    default:
        APP_ERROR_CHECK( 0x8542 );
        break;
    }
}

#if BOARDTYPE_TP
static int Stm32_UartWrite( void *pvBuf, uint32 u32Len )
{
    uint8  u8UartPreTxPin;

    // 切换到stm32
    u8UartPreTxPin = NRF_UART0->PSELTXD;
    NRF_UART0->PSELTXD = ST_TX_PIN_NUM;
    // 发送
    dbgtl_uart_write( pvBuf, u32Len );
    //
    NRF_UART0->PSELTXD = u8UartPreTxPin;

    return 0;
}
#endif

void radio_recv_pack(void * p_event_data, uint16_t event_size)
{
    uint8  *pu8RecvData = p_event_data;
    uint16 u16PkgIdx;
    uint32 u32BinAddr;
    uint8_t au8SendBuf[INOUT_REPORT_XY_MAX_LEN];     // hid 报告长度
static uint32 s_au32PageBuf[FLASH_PAGE_SIZE/4];
static uint16 g_u16PkgIdxWanted = 0;

    // xygzl协议bug，键盘led状态不带report ID，而xy report则带ID，需分别处理有效数据位置
    // ble协议均不带report ID

//     DBGTL_LOG_HEX( "radio_recv_pack", &event_size , sizeof(event_size) );
//     DBGTL_LOG_HEX( "radio_recv_pack", p_event_data, 8 );
    if     ( event_size == 19 )
    {   // form gzl
        pu8RecvData ++;     // skip report ID
        Boot_XyGzllStop();
    }
    else if( event_size == 18 )
    {   // from ble
    }
#if BOARDTYPE_TP3
    else if( event_size == 20 )
    {   // from uart
        if( !g_bRfConSta ) 
        {   // 设置RF已连接，停止timer中断
            g_bRfConSta = 1;
            TimerTaskDeinit();

            g_pstRunstaVarl->m_u8CurRadioMode = RADIO_MODE_URT;
        }

        if( pu8RecvData[1] != 0x02 )
        {   // 不是xy rep，丢弃此包
            return;
        }
        pu8RecvData += 2;   // skip header and report ID
    }
#endif
    else
    {   // unknow src
        return;
    }

    // 判断是否是期望的u16PkgIdx
    u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
    if( u16PkgIdx == 0 )
    {
        g_u16PkgIdxWanted = 0;
    }
    if( (g_u16PkgIdxWanted == (u16PkgIdx&0x3fff)) || (((g_u16PkgIdxWanted-1)|0x8000) == u16PkgIdx) )
    {   // 是期望的u16PkgIdx，指向下一u16PkgIdx
        g_bPkgIdxSync = TRUE;
        g_u16PkgIdxWanted ++;

        // 判断包类型
        switch( u16PkgIdx & 0xc000 )
        {
        case 0x0000:    // 51822升级包
            LedInvNumCap();

            // 计算地址
            u32BinAddr = FLASH_APP_START + ( (u16PkgIdx&0x3fff) * 16 );

            // 存入缓存
            memcpy( (uint8 *)s_au32PageBuf + (u32BinAddr%FLASH_PAGE_SIZE), pu8RecvData+2, 16 );

            // 页结尾？
            if( (u32BinAddr%FLASH_PAGE_SIZE) == (FLASH_PAGE_SIZE-16) )
            {
                // 页首地址
                u32BinAddr = (u32BinAddr/FLASH_PAGE_SIZE)*FLASH_PAGE_SIZE;

                // 写入
                boot_flash_write_page( s_au32PageBuf, u32BinAddr );

                // 重置缓存
                memset( s_au32PageBuf, 0xff, sizeof(s_au32PageBuf) );
            }

            break;

        case 0x4000:    // stm32升级包
#if BOARDTYPE_TP
            LedInvNumCap();

            Single_DES( 0,                        // 解密
                        "xy3dg12xy3dg12xy",       // 秘钥
                        16,                       // 长度
                        pu8RecvData+2,            // 密文
                        pu8RecvData+2       );    // 明文
            Stm32_UartWrite( pu8RecvData+2, 16 );
            DBGTL_LOG_HEX( "", pu8RecvData, 4 );
            if( ((u16PkgIdx&0x3fff)*16)%1024 == 0 )
            {
               nrf_delay_ms( 100 );
//                     while( app_uart_get( au8SendBuf ) == NRF_SUCCESS )
//                     {
//                         DBGTL_LOG_HEX( "app_uart_get", au8SendBuf, 1 );
//                     }
            }
#endif
            break;

        case 0x8000:    // 升级结束标志
            LedSetNumCap( true );

            // 清除用户信息
            boot_flash_erease_userdata();

            // 升级完毕，关机
            DBGTL_LOG_HEX( "update done !!!", g_pstRunstaVarl->m_au8CurGzlAddr, GZLL_ADDR_LEN );

            // 等待打印信息
            for( u16PkgIdx=0; u16PkgIdx<1000; u16PkgIdx++ )
            {
                app_sched_execute();
                nrf_delay_ms( 1 );
            }

            // 升级完毕，关机
            g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SW;     // 进入软件重启
            SysOffRestart();

            break;

        case 0xc000:
            g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SW;     // 进入软件重启
            SysOffRestart();
            break;

        default:
            break;
        }

        // 发送ACK
        memcpy( au8SendBuf, "\x11\x22\x33\x44\x55\x66\x77\x88\x99\xaa\xbb\xcc\xdd\xee\xff", sizeof(au8SendBuf) );
    }
    else
    {
        g_bPkgIdxSync = FALSE;

        // u16PkgIdx不符，丢弃
        DBGTL_LOG_HEX( "u16PkgIdx         !!!", &u16PkgIdx,         2 );
        DBGTL_LOG_HEX( "g_u16PkgIdxWanted !!!", &g_u16PkgIdxWanted, 2 );

        // 发送期望的id
        memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );
        memcpy( au8SendBuf, &g_u16PkgIdxWanted, sizeof(g_u16PkgIdxWanted) );
    }

    if     ( event_size == 19 )
    {   // form gzl
        if( !g_bPkgIdxSync )
        {   // 包序号需同步，发送需要的包序号给主机
            XyGzllXySendRep( au8SendBuf, 15 );
        }
        // GZL模式用ping包触发数据接收
        Boot_XyGzllStart();
    }
    else if( event_size == 18 )
    {   // from ble
//        DBGTL_LOG_HEX( "radio_send_pack", au8SendBuf, 4 );
        HidsXySendRep( au8SendBuf, INOUT_REPORT_XY_MAX_LEN );
    }
#if BOARDTYPE_TP3
    else if( event_size == 20 )
    {   // from uart
        uart_send_pkg( au8SendBuf, 18 );
    }
#endif
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
#if 1   // 表在flash，节省ram
static const unsigned long s_au32Crc32ValTbl[] =
{
    0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
    0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988, 0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
    0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
    0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
    0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172, 0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
    0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
    0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
    0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924, 0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
    0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
    0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
    0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e, 0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
    0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
    0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
    0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0, 0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
    0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
    0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
    0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a, 0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
    0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
    0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
    0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc, 0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
    0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
    0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
    0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236, 0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
    0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
    0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
    0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38, 0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
    0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
    0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
    0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2, 0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
    0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
    0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
    0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94, 0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};
void Crc32TableGen (void )
{
}
#else   // 表在ram，节省flash
static unsigned long s_au32Crc32ValTbl[256];
void Crc32TableGen( void )
{
    int i, j;
    unsigned long c, poly;          /* terms of polynomial defining this crc (except x^32): */
    static const unsigned char p[] = {0,1,2,4,5,7,8,10,11,12,16,22,23,26};            /* make exclusive-or pattern from polynomial (0xedb88320L) */
    poly = 0L;
    for(i = 0; i < sizeof(p)/sizeof(unsigned char); i++)
    {
        poly |= 1L << (31 - p[i]);
    }
    for(i = 0; i < 256; i++)
    {
        c = (unsigned long)i;
        for(j = 0; j < 8; j++)
        {
            c = ( c & 1 ) ? poly ^ ( c >> 1 ) : ( c >> 1 );
        }
        s_au32Crc32ValTbl[i] = c;
    }

    return;
}
#endif

// 分段计算CRC32，第一段ui32Crc32Ori应为0xffffffff，最后一段返回结果应取反(^0xffffffff)
unsigned long Crc32( unsigned long ui32Crc32Ori, const unsigned char * paui8Src, unsigned long ui32Len )
{
    while(0 != (ui32Len--))
    {
        ui32Crc32Ori = (ui32Crc32Ori >> 8) ^ s_au32Crc32ValTbl[(ui32Crc32Ori & 0xFF) ^ *paui8Src++];
    }

    return ui32Crc32Ori;
}

void CfgUpdateCrc( void )
{
    g_pstProductCfg->m_u32CfgCrc = Crc32( 0xffffffff, (uint8_t *)g_pstProductCfg, CFGCRC_LENGTH );
    g_pstProductCfg->m_u32CfgCrc ^= 0xffffffff;
}

//////////////////////////////////////////////////////////////////////////
/**@brief Function for bootloader main entry.
    1，判断重启原因
    2，检查配置结构体
    3，是否进入APP
    4，等待dongle发送命令

    1，POR进入  boot gzl
    2，超时进入 boot ble
    3，超时进入 app  gzl
    4，超时进入 app  ble cfg
 */
int main(void)
{
    int i;
    uint32_t u32Addr;
    uint32_t u32CalCrcCal;
    uint32_t u32ImgLen;
    uint32_t u32ImgCrc;
    uint8_t  u8BootBoardtype = 0;
    uint8_t  u8AppBoardtype  = 0;

    DBGTL_LOG_FUN_ENABLE( 1 );

    // 打开串口
#if BOARDTYPE_NONE
    UartOpen( UART_TX_PIN_NUMBER, UART_RX_PIN_NUMBER,
              false, UART_BAUDRATE_BAUDRATE_DEBUG,     uart_evt_handler );
#else
    UartOpen( UART_TX_PIN_NUMBER, UART_RX_PIN_NUMBER,
              false, UART_BAUDRATE_BAUDRATE_Baud38400, uart_evt_handler );
#endif
#if BOARDTYPE_TP3
    NRF_UART0->PSELTXD = 255;
    NRF_UART0->PSELRXD = UART_TRX_PIN_NUMBER;
#endif

    DBGTL_LOG_HEX( "\r\n\r\nchip boot start ...",  &(g_pstRunstaVarl->m_u16BootKey), 2 );
#if DBGTL_LOG_FILE_ENABLE
extern uint32_t Stack_Mem;
extern uint32_t __initial_sp;
    // 将堆栈初始化为0x55
    u32Addr = ((uint32_t)&__initial_sp);
    DBGTL_LOG_HEX( "stack start = ",  &u32Addr, sizeof(u32Addr) );
    u32Addr = ((uint32_t)&Stack_Mem);
    DBGTL_LOG_HEX( "stack end   = ",  &u32Addr, sizeof(u32Addr) );

    DBGTL_LOG_DEC( "stack size  = ",  ((uint32_t)&__initial_sp) - ((uint32_t)&Stack_Mem) );
    memset( (uint8 *)u32Addr, 0x55, ((uint32_t)&__initial_sp) - ((uint32_t)&Stack_Mem) - 128 );
#endif

    // 判断重启原因，清除重启原因。
    u32Addr = NRF_POWER->RESETREAS;
    NRF_POWER->RESETREAS = u32Addr;
    DBGTL_LOG_HEX( "RESETREAS : ", &(u32Addr),  4 );
    if( u32Addr & POWER_RESETREAS_OFF_Msk )
    {   // 应用程序重启
        s_bPOR = false;
    }
    else
    {   // 上电重启
        s_bPOR = true;

        // 在sysoff状态下保存所有ram内容
        u32Addr = NRF_POWER->RAMON;
        NRF_POWER->RAMON =  (POWER_RAMON_ONRAM0_RAM0On  << POWER_RAMON_ONRAM0_Pos)  | (POWER_RAMON_ONRAM1_RAM1On  << POWER_RAMON_ONRAM1_Pos)
                          | (POWER_RAMON_OFFRAM0_RAM0On << POWER_RAMON_OFFRAM0_Pos) | (POWER_RAMON_OFFRAM1_RAM1On << POWER_RAMON_OFFRAM1_Pos);
        DBGTL_LOG_HEX( "RAMON     : ", &(u32Addr),  4 );
        nrf_delay_ms( 100 );
    }

    // 系统初始化
    ble_stack_init();

    // 生成CRC32表
    Crc32TableGen();

    // 计算高端ram中的crc
    DBGTL_LOG_HEX( "m_u32CfgCrc  : ", &(g_pstProductCfg->m_u32CfgCrc),  sizeof(g_pstProductCfg->m_u32CfgCrc) );
    u32CalCrcCal = Crc32( 0xffffffff, (uint8_t *)g_pstProductCfg, CFGCRC_LENGTH );
    u32CalCrcCal ^= 0xffffffff;
    if( s_bPOR || (u32CalCrcCal != g_pstProductCfg->m_u32CfgCrc) )
    {   // 上电重启或高端ram中的内容无效，重置配置。不要计算CRC，让应用程序知道配置结构体无效
        DBGTL_LOG_HEX( "u32CalCrcCal : ", &u32CalCrcCal,  sizeof(u32CalCrcCal) );
        memset( g_pstProductCfg, 0x00, sizeof(PRODUCT_CONFIG_T) );
        // 广播地址，GAZELL模式信道0
        memset( g_pstProductCfg->m_au8DongleAddrList, 0xff, sizeof(g_pstProductCfg->m_au8DongleAddrList) );
        // 更新CRC
        CfgUpdateCrc();

#if BOARDTYPE_TP3
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_URT;
#else
        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
#endif
        g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
        memset( g_pstRunstaVarl->m_au8CurGzlAddr, 0xff, GZLL_ADDR_LEN );
        // 通知app是por启动
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_POR;
    }

    // 是否进入boot模式？
#if BOARDTYPE_TP     // tp板子没按住蓝键上电则进入应用程序
    if( !GetThinkVantageKey() )
    {   // 蓝键没有按下
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3   // 普通板子SYSOFF重启后进入应用程序，POR重启则进入boot
    if( !s_bPOR 
#if DBGTL_LOG_FILE_ENABLE
        || 0
#endif
        )
    {   // 不是上电启动
#endif
        // 检查bootkey
        DBGTL_LOG_HEX( "check boot key  : ", &(g_pstRunstaVarl->m_u16BootKey),  sizeof(g_pstRunstaVarl->m_u16BootKey) );
        if( (g_pstRunstaVarl->m_u16BootKey != BOOTKEY_ENBOOTGZL) && (g_pstRunstaVarl->m_u16BootKey != BOOTKEY_ENBOOTBLE) )
        {   // bootkey不需进入boot，检查板子类型
            u8BootBoardtype = *(uint8 *)(FLASH_BOOT_START + IMG_BDT_ADDR);
            u8AppBoardtype  = *(uint8 *)(FLASH_APP_START  + IMG_BDT_ADDR);
            DBGTL_LOG_HEX( "u8BootBoardtype : ", &(u8BootBoardtype),  sizeof(u8BootBoardtype) );
            DBGTL_LOG_HEX( "u8AppBoardtype  : ", &(u8AppBoardtype),   sizeof(u8AppBoardtype)  );
            // 判断板子类型，app与boot相同或任意一个为0（调试模式）
            if( (u8BootBoardtype==u8AppBoardtype) || (u8BootBoardtype==0x00000000) || (u8AppBoardtype==0x00000000) )
            {   // 板子类型相同或为调试固件
                // 判断app类型
                DBGTL_LOG_HEX( "IMG_IMT_ADDR : ", (uint32 *)(FLASH_APP_START  + IMG_IMT_ADDR), 4 );
                if     ( *(uint32 *)(FLASH_APP_START  + IMG_IMT_ADDR) == IMG_TYPE_APP )
                {   // 是app，加快速度直接启动
                    app_start( FLASH_APP_START );
                }
                else if( *(uint32 *)(FLASH_APP_START  + IMG_IMT_ADDR) == IMG_TYPE_BOOTUPDATE )
                {   // 是boot升级程序，检查完整性
                    // 获取CRC和长度
                    memcpy( &u32ImgCrc,  (uint8 *)(FLASH_APP_START+IMG_CRC_ADDR),  4 );
                    DBGTL_LOG_HEX( "u32ImgCrc : ", &u32ImgCrc, sizeof(u32ImgCrc) );
                    memcpy( &u32ImgLen, (uint8 *)(FLASH_APP_START+IMG_CRC_ADDR+4), 4 );
                    DBGTL_LOG_HEX( "u32ImgLen : ", &u32ImgLen, sizeof(u32ImgLen) );
                    // 检查长度，长度有错则进入boot
                    if( (u32ImgLen>0) && (u32ImgLen<=FLASH_APP_LEN_MAX) )
                    {
                        // 计算app image的crc
                        u32CalCrcCal  = Crc32( 0xffffffff,   (uint8 *)(FLASH_APP_START),                IMG_CRC_ADDR                 );
                        u32CalCrcCal  = Crc32( u32CalCrcCal, (uint8 *)(FLASH_APP_START+IMG_LEN_ADDR+4), u32ImgLen - (IMG_LEN_ADDR+4) );
                        u32CalCrcCal ^= 0xffffffff;
                        DBGTL_LOG_HEX( "u32CalCrcCal : ", &u32CalCrcCal, sizeof(u32CalCrcCal) );

                        // 是否损坏？
                        if( u32CalCrcCal == u32ImgCrc )
                        {   // image CRC正确，启动应用程序
                            DBGTL_LOG_STR( "Bootupdate start ...", NULL );
                            app_start( FLASH_APP_START );
                        }
                        else
                        {   // 升级app损坏，三长两短。进入boot。
                            LedInit();
                            LedSetNumCap( true );

                            DBGTL_LOG_STR( "Bootupdate image damaged !!!", NULL );
                            for( i=0; i<20; i++ )
                            {
                                LedSetNumCap( true );
                                nrf_delay_ms( 1000 );
                                LedInvNumCap();
                                nrf_delay_ms( 1000 );
                                LedInvNumCap();
                                nrf_delay_ms( 1000 );

                                LedInvNumCap();
                                nrf_delay_ms( 100 );
                                LedInvNumCap();
                                nrf_delay_ms( 100 );

                                LedSetNumCap( false );
                                nrf_delay_ms( 3000 );
                            }
                        }
                    }
                }
                else
                {
                    DBGTL_LOG_STR( "IMG_IMT_ADDR : ", "Unknow app image type" );
                }
            }
        }
    }

    // 不是sysoff模式重启，或bootkey有效，或appimg无效，进入boot模式
    DBGTL_LOG_STR( "Enter boot  ...", NULL );

#if BOARDTYPE_TP
    // 使stm32进入boot
    nrf_gpio_cfg_output( ST_TX_PIN_NUM );
    nrf_gpio_pin_set   ( ST_TX_PIN_NUM );
    nrf_delay_ms( 1000 );
    Stm32_UartWrite( "b", 1 );
#endif

    // 初始化LED，点亮num
    LedInit();
    LedSetNumCap( true );

#if !DBGTL_LOG_FILE_ENABLE
    // 等待2秒，防止接收器和主板同时上电进入boot
    nrf_delay_ms( 2000 );
#endif

    // 打开电源，等待按键释放
#if BOARDTYPE_TP     // tp板子上电
    TpPowerOn();
    PwrKeyWaitRelease();
#endif

#if 0
    // 打印用户区数据
    for( u32Addr = FLASH_DATA_START; u32Addr < FLASH_BOOT_START; u32Addr += FLASH_PAGE_SIZE )
    {
        DBGTL_LOG_HEX( "u32Addr", &u32Addr, sizeof(u32Addr) );
        DBGTL_LOG_MEMDUMP8( "", u32Addr, 64 );
        nrf_delay_ms( 200 );
    }
#endif

    // 因为板子类型不同进入boot，先闪灯
    if( u8BootBoardtype != u8AppBoardtype )
    {
        for( i=0; i<200; i++ )
        {
            nrf_delay_ms( 100 );
            LedInvNumCap();
        }
    }

    // 初始化调度器和定时器
    APP_SCHED_INIT(SCHED_MAX_EVENT_DATA_SIZE, SCHED_QUEUE_SIZE);
    TimerTaskInit();

    if( s_bPOR || (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_ENBOOTGZL) )
    {   // 上电重启，先进入gazell模式
        DBGTL_LOG_STR( "Radio mode ", "GZL" );
        // 停止softdevice
        APP_ERROR_CHECK( sd_softdevice_disable() );

        g_pstRunstaVarl->m_u8CurRadioMode = RADIO_MODE_GZL;
        // 超时后进入蓝牙boot
        g_pstRunstaVarl->m_u16BootKey     = BOOTKEY_ENBOOTBLE;
        g_u32PwrDnTimerCnt                /= 3;                    // gzl模式只广播10秒钟

        // 初始化gazell。如果是由APP进入boot，则RF地址在配置结构体中。如果是POR进入boot，则为广播地址，需重新插拔USB接收器配对。
        Boot_XyGzllInit();
        Boot_XyGzllStart();
    }
    else
    {
        DBGTL_LOG_STR( "Radio mode ", "BLE" );

        g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_BLE;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = RADIO_BTBOOTCH_NUM;
        // 超时后por重启
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_POR;

        // 初始化协议栈
        device_manager_init( RADIO_RFCH_CLEAR_CRU );
        gap_params_init();
        advertising_init(BLE_GAP_ADV_FLAGS_LE_ONLY_LIMITED_DISC_MODE);
        conn_params_init();

        // 初始化服务
        dis_init();
        hids_init();

        // 开始广播
        advertising_start( 60 );
    }

    // 开始主循环
    while( 1 )
    {
        // 检测应用调度器
        app_sched_execute();

        // 检测自动断电计数器或电源键
        if( !g_bRfConSta )
        {
            g_u32PwrDnTimerCnt --;
        }
        if(    (g_u32PwrDnTimerCnt == 0)
#if BOARDTYPE_TP | BOARDTYPE_TP2 |BOARDTYPE_TP3    // tp板子检测Fn按键，按下则重启
            || TpFnCheck()
#endif
            )
        {   // 超时重启
            Boot_XyGzllStop();
            SysOffRestart();
        }

        // 判断链接状态，控制num灯
        if( g_bRfConSta )
        {
            LedSetNumCap( true );
        }
        else
        {
            if( (g_u32PwrDnTimerCnt%20000) == 0 )
            {
                DBGTL_LOG_DEC( "g_u32PwrDnTimerCnt : ", g_u32PwrDnTimerCnt );
                LedInvNumCap();
            }
        }
    }
}

int memchk( uint8 *pu8Src, uint8 u8Des, uint32 u32Len )
{
    while( u32Len -- )
    {
        if( *pu8Src != u8Des )
        {
            return -1;
        }
        else
        {
            pu8Src++;
        }
    }

    return 0;
}

void HardFault_Handler( void )
{
    APP_ERROR_HANDLER( 0x5435 );
}
