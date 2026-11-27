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

// softdevice
#include "softdevice_handler.h"

// chip
#include "nrf_gpio.h"
#include "nrf_delay.h"

// app_common
#include "app_uart.h"

// app
#include "main.h"
#include "hids.h"

//////////////////////////////////////////////////////////////////////////

// ram最高端用于暂存配置内容和写入等待标志，此处初始化程序不会清零
// 写入过程为：将写入内容放置在RAM最高端，设置等待写入标志 -》 重启 -》 检测到高端RAM中数据合法且等待写入标志有效，写入FLASH
// 选择RFCH为：将写入内容放置在RAM最高端，清除等待写入标志 -》 重启 -》 检测到高端RAM中数据合法且等待写入标志无效，只采用新配置，不写入FLASH
       PRODUCT_CONFIG_T                *g_pstProductCfg = (PRODUCT_CONFIG_T *)(0x20004000 - sizeof(PRODUCT_CONFIG_T));
       RUNSTA_VAR_T                    *g_pstRunstaVarl = (RUNSTA_VAR_T     *)(0x20004000 - sizeof(PRODUCT_CONFIG_T) - sizeof(RUNSTA_VAR_T));

       uint16                           g_u16CmdSta       = 0x0000;   // 命令状态
       uint16                           g_u16PkgIdxWanted = 0;
       bool                             g_bRfConSta       = 0;
#if BOARDTYPE_NONE | BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
static uint8                            s_u8UartPollMode  = 0;
#endif
static volatile uint8                   s_u8SdFlashBusy   = 0;

#if DBGTL_LOG_FILE_ENABLE
       TIMER_TASK_TCB                   s_stTimerTask;
#endif

#if BOARDTYPE_TP3
       TIMER_TASK_TCB                   s_stBackgroundTimerTask;
volatile uint8                          g_u8UartTxBusy  = 0;
#endif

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
    int i;

    DBGTL_LOG_FUN_ENABLE( 1 );

#if DBGTL_LOG_FILE_ENABLE
    nrf_delay_ms( 1000 );   // 延时等待串口打印完毕
#endif

    // This call can be used for debug purposes during application development.
    // @note CAUTION: Activating this code will write the stack to flash on an error.
    //                This function should NOT be used in a final product.
    //                It is intended STRICTLY for development/debugging purposes.
    //                The flash write will happen EVEN if the radio is active, thus interrupting
    //                any communication.
    //                Use with care. Un-comment the line below to use.
    // ble_debug_assert_handler(error_code, line_num, p_file_name);

    // 禁止所有中断
     __disable_irq();

    // On assert, the system can only recover on reset.
#if BOARDTYPE_NONE | BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
    s_u8UartPollMode = 1;
#endif

    nrf_gpio_cfg_output(UART_TX_PIN_NUMBER);
    NRF_UART0->PSELTXD       = UART_TX_PIN_NUMBER;
#if BOARDTYPE_NONE
    NRF_UART0->BAUDRATE      = UART_BAUDRATE_BAUDRATE_DEBUG << UART_BAUDRATE_BAUDRATE_Pos;
#else
    NRF_UART0->BAUDRATE      = UART_BAUDRATE_BAUDRATE_Baud14400 << UART_BAUDRATE_BAUDRATE_Pos;
#endif
    NRF_UART0->CONFIG        = (UART_CONFIG_PARITY_Excluded << UART_CONFIG_PARITY_Pos);
    NRF_UART0->ENABLE        = (UART_ENABLE_ENABLE_Enabled << UART_ENABLE_ENABLE_Pos);
    NRF_UART0->EVENTS_RXDRDY = 0;
    NRF_UART0->EVENTS_TXDRDY = 0;
    NRF_UART0->CONFIG       &= ~(UART_CONFIG_HWFC_Enabled << UART_CONFIG_HWFC_Pos);
    NRF_UART0->PSELRTS       = UART_PIN_DISCONNECTED;
    NRF_UART0->PSELCTS       = UART_PIN_DISCONNECTED;
    NRF_UART0->TASKS_STARTTX = 1;
    NRF_UART0->TASKS_STARTRX = 1;

    DBGTL_LOG_HEX( "\r\nerror_code", &error_code, 4 );
    DBGTL_LOG_DEC( "line_num  ", line_num );
    DBGTL_LOG_STR( "file name ", (char *)p_file_name );

    for( i=0; i<100; i++ )
    {
        leds_all_set( 0 );
        nrf_delay_ms( 100 );

        leds_all_set( 1 );
        nrf_delay_ms( 100 );
    }
    nrf_delay_ms( 1000 );

    DBGTL_LOG_STR( "app_error_handler !!!", "PowerOff" );

#if DBGTL_LOG_FILE_ENABLE   // 调试状态则在此死循环
    while( 1 );
#else
#if BOARDTYPE_TP            // tp板子直接下电
    while( 1 )
    {
        nrf_gpio_cfg_output( POWER_CONTROL_PIN );
        nrf_gpio_pin_clear ( POWER_CONTROL_PIN );
    }
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3   // none和mx板子重启至boot
    // 重启
    NVIC_SystemReset();
    DBGTL_LOG_FUN_RESTORE();
#endif
#endif
}

static void BleInit( uint8_t u8RfchDelType )
{
    // 初始化协议栈
    device_manager_init( u8RfchDelType );
    gap_params_init();
    advertising_init(BLE_GAP_ADV_FLAGS_LE_ONLY_LIMITED_DISC_MODE);
    conn_params_init();

    // 初始化服务
    dis_init();
    hids_init();
    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_BTCFG) )
    {
        bas_init();
    }

    // BLE模式RF初始状态为未连接状态，显示RFCH信息
    leds_event( LED_EVENT_CON, RfPairedChk() | ((g_pstRunstaVarl->m_u8CurRadioMode)<<4) | g_pstRunstaVarl->m_u8CurRadioCentralNum );
}

//////////////////////////////////////////////////////////////////////////

//
void sd_flash_event_handler( uint32_t sys_evt )
{
    switch(sys_evt)
    {
    case NRF_EVT_FLASH_OPERATION_SUCCESS:
        s_u8SdFlashBusy = 0;
        break;

    case NRF_EVT_FLASH_OPERATION_ERROR:
        APP_ERROR_HANDLER( 0X6546 );
        break;

    default:
        break;
    }
}

//
void sd_flash_erase_wait( uint32 u32Addr )
{
    // 检查写入地址
    if( ( u32Addr < FLASH_DATA_START ) || ( u32Addr > FLASH_BOOT_START ) )
    {
        DBGTL_LOG_HEX( "升级写入地址不对:", &u32Addr, 4 );
        // 升级失败，关机
        APP_ERROR_HANDLER( 0x6654 );
    }

    // 擦除该页
    DBGTL_LOG_HEX( "sd_flash_page_erase", &u32Addr, 4 );
    s_u8SdFlashBusy = 1;
    sd_flash_page_erase( u32Addr / FLASH_PAGE_SIZE );
    while( s_u8SdFlashBusy )
    {
        app_sched_execute();
    }
}

void sd_flash_write_wait( uint32 u32Addr, uint32 *pu32Src, uint32 u32Len8 )
{
    // 检查写入地址
    if( ( u32Addr < FLASH_DATA_START ) || ( u32Addr > FLASH_BOOT_START ) )
    {
        DBGTL_LOG_HEX( "升级写入地址不对:", &u32Addr, 4 );
        // 升级失败，关机
        APP_ERROR_HANDLER( 0x6654 );
    }
    if( (u32Len8 % 4) != 0 )
    {
        APP_ERROR_HANDLER( 0x6655 );
    }

    // 写入FLASH
    DBGTL_LOG_HEX( "sd_flash_write", pu32Src, 16 );
    s_u8SdFlashBusy = 1;
    sd_flash_write( (uint32 *)u32Addr, pu32Src, u32Len8/4 );
    while( s_u8SdFlashBusy )
    {
        app_sched_execute();
    }
}

//////////////////////////////////////////////////////////////////////////
void XyRepSend( uint8 *pu8KbRep, uint32 u32Len )
{
    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        HidsXySendRep( pu8KbRep, u32Len );
        break;
    case RADIO_MODE_GZL:
        XyGzllXySendRep( pu8KbRep, u32Len );
        break;
#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        XyUartXySendRep( pu8KbRep, u32Len );
        break;
#endif
    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }
}

void DoRfCmd( uint8 *pu8CmdPara )
{
    uint8  u8BatPercent;
    uint32 u32BatVol;
    int    i;

    DBGTL_LOG_HEX( "DoRfCmd : ", pu8CmdPara, 4 );

    switch( pu8CmdPara[0] )
    {
    case 0x44:  // 开始发送扫描码
        XyRepSend( pu8CmdPara, 1 );
        KeyBoardSendScanKeyCodeStart();
        KeyBoardStop();
        KeyBoardStart( 300 );      // 键盘慢速扫描，防止发送频率过高
        break;

    case 0x45:  // 停止发送扫描码
        XyRepSend( pu8CmdPara, 1 );
        KeyBoardSendScanKeyCodeStop();
        KeyBoardStop();
        KeyBoardStart( 10 );        // 恢复正常扫描
        break;

    case 0x60:  // IO全部为输入，参数为上下拉配置
        XyRepSend( pu8CmdPara, 1 );
        for( i=0; i<31; i++ )
        {
            nrf_gpio_cfg_input( i, (nrf_gpio_pin_pull_t)pu8CmdPara[1] );
        }
        break;
    case 0x61:  // 设置IO方向
        XyRepSend( pu8CmdPara, 1 );
        NRF_GPIO->DIR = MAKE_U32_LITENDIAN( &pu8CmdPara[1] );
        break;
    case 0x62:  // 设置IO输出
        XyRepSend( pu8CmdPara, 1 );
        NRF_GPIO->OUT = MAKE_U32_LITENDIAN( &pu8CmdPara[1] );
        break;
    case 0x63:  // 读取IO电平
        XyRepSend( (uint8 *)&(NRF_GPIO->IN), sizeof(NRF_GPIO->IN) );
        break;

    case 0x66:  // 调整pwm
        XyRepSend( pu8CmdPara, 1 );
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        led_bl_set( pu8CmdPara[1] );
#endif
        break;

    case 0x67:  // IO置高
        XyRepSend( pu8CmdPara, 1 );
        if( pu8CmdPara[1] < 31 )
        {
            nrf_gpio_cfg_output( pu8CmdPara[1] );
            nrf_gpio_pin_set   ( pu8CmdPara[1] );
        }
        break;

    case 0x68:  // IO置低
        XyRepSend( pu8CmdPara, 1 );
        if( pu8CmdPara[1] < 31 )
        {
            nrf_gpio_cfg_output( pu8CmdPara[1] );
            nrf_gpio_pin_clear ( pu8CmdPara[1] );
        }
        break;

    case 0x69:  // 读取电池电量
        u8BatPercent = battery_check();
        XyRepSend( &u8BatPercent, sizeof(u8BatPercent) );
        break;

    case 0x6a:  // 读取电池电压
        u32BatVol = bat_vol_read();
        XyRepSend( (uint8 *)&u32BatVol, sizeof(u32BatVol) );
        break;

    case 0x6b:  // 读取版本号
        XyRepSend( __DATE__, strlen(__DATE__) + 1 );
        break;

    case 0xcc:  // 重启到boot
        XyRepSend( pu8CmdPara, 1 );
        // 置重启标志
#if BOARDTYPE_TP3
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_ENBOOTGZL;
#else
        g_pstRunstaVarl->m_u16BootKey =
            ( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL ) ? BOOTKEY_ENBOOTGZL : BOOTKEY_ENBOOTBLE;
#endif
        // 重启
        SystemOffRestartLedFlash();
        break;
#if BOARDTYPE_TP3
    case 0xdd:  // 重启到URT模式
        if( g_pstRunstaVarl->m_u8CurRadioMode != RADIO_MODE_URT )
        {
            g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
            g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_URT;
            g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
            SystemOffRestartLedFlash();
        }
        break;
#endif
    }
}

void radio_recv_pack(void * p_event_data, uint16_t event_size)
{
    uint8  *pu8RecvData = p_event_data;
    uint16 u16PkgIdx;

    DBGTL_LOG_FUN_ENABLE( 1 );

//     DBGTL_LOG_HEX( "radio_recv_pack", &event_size , sizeof(event_size) );
//     DBGTL_LOG_HEX( "radio_recv_pack", p_event_data, 8 );

    // xygzl协议bug，键盘led状态不带report ID，而xy report则带ID，需分别处理有效数据位置
    // ble协议均不带report ID

    // 判断包类型
    if( event_size == 1 )
    {   // 键盘LED控制
        KeyBoardCharWrite( *pu8RecvData );
    }
    else if(    ((event_size == 19) && (*pu8RecvData == 0x02))  // 来自gzl
             || ( event_size == 18 )                            // 来自ble
#if BOARDTYPE_TP3
             || ( event_size == 20 )                            // 来自uart
#endif
            )
    {   // 自定义report，长度和report ID都符合
        // 来自gzl需跳过report ID
        if( event_size == 19 )
        {   // skip ID
            pu8RecvData++;
        }
#if BOARDTYPE_TP3
        if( event_size == 20 )
        {   // 来自UART
            if( pu8RecvData[1] == 0x01 )
            {   // report id来自键盘，设置键盘LED
                KeyBoardCharWrite( *(pu8RecvData+2) );
            }
            if( pu8RecvData[1] != 0x02 )
            {   // report id不是自定义，直接返回
                return;
            }
            // 如果不在UART模式，则重启进入UART模式
            // 在其它模式连接成功前，UART接收引脚还在stm32上，允许主机读取配置等操作
            if( g_pstRunstaVarl->m_u8CurRadioMode != RADIO_MODE_URT )
            {
                g_pstRunstaVarl->m_u16BootKey           = BOOTKEY_RES_SW;
                g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_URT;
                g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
                SystemOffRestartLedFlash();
            }
            // 调整指针，准备处理数据
            pu8RecvData += 2;   // skip header and report ID
        }
#endif

        switch( g_u16CmdSta )
        {
        case 0x0000:  // 空闲，主机没有发送命令
            DBGTL_LOG_HEX( "Recv Cmd : ", pu8RecvData, 2 );
            switch( pu8RecvData[0] )
            {
            case 0x3e:  // 直接执行
                DoRfCmd( pu8RecvData+1 );
                break;

            case 0x3f:  // 改变状态
                g_u16CmdSta = MAKE_U16_LITENDIAN( pu8RecvData );
                g_u16PkgIdxWanted = 0;
                XyRepSend( (uint8 *)&g_u16CmdSta, sizeof(g_u16CmdSta) );
                // 接收到命令，提高XyGzll心跳频率
                if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL )
                {
                    XyGzllStop();
                    XyGzllStart( 20, 30 );
                }
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3 // tp和mx板子才有小红点
                TrackPointStop();
#endif
                break;

            default:    // 无效命令类
                break;
            }
            break;

        case 0x113f:  // 接收配置
            u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
            DBGTL_LOG_DEC( "Update config : ", u16PkgIdx );
            // 是否是期望的u16PkgIdx
            if( g_u16PkgIdxWanted == u16PkgIdx )
            {
                // 是否接收完毕
                if( (u16PkgIdx*16) == sizeof(PRODUCT_CONFIG_T) )
                {   // 接收完毕
                    DBGTL_LOG_HEX( "Update cfg : ", &u16PkgIdx, 2 );
                    APP_ERROR_CHECK( app_sched_event_put( NULL, 0, CfgWrite ) );
                }
                else if( (u16PkgIdx*16) < sizeof(PRODUCT_CONFIG_T) )
                {   // 未接收完毕
                    memcpy( (uint8 *)g_pstProductCfg + u16PkgIdx*16, pu8RecvData+2, 16 );
                    // 下一包
                    g_u16PkgIdxWanted ++;
                }
                else
                {   // 出错
#if DBGTL_LOG_FILE_ENABLE
                    APP_ERROR_HANDLER( 0x5432 );
#endif

                    // 恢复命令状态
                    g_u16CmdSta = 0x0000;
                    // 发送配置完毕，恢复XyGzll心跳频率
                    if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL )
                    {
                        XyGzllStop();
                        XyGzllStart( 200, 30 );
                    }
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3 // tp和mx板子才有小红点
                    TrackPointStart();
#endif
                }
            }

            if( u16PkgIdx == 0x113f )
            {   // 重复收到改变状态命令
                XyRepSend( (uint8 *)&u16PkgIdx, sizeof(u16PkgIdx) );
            }
            else
            {   // 返回期望的包ID
                XyRepSend( (uint8 *)&g_u16PkgIdxWanted, sizeof(g_u16PkgIdxWanted) );
            }
            break;

        case 0x223f:  // 发送配置
            u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
            DBGTL_LOG_HEX( "Read cfg : ", &u16PkgIdx, 2 );
            // 判断包地址合法性
            if( (u16PkgIdx*8) <= (sizeof(PRODUCT_CONFIG_T)-8) )
            {
                // u16PkgIdx指定读取位置，每次读取8字节
                memcpy( pu8RecvData+2, (uint8 *)g_pstProductCfg + u16PkgIdx*8, 8 );
                // 发送2字节u16PkgIdx，8字节数据
                XyRepSend( pu8RecvData, 2+8 );
            }
            else if( u16PkgIdx == 0x223f )
            {   // 重复收到改变状态命令
                XyRepSend( (uint8 *)&u16PkgIdx, sizeof(u16PkgIdx) );
            }
            else
            {   // 不合法或读取完毕
                // 恢复命令状态
                g_u16CmdSta = 0x0000;
                // 发送配置完毕，恢复XyGzll心跳频率
                if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL )
                {
                    XyGzllStop();
                    XyGzllStart( 200, 30 );
                }
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3 // tp和mx板子才有小红点
                TrackPointStart();
#endif
            }
            break;

        case 0x333f:  // 接收按键层数据
            u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
            DBGTL_LOG_DEC( "Update keylayer : ", u16PkgIdx );
            // 是否是期望的u16PkgIdx
            if( g_u16PkgIdxWanted == u16PkgIdx )
            {
                // 如果是第0包，需先擦除
                if( u16PkgIdx == 0 )
                {
                    KeyboardLayerClear();
                }
                // 写入
                if( KeyboardLayerWrite( u16PkgIdx, pu8RecvData+2 ) )
                {   // 写入出错
                    APP_ERROR_HANDLER( 0x5232 );
                }
                else
                {
                    g_u16PkgIdxWanted ++;
                }
            }
            else
            {
                DBGTL_LOG_DEC( "g_u16PkgIdxWanted : ", g_u16PkgIdxWanted );
            }

            // 下载完成？
            if( u16PkgIdx == 0xffff )
            {   // 完成，恢复状态
                g_u16CmdSta = 0x0000;
                // 恢复XyGzll心跳频率
                if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL )
                {
                    XyGzllStop();
                    XyGzllStart( 200, 30 );
                }
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3 // tp和mx板子才有小红点
                TrackPointStart();
#endif
            }
            else if( u16PkgIdx == 0x333f )
            {   // 重复收到改变状态命令
                XyRepSend( (uint8 *)&u16PkgIdx, sizeof(u16PkgIdx) );
            }
            else
            {   // 未完成，发送期望的包ID
                XyRepSend( (uint8 *)&g_u16PkgIdxWanted, sizeof(g_u16PkgIdxWanted) );
            }
            break;

        default:
            XyRepSend( (uint8 *)&g_u16CmdSta, sizeof(g_u16CmdSta) );
            g_u16CmdSta = 0x0000;
            break;
        }
    }

    DBGTL_LOG_FUN_RESTORE();
}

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

#if BOARDTYPE_TP3
    while( u32Len -- )
    {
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
    }
#else
    if( s_u8UartPollMode )
    {
        while( u32Len -- )
        {
            NRF_UART0->TXD = *pu8++;
            nrf_delay_ms( 1 );
        }
    }
    else
    {
        while( u32Len -- )
        {
            while( 1 )
            {
                if( NRF_SUCCESS == app_uart_put( *pu8 ) )
                {
                    break;
                }
            }

            pu8++;
        }
    }
#endif

    return 0;
}

#if DBGTL_LOG_FILE_ENABLE
#if BOARDTYPE_NONE
static void Uart_BleGapAuthKeyInput(void * p_event_data, uint16_t event_size)
{
    uint8_t au8KeyBuf[3];

    if( BleGapAuthKeyInput( *(uint8_t *)p_event_data ) )
    {
        return;
    }
    au8KeyBuf[2] = *(uint8_t *)p_event_data;
    if( CfgProc( au8KeyBuf, 1 ) );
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

void uart_evt_handler(app_uart_evt_t * p_app_uart_event)
{
    uint8 u8RecvDat;

    if( p_app_uart_event->evt_type == APP_UART_DATA_READY )
    {   // recv data
        while( app_uart_get( &u8RecvDat ) == NRF_SUCCESS )
        {   // proc data
            //DBGTL_LOG_HEX( "APP_UART_DATA_READY", &u8RecvDat, 1 );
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
            else if( u8RecvDat == 'b' )
            {
                g_pstRunstaVarl->m_u16BootKey =
                    ( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL ) ? BOOTKEY_ENBOOTGZL : BOOTKEY_ENBOOTBLE;
                APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)SystemOffRestartLedFlash ) );
            }
            else if( u8RecvDat == 'c' )
            {
                g_pstRunstaVarl->m_u16BootKey = BOOTKEY_BTCFG;
                APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)SystemOffRestartLedFlash ) );
            }
            else if( u8RecvDat == 'a' )
            {
                g_pstRunstaVarl->m_u16BootKey = BOOTKEY_CLRA;
                APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)SystemOffRestartLedFlash ) );
            }
            else if( u8RecvDat == 's' )
            {
                g_pstRunstaVarl->m_u16BootKey = BOOTKEY_CLRS;
                APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)SystemOffRestartLedFlash ) );
            }
            else if( u8RecvDat == 'r' )
            {
                g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SW;
                APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)SystemOffRestartLedFlash ) );
            }
            else if( u8RecvDat == 'd' )
            {
               APP_ERROR_CHECK( app_sched_event_put( NULL, 0, (app_sched_event_handler_t)dm_paired_data_disp ) );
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
        g_u8UartTxBusy = 0;
    }
#endif
}

/////////////////////////////////////////////////////////////////////////
#if DBGTL_LOG_FILE_ENABLE
void TestTimerTask( void )
{
    static int i = 0;
    DBGTL_LOG_DEC( "TestTimerTask", i++ );
}
#endif

#if BOARDTYPE_TP3
void BackgroundTimerTask( void )
{
static int s_iUsbPwrDnCnt = 5;

    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
    case RADIO_MODE_GZL:
        break;

    case RADIO_MODE_URT:
        if( nrf_gpio_pin_read( UART_TRX_PIN_NUMBER ) )
        {
            DBGTL_LOG_DEC( "USB", 1 );
            s_iUsbPwrDnCnt = 5;
            leds_event( LED_EVENT_CON, 0 );
        }
        else
        {
            DBGTL_LOG_DEC( "USB", 0 );
            leds_event( LED_EVENT_CON, RfPairedChk() | (g_pstRunstaVarl->m_u8CurRadioMode<<4) | g_pstRunstaVarl->m_u8CurRadioCentralNum );
            s_iUsbPwrDnCnt --;
            if( s_iUsbPwrDnCnt == 0 )
            {
                if( !(g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_SPECKEYONONLY) )
                {   // 只能特定按键唤醒选项未选，则用任意键唤醒
                    PowerOff( PWROFF_MODE_GPIO     | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY );
                }
                else
                {
                    PowerOff( PWROFF_MODE_SPECWAKE | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY );
                }
            }
        }
        break;
        
    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }
}
#endif

/**@brief Function for application main entry.
 */
int main( void )
{
    uint32_t err_code;
    uint8_t  u8RfchDelType;
    int i;

    DBGTL_LOG_FUN_ENABLE( 1 );

//////////////////////////////////// 早期初始化 //////////////////////////////////////
    // debug引脚，用于测量启动时间
    DBGPIN_INIT();
    DBGPIN_SET();

    // 将pin31配置为NOSENSE
    NRF_GPIO->PIN_CNF[SYSOFF_RESTART_PIN_NUM] = GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos;

    // 打开串口
#if BOARDTYPE_NONE
    UartOpen( UART_TX_PIN_NUMBER, UART_RX_PIN_NUMBER,
              false, UART_BAUDRATE_BAUDRATE_DEBUG, uart_evt_handler );
#else
    UartOpen( UART_TX_PIN_NUMBER, UART_RX_PIN_NUMBER,
              false, UART_BAUDRATE_BAUDRATE_Baud38400, uart_evt_handler );
#endif
#if BOARDTYPE_TP3
    nrf_gpio_cfg_input( UART_TRX_PIN_NUMBER, NRF_GPIO_PIN_PULLUP );
    NRF_UART0->PSELTXD = 255;
    NRF_UART0->PSELRXD = UART_TRX_PIN_NUMBER;
#endif

    DBGTL_LOG_HEX( "\r\n\r\nApplication start ...", &(g_pstRunstaVarl->m_u16BootKey), 2 );
#if DBGTL_LOG_FILE_ENABLE
    uint32_t u32Addr;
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

    // 检查高端ram结构体大小，用于调试，编译优化后不起作用
    if( sizeof(RUNSTA_VAR_T) != 32 )
    {
        DBGTL_LOG_DEC( "RUNSTA_VAR_T length error", sizeof(RUNSTA_VAR_T) );
        while( 1 );
    }
    if( sizeof(PRODUCT_CONFIG_T) != 1024 )
    {
        DBGTL_LOG_DEC( "PRODUCT_CONFIG_T length error", sizeof(PRODUCT_CONFIG_T) );
        while( 1 );
    }
    if( ((uint32)(&(g_pstProductCfg->m_u8NumCapPin)) % 4) != 0 )
    {
        DBGTL_LOG_DEC( "PRODUCT_CONFIG_T m_u8NumCapPin algin error", (uint32)(&(g_pstProductCfg->m_u8NumCapPin)) );
        while( 1 );
    }
    if( ((uint32)(&(g_pstRunstaVarl->m_u8RunSta0)) % 4) != 0 )
    {
        DBGTL_LOG_DEC( "PRODUCT_CONFIG_T m_u8RunSta0 algin error", (uint32)(&(g_pstRunstaVarl->m_u8RunSta0)) );
        while( 1 );
    }

    // 初始化CRC32
    Crc32TableGen();

    // 系统初始化，用于读取flash中的配置结构体
    ble_stack_init();
    APP_SCHED_INIT(SCHED_MAX_EVENT_DATA_SIZE, SCHED_QUEUE_SIZE);
    TimerTaskInit();

//////////////////////////////////// 初始化配置 //////////////////////////////////////
    CfgInit();
    // 上电重启，根据配置初始化高端变量
    if(    (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_POR)
        || (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_SPECKEY) )
    {   // 上电重启，从flash中载入默认配置
        DBGTL_LOG_STR( "Init nv ram", NULL );

#if BOARDTYPE_TP     // tp板子此时可由电源键维持供电
        // CPU pin关机，由电源按钮维持供电，防止误开机
        // 关闭总电源
        nrf_gpio_cfg_output( POWER_CONTROL_PIN );
        nrf_gpio_pin_clear ( POWER_CONTROL_PIN );
        // 延时，确认不是误开机
        nrf_delay_ms( 100 );
#endif

        // 初始化高端ram的静态变量
        g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_NumKeyEna;
        g_pstRunstaVarl->m_u8LedNumCapScr   = 0x00;
        if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_TpPwrOnPwrUp )
        {   // 默认上电打开小红点
            g_pstRunstaVarl->m_u8RunSta0 |= CFG_RUNSTA_TpPwrOn;
        }
        else
        {   // 默认上电关闭小红点
            g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_TpPwrOn;
        }
        g_pstRunstaVarl->m_u8RunSta0     &= ~CFG_RUNSTA_BTCFG;
        if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_WinkeyDisable )
        {   // 默认上电禁止win键
            g_pstRunstaVarl->m_u8RunSta0 |= CFG_RUNSTA_WinkeyDisable;
        }
        else
        {   // 默认上电使能win键
            g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_WinkeyDisable;
        }
        g_pstRunstaVarl->m_u8CfgProcSta     = CFGPROC_STA_IDLE;
        g_pstRunstaVarl->m_u8CfgProcKeyCnt  = 0;
        g_pstRunstaVarl->m_u8RfChSelKeyCnt  = 0;
        g_pstRunstaVarl->m_u8CfgFunKey      = 0x00;
        g_pstRunstaVarl->m_u8BlPwmPtr       = 0;
        g_pstRunstaVarl->m_u16BootResRtcCnt = 0;
        g_pstRunstaVarl->m_u8CurKeyCodelayer= 0;

        // 上电默认无线模式和信道
        g_pstRunstaVarl->m_u8CurRadioMode       = g_pstProductCfg->m_u8RadioMode;
        g_pstRunstaVarl->m_u8CurRadioCentralNum = g_pstProductCfg->m_u8RadioCentralNum;
        memcpy( g_pstRunstaVarl->m_au8CurGzlAddr,
                g_pstProductCfg->m_au8DongleAddrList[g_pstProductCfg->m_u8RadioCentralNum],
                GZLL_ADDR_LEN );
    }
    else
    {   // 软件重启
        DBGTL_LOG_STR( "Keep nv ram", NULL );
    }

    // 是否需要写入FLASH？
    if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_WRFLASH )
    {   // 改变配置，需要写入
        DBGTL_LOG_STR( "Write flash ...", NULL );

        // 初始化LED，三灯全亮
        leds_init();
        leds_event( LED_EVENT_PWR, 2 );     // led 全亮
        nrf_delay_ms( 1000 );

        // 开始写入
        CfgWriteFlash();

        // 重新启动
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SW;
        SystemOffRestartLedFlash();
    }

    // 打印boot版本
    DBGTL_LOG_DEC( "Boot Version           ", *(uint32 *)(FLASH_BOOT_START  + IMG_BVR_ADDR) );
    // 检查是否下载过有效的引脚配置文件
    if( !CfgChkKbPinWritten() )
    {   // 没有下载过，交替进入gzl和ble cfg
        DBGTL_LOG_DEC( "CfgChkKbPinWritten     ", 0 );
        if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_POR )
        {
#if BOARDTYPE_TP3
            DBGTL_LOG_STR( "CONFIG MODE            ", "URT" );
            g_pstRunstaVarl->m_u8RunSta0           &= ~CFG_RUNSTA_BTCFG;
            g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_URT;
            g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
            // TP3板子默认有线USB
            g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_URT;
            g_pstProductCfg->m_u8RadioCentralNum    = 0;
#else
            DBGTL_LOG_STR( "CONFIG MODE            ", "GZL" );
            g_pstRunstaVarl->m_u8RunSta0           &= ~CFG_RUNSTA_BTCFG;
            g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
            g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
            // 上电默认信道GZL 0
            g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_GZL;
            g_pstProductCfg->m_u8RadioCentralNum    = 0;
#endif
            CfgUpdateCrc();
        }
        else if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_RTC )
        {
            if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_BLE )
            {   // 进入gzl模式
                DBGTL_LOG_STR( "CONFIG MODE            ", "GZL" );
                g_pstRunstaVarl->m_u8RunSta0           &= ~CFG_RUNSTA_BTCFG;
                g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
                g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
                // 上电默认信道GZL 0
                g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_GZL;
                g_pstProductCfg->m_u8RadioCentralNum    = 0;
                CfgUpdateCrc();
            }
            else
            {   // 蓝牙配置模式
                DBGTL_LOG_STR( "CONFIG MODE            ", "BLE" );
                g_pstRunstaVarl->m_u8RunSta0           |= CFG_RUNSTA_BTCFG;
                g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_BLE;
                g_pstRunstaVarl->m_u8CurRadioCentralNum = RADIO_BTCFGCH_NUM;
                // 上电默认信道BLE 0
                g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_BLE;
                g_pstProductCfg->m_u8RadioCentralNum    = 0;
                CfgUpdateCrc();
            }
        }
    }
    else
    {   // 下载过配置，根君bootkey决定启动模式
        DBGTL_LOG_DEC( "CfgChkKbPinWritten     ", 1 );
        // 是否进入蓝牙配置模式
        switch( g_pstRunstaVarl->m_u16BootKey )
        {
        case BOOTKEY_RES_POR :      // 正常启动，清除蓝牙配置标志
        case BOOTKEY_RES_RTC :      // 如果从蓝牙配置模式而来，将信道置为0
        case BOOTKEY_RES_KEY:
        case BOOTKEY_RES_SPECKEY:
        case BOOTKEY_RES_SW:
            g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_BTCFG;
            if( g_pstRunstaVarl->m_u8CurRadioCentralNum == RADIO_BTCFGCH_NUM )
            {
                g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;
            }
            break;

        case BOOTKEY_CLRA    :      // 清除配对，保持原模式和信道
        case BOOTKEY_CLRS    :
            break;

        case BOOTKEY_BTCFG   :      // 进入蓝牙配置模式
            g_pstRunstaVarl->m_u8RunSta0           |= CFG_RUNSTA_BTCFG;
            g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_BLE;
            g_pstRunstaVarl->m_u8CurRadioCentralNum = RADIO_BTCFGCH_NUM;
            break;

        case BOOTKEY_WRFLASH :      // 不可能到此
        case BOOTKEY_ENBOOTGZL:
        case BOOTKEY_ENBOOTBLE:
        default              :
            APP_ERROR_CHECK( 0x2222 );
            break;
        }
    }

    // 调试调试！！！
#if DBGTL_LOG_FILE_ENABLE
#if 0
//    g_pstProductCfg->m_u8OptByte1          |= CFG_OPTBYTE_BlePairCode;
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_BlePairCode;
    // 算新CRC
    CfgUpdateCrc();

    g_pstRunstaVarl->m_u8CurRadioMode       = RADIO_MODE_GZL;
    g_pstRunstaVarl->m_u8CurRadioCentralNum = 0;//RADIO_BTCFGCH_NUM;
    g_pstRunstaVarl->m_u8RunSta0           |= CFG_RUNSTA_BTCFG;
    g_pstRunstaVarl->m_u8RunSta0           &= ~CFG_RUNSTA_BTCFG;
#endif
#endif

//////////////////////////////////////////////////////////////////////////
    // 打印配置
//     DBGTL_LOG_DEC( "m_u16PwrOffTicks       ", g_pstProductCfg->m_u16PwrOffTicks );
//     DBGTL_LOG_DEC( "m_u16TpPwrOffTicks     ", g_pstProductCfg->m_u16TpPwrOffTicks );
//     DBGTL_LOG_DEC( "m_u16TpBaudrate        ", g_pstProductCfg->m_u16TpBaudrate );
//     DBGTL_LOG_DEC( "m_u8RadioMode          ", g_pstProductCfg->m_u8RadioMode );
//     DBGTL_LOG_DEC( "m_u8RadioCentralNum    ", g_pstProductCfg->m_u8RadioCentralNum );
//     DBGTL_LOG_DEC( "m_i8WheelSpeed         ", g_pstProductCfg->m_i8WheelSpeed );
//     DBGTL_LOG_DEC( "m_u8TpMoveSpeed        ", g_pstProductCfg->m_u8TpMoveSpeed );
//     DBGTL_LOG_DEC( "m_u8LedNumCapScr       ", g_pstRunstaVarl->m_u8LedNumCapScr );
//     DBGTL_LOG_DEC( "m_u8BlPwmPtr           ", g_pstRunstaVarl->m_u8BlPwmPtr );
//     DBGTL_LOG_HEX( "m_u16BootKey           ", &(g_pstRunstaVarl->m_u16BootKey), sizeof(g_pstRunstaVarl->m_u16BootKey) );
//     DBGTL_LOG_DEC( "m_u8NumCapPin          ", g_pstProductCfg->m_u8NumCapPin );
//     DBGTL_LOG_DEC( "m_u8CapPin             ", g_pstProductCfg->m_u8CapPin );
    DBGTL_LOG_DEC( "m_u8CfgVer             ", g_pstProductCfg->m_u8CfgVer    );
    DBGTL_LOG_DEC( "m_u8DrvPinNum          ", g_pstProductCfg->m_u8DrvPinNum );
    DBGTL_LOG_DEC( "m_u8SenPinNum          ", g_pstProductCfg->m_u8SenPinNum );
    DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[0], GZLL_ADDR_LEN );
    DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[1], GZLL_ADDR_LEN );
    DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[2], GZLL_ADDR_LEN );
    DBGTL_LOG_HEX( "m_au8DongleAddrList    ", g_pstProductCfg->m_au8DongleAddrList[3], GZLL_ADDR_LEN );

//////////////////////////////////// 正确开机，继续初始化 //////////////////////////////////////
    // 打开电源
#if BOARDTYPE_TP
    TpPowerOn();
#endif
    // 初始化LED, 恢复背光
    leds_init();
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
#endif

    // 初始化指针设备
    PointDevInit();
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3     // tp板子需要初始化小红点
    // 初始化TP
    if(    (g_pstRunstaVarl->m_u8RunSta0   & CFG_RUNSTA_TpPwrOn)        // 小红点电源打开
        || (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_POR)           // 或上电重启
        || (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_SPECKEY) )     // 特定按键重启
    {   // 等待TP准备好，初始化TP
        leds_event( LED_EVENT_PWR, 2 );     // led 全亮
        DBGTL_LOG_STR( "TrackPointPwrOn !!!", NULL );
        nrf_delay_ms( 100 );
        TrackPointPwrOn();
        DBGTL_LOG_STR( "TrackpointInit !!!", NULL );
        nrf_delay_ms( 500 );
        TrackpointInit();
        // 没有发现小红点？
        if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT) )
        {
#if BOARDTYPE_TP    // 带USB的TP板子小红点不能关闭
            g_pstRunstaVarl->m_u8RunSta0 |= CFG_RUNSTA_TpPwrOn;
#endif
#if BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3    // 没有接小红点的MX板子不能打开
            g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_TpPwrOn;
#endif
        }

        leds_event( LED_EVENT_PWR, 0 );     // led 正常模式
        leds_event( LED_EVENT_TPDOWN, 0 );  // 小红点打开
    }

    // 是否默认关闭小红点
    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn) )
    {
        DBGTL_LOG_STR( "Trackpoint default power off !!!", NULL );

        TrackPointPwrOff();
        leds_event( LED_EVENT_TPDOWN, 1 );  // 小红点关闭
    }
#endif

    // 等待释放电源键。
    // 如果在低功耗模式下按电源键，则此处不要等待释放电源键，等键盘模块检测到电源键后关机。
    if(    (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_POR)
        || (g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_SPECKEY) )
    {
        // 等待释放电源键
        leds_event( LED_EVENT_PWR, 2 );     // led 全亮
        nrf_delay_ms( 500 );
        // 等待释放
        KeyBoardWaitAllKeyUp();
        leds_event( LED_EVENT_PWR, 0 );     // led 正常模式
    }

    // 电池初始化
    battery_init();

    // 要早于键盘初始化，MX键盘依赖于背光模块
#if BOARDTYPE_MX | BOARDTYPE_MX60
    mx_bl_init();
    mx_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
#endif

    // 在初始化radio前初始化键盘，用于检测hotkey
    KeyBoardInit();

    // 先设置为电量正常，由于fn按下时battery_check不初始化电池信息
    // 检测电池，电量低则闪灯后关机
    leds_event( LED_EVENT_BAT_LOW, 0 );
    if( battery_check() < 10 )
    {   // 电量低，闪灯后关机
        for( i=0; i<5; i++ )
        {
            leds_event( LED_EVENT_PWR, 2 );
            nrf_delay_ms( 200 );
            leds_event( LED_EVENT_PWR, 1 );
            nrf_delay_ms( 200 );
        }

        // 电量低关机只能特定键唤醒
        PowerOff( PWROFF_MODE_SPECWAKE | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY );
    }

//////////////////////////////////// 打开RF //////////////////////////////////////
    // 获取清楚配对需求，默认不清除
    u8RfchDelType = RADIO_RFCH_CLEAR_NONE;
    // 根据bootkey修改删除模式
    if     ( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_CLRA )
    {
        u8RfchDelType = RADIO_RFCH_CLEAR_ALL;
    }
    else if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_CLRS )
    {
        u8RfchDelType = RADIO_RFCH_CLEAR_CRU;
    }
    DBGTL_LOG_HEX( "u8RfchDelType          ", &u8RfchDelType, sizeof(u8RfchDelType) );

    // 初始化radio
    DBGTL_LOG_DEC( "m_u8CurRadioCentralNum ", g_pstRunstaVarl->m_u8CurRadioCentralNum );
    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        DBGTL_LOG_STR( "RADIO_MODE_BLE", NULL );
        // 初始化BLE协议栈
        BleInit( u8RfchDelType );
        // 开始BLE广播
        if( u8RfchDelType == RADIO_RFCH_CLEAR_NONE )
        {
            advertising_start( 60 );
        }
        break;

    case RADIO_MODE_GZL:
        DBGTL_LOG_HEX( "RADIO_MODE_GZL", g_pstRunstaVarl->m_au8CurGzlAddr, GZLL_ADDR_LEN );
        // 停止SoftDevice
        softdevice_handler_sd_disable();
        // 初始化Gazell
        XyGzllInit( u8RfchDelType );
        // 开始gazell
        if( u8RfchDelType == RADIO_RFCH_CLEAR_NONE )
        {
            if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_RTC )
            {   // RTC重启，只广播10秒钟
                XyGzllStart( 200, 10 );
            }
            else
            {   // 上电或IO重启，广播20秒
                XyGzllStart( 200, 20 );
            }
        }
        break;

#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        DBGTL_LOG_STR( "RADIO_MODE_URT", NULL );
        // 停止SoftDevice
        softdevice_handler_sd_disable();
        break;
#endif

    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }

//////////////////////////////////// 低功耗模式下重启，判断是否需要关机 //////////////////////////////////////
    // 要等所有模块初始化完毕后再判断是否关机，否则PowerOff时关闭未初始化的模块会出错
    // 由RTC启动到达预设自动关机时间，则进入深度睡眠
    if( g_pstRunstaVarl->m_u16BootKey == BOOTKEY_RES_RTC )
    {
        g_pstRunstaVarl->m_u16BootResRtcCnt ++;
//         DBGTL_LOG_DEC( "m_u16BootResRtcCnt : ", g_pstRunstaVarl->m_u16BootResRtcCnt );
        if( g_pstRunstaVarl->m_u16BootResRtcCnt > (g_pstProductCfg->m_u16PwrOffTicks)*20 )  // RTC每3秒唤醒一次
        {   // 超过自动关机时间，关闭电源。不再又RTC唤醒。
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3        // 除tp板子外，其他板子超时关机可由任意键唤醒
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
    else
    {   // 不是RTC唤醒，清除计数器
        g_pstRunstaVarl->m_u16BootResRtcCnt = 0;
    }

//////////////////////////////////// 初始化完毕，开始主循环 //////////////////////////////////////
#if DBGTL_LOG_FILE_ENABLE
//    nrf_delay_ms( 100 );    // gazell timer已经启动，不可延时过长
#endif

    // 提前扫描一次键盘用于快速发送按键，KeyBoardStart中再扫描一次，节省10ms
    KeyboardTimerHandler();

#if DBGTL_LOG_FILE_ENABLE
    TimerTaskRegister( &s_stTimerTask, TestTimerTask );
    TimerTaskStart   ( &s_stTimerTask, 1000 );
#endif
#if BOARDTYPE_TP3
    TimerTaskRegister( &s_stBackgroundTimerTask, BackgroundTimerTask );
    TimerTaskStart   ( &s_stBackgroundTimerTask, 1000 );
#endif
    // 开启各模块定时器，过早开启可能导致调度器溢出
#if DBGTL_LOG_FILE_ENABLE
    KeyBoardStart( 100 );    // 100ms扫描周期
#else
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    KeyBoardStart( 10 );    // 10ms扫描周期
#endif
#if BOARDTYPE_MX | BOARDTYPE_MX60
    KeyBoardStart( 20 );    // MX在10ms扫描周期下会出现误判，改为20ms
#endif
#endif  // DBGTL_LOG_FILE_ENABLE
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    TrackPointStart();
#endif
    battery_start();
    led_start();

#if BOARDTYPE_TP3
    if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_URT )
    {
        XyUartCtSendRep( "\x21", 1 );   // pwr led on
    }
#endif

    // Enter main loop.
    DBGTL_LOG_STR( "======== Enter main loop ========", NULL );
    for (;;)
    {
        app_sched_execute();

        switch( g_pstRunstaVarl->m_u8CurRadioMode )
        {
        case RADIO_MODE_BLE:
            err_code = sd_app_evt_wait();
            APP_ERROR_CHECK(err_code);
            break;
        case RADIO_MODE_GZL:
#if BOARDTYPE_TP3
        case RADIO_MODE_URT:
#endif
            __WFI();
            break;
        default:
            APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
            break;
        }
    }
}

void SystemOff( void )
{
    softdevice_handler_sd_disable();
    while( 1 )
    {
        NRF_POWER->SYSTEMOFF = (POWER_SYSTEMOFF_SYSTEMOFF_Enter << POWER_SYSTEMOFF_SYSTEMOFF_Pos);
    }
}

void SystemOffRestartLedFlash( void )
{
    // 关闭各模块
    TimerTaskDeinit();
#if BOARDTYPE_MX | BOARDTYPE_MX60
    mx_bl_deinit();
#endif

    // 闪烁led
    leds_all_set( 1 );
    nrf_delay_ms( 300 );
    // 等待全部按键抬起
    KeyBoardWaitAllKeyUp();
    leds_all_set( 0 );
    nrf_delay_ms( 100 );

    // 待闪烁led后关闭gazell，用于发送fifo中的数据
    if( g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL )
    {
        XyGzllDeinit();
    }
    // 重启
    SystemOffRestart();
}

void SystemOffRestart( void )
{
    // pin31，设置为高电平触发，目的是休眠后立即触发唤醒CPU重启
    nrf_gpio_cfg_sense_input( SYSOFF_RESTART_PIN_NUM,
                              NRF_GPIO_PIN_PULLUP,
                              NRF_GPIO_PIN_SENSE_HIGH);
    SystemOff();
}

uint8 RfPairedChk( void )
{
    uint8 u8Ret = 0;

    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        u8Ret = BleChkPaired();
        break;
    case RADIO_MODE_GZL:
        u8Ret = XyGzllChkPaired();
        break;
#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        u8Ret = 1;
        break;
#endif
    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }

    return u8Ret;
}

uint8 GetBoardTypeCode( void )
{
    return *(uint8 *)(FLASH_BOOT_START + IMG_BDT_ADDR);
}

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

void SWI0_IRQHandler( void )
{
    DBGTL_LOG_STR( "SWI0_IRQHandler", NULL );
}

void HardFault_CHandler( uint32_t *pu32Stack )
{
    // 禁止所有中断
     __disable_irq();

    // On assert, the system can only recover on reset.
#if BOARDTYPE_NONE | BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602
    s_u8UartPollMode = 1;
#endif

    nrf_gpio_cfg_output(UART_TX_PIN_NUMBER);
    NRF_UART0->PSELTXD       = UART_TX_PIN_NUMBER;
#if BOARDTYPE_NONE
    NRF_UART0->BAUDRATE      = UART_BAUDRATE_BAUDRATE_DEBUG << UART_BAUDRATE_BAUDRATE_Pos;
#else
    NRF_UART0->BAUDRATE      = UART_BAUDRATE_BAUDRATE_Baud14400 << UART_BAUDRATE_BAUDRATE_Pos;
#endif
    NRF_UART0->CONFIG        = (UART_CONFIG_PARITY_Excluded << UART_CONFIG_PARITY_Pos);
    NRF_UART0->ENABLE        = (UART_ENABLE_ENABLE_Enabled << UART_ENABLE_ENABLE_Pos);
    NRF_UART0->EVENTS_RXDRDY = 0;
    NRF_UART0->EVENTS_TXDRDY = 0;
    NRF_UART0->CONFIG       &= ~(UART_CONFIG_HWFC_Enabled << UART_CONFIG_HWFC_Pos);
    NRF_UART0->PSELRTS       = UART_PIN_DISCONNECTED;
    NRF_UART0->PSELCTS       = UART_PIN_DISCONNECTED;
    NRF_UART0->TASKS_STARTTX = 1;
    NRF_UART0->TASKS_STARTRX = 1;

    DBGTL_LOG_HEX( "stack : ", &pu32Stack,  4 );

    DBGTL_LOG_HEX( "R0    : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "R1    : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "R2    : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "R3    : ", pu32Stack++, 4 );

    DBGTL_LOG_HEX( "R12   : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "LR    : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "PC    : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "PSR   : ", pu32Stack++, 4 );

    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );

    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );
    DBGTL_LOG_HEX( "stack : ", pu32Stack++, 4 );

    while( 1 );
}

//////////////////////////////////////////////////////////////////////////
#if BOARDTYPE_TP3
void uart_send_pkg( uint8 *pu8Src, uint8 U8RepID, uint32 u32Len )
{
//    DBGTL_LOG_HEX( "uart_send_pkg", pu8Src, 8 );

    // 通讯线切换到发送引脚
    NRF_UART0->PSELRXD = 255;
    NRF_UART0->PSELTXD = UART_TRX_PIN_NUMBER;

    g_u8UartTxBusy = 1;

    // 0x55 RepID data
    app_uart_put( 0x55 );   // header
    app_uart_put( U8RepID );
    while( u32Len -- )
    {
        app_uart_put( *pu8Src++ );
    }
    // 等待发送完成
    while( g_u8UartTxBusy )
    {
    }

    // 通讯线切换到接收引脚
    NRF_UART0->PSELTXD = 255;
    NRF_UART0->PSELRXD = UART_TRX_PIN_NUMBER;
}
#endif

#if BOARDTYPE_TP3
int  XyUartKbSendRep( uint8_t *pu8Rep )
{
    uint8_t au8SendBuf[18];

    memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );
    memcpy( au8SendBuf, pu8Rep, INPUT_REPORT_KB_MAX_LEN );

    uart_send_pkg( au8SendBuf, 0x01, 18 );
    return 0;
}

int  XyUartTpSendRep( uint8_t *pu8Rep )
{
    uint8_t au8SendBuf[18];

    memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );
    memcpy( au8SendBuf, pu8Rep, INPUT_REPORT_MS_MAX_LEN );

    uart_send_pkg( au8SendBuf, 0x02, 18 );
    return 0;
}

int  XyUartMmSendRep( uint8_t *pu8Rep )
{
    uint8_t au8SendBuf[18];

    memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );
    memcpy( au8SendBuf, pu8Rep, INPUT_REPORT_MM_MAX_LEN );

    uart_send_pkg( au8SendBuf, 0x03, 18 );
    return 0;
}

int  XyUartXySendRep( uint8_t *pu8Rep, uint32 u32RepLen )
{
    uint8_t au8SendBuf[18];

    memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );
    memcpy( au8SendBuf, pu8Rep, u32RepLen );

    uart_send_pkg( au8SendBuf, 0x04, 18 );
    return 0;
}

int  XyUartCtSendRep( uint8_t *pu8Rep, uint32 u32RepLen )
{
    uint8_t au8SendBuf[18];

    memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );
    memcpy( au8SendBuf, pu8Rep, u32RepLen );

    uart_send_pkg( au8SendBuf, 0x05, 18 );
    return 0;
}
#endif
