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

// chip
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_nvmc.h"

// app
#include "app_uart.h"

#include "main.h"   // from app

//////////////////////////////////////////////////////////////////////////

void LedSetNumCap( bool bSta );

//////////////////////////////////////////////////////////////////////////

       RUNSTA_VAR_T                    *g_pstRunstaVarl = (RUNSTA_VAR_T     *)(0x20004000 - sizeof(PRODUCT_CONFIG_T) - sizeof(RUNSTA_VAR_T));

extern uint32_t                         BOOT_IMAGE_START;
extern uint32_t                         BOOT_IMAGE_END;

//////////////////////////////////////////////////////////////////////////
static void SysOffRestart( void )
{
    // 重新启动，进入boot
    LedSetNumCap( false );

    // 升级flash app重启后进入boot
    g_pstRunstaVarl->m_u16BootKey = BOOTKEY_ENBOOTGZL;

    // SYSOFF重启
    nrf_gpio_cfg_sense_input( SYSOFF_RESTART_PIN_NUM,
                              NRF_GPIO_PIN_PULLUP,
                              NRF_GPIO_PIN_SENSE_HIGH);
    NRF_POWER->SYSTEMOFF = (POWER_SYSTEMOFF_SYSTEMOFF_Enter << POWER_SYSTEMOFF_SYSTEMOFF_Pos);
}

#if BOARDTYPE_TP     // tp板子需要控制mos管导通上电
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

//////////////////////////////////////////////////////////////////////////
#if 0   // 表在flash，节省ram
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

void UartOpen( uint8 u8TxPin, uint8 u8RxPin, bool bParity, uint32 u32Baudrate, void *pvUartEvtHandler )
{
    app_uart_comm_params_t params;
    uint32_t err_code;

    params.baud_rate = u32Baudrate;
    params.rx_pin_no = u8RxPin;
    params.tx_pin_no = u8TxPin;
    params.use_parity = bParity;
    params.flow_control = APP_UART_FLOW_CONTROL_DISABLED;

    APP_UART_FIFO_INIT( &params, 16, 512, (app_uart_event_handler_t)pvUartEvtHandler, APP_IRQ_PRIORITY_LOW, err_code );
    err_code = err_code;
}

void uart_evt_handler(app_uart_evt_t * p_app_uart_event)
{
}

/**@brief Function for application main entry.
 */
int main(void)
{
    int i;
    uint32_t u32ImgCrc;
    uint32_t u32ImgLen;
    uint32_t u32ImgCrcCal;
    uint32_t u32BootImgAddr;

    DBGTL_LOG_FUN_ENABLE( 1 );

#if BOARDTYPE_NONE
    UartOpen( UART_TX_PIN_NUMBER, UART_RX_PIN_NUMBER,
              false, UART_BAUDRATE_BAUDRATE_DEBUG,     uart_evt_handler );
#else
    UartOpen( UART_TX_PIN_NUMBER, UART_RX_PIN_NUMBER,
              false, UART_BAUDRATE_BAUDRATE_Baud14400, uart_evt_handler );
#endif
    DBGTL_LOG_STR( "\r\n\r\nApplication start ...", NULL );

    // 初始化LED，点亮num
    LedInit();
    LedSetNumCap( true );

#ifdef BOARDTYPE_TP     // tp板子需要控制mos管导通上电
    TpPowerOn();
    PwrKeyWaitRelease();
#endif

    Crc32TableGen();

    // 检查boot CRC
    // 获取长度和预制crc
    u32BootImgAddr = ((uint32_t)&BOOT_IMAGE_START);
    memcpy( &u32ImgCrc,  (uint8 *)(u32BootImgAddr+IMG_CRC_ADDR), 4 );
    DBGTL_LOG_HEX( "u32ImgCrc  : ", &u32ImgCrc,  sizeof(u32ImgCrc) );
    memcpy( &u32ImgLen,  (uint8 *)(u32BootImgAddr+IMG_LEN_ADDR), 4 );
    DBGTL_LOG_HEX( "u32ImgLen  : ", &u32ImgLen, sizeof(u32ImgLen) );
    // 计算实际crc
    u32ImgCrcCal = Crc32( 0xffffffff,       (uint8 *)(u32BootImgAddr),                IMG_CRC_ADDR                     );
    u32ImgCrcCal = Crc32( u32ImgCrcCal, (uint8 *)(u32BootImgAddr+IMG_LEN_ADDR+4), u32ImgLen - (IMG_LEN_ADDR+4) );
    u32ImgCrcCal ^= 0xffffffff;
    DBGTL_LOG_HEX( "u32ImgCrcCal : ", &u32ImgCrcCal, sizeof(u32ImgCrcCal) );
    // 比较两个crc是否相等
    if( u32ImgCrcCal != u32ImgCrc )
    {   // boot image 损坏，停止升级，快闪后重启至boot
        DBGTL_LOG_STR( "Boot image damaged !!!", NULL );
        for( i=0; i<50; i++ )
        {
            LedInvNumCap();
            nrf_delay_ms( 100 );
        }

        SysOffRestart();
    }

    // 检查是否升级过
    if( !memcmp( (uint8 *)&BOOT_IMAGE_START, (uint8 *)FLASH_BOOT_START, u32ImgLen ) )
    {   // 已经升级过，启至boot
        DBGTL_LOG_STR( "Boot image already update !!!", NULL );

        nrf_delay_ms( 100 );
        SysOffRestart();
    }

    // 升级boot
    DBGTL_LOG_STR( "Boot image updating ...", NULL );
    LedSetNumCap( true );  // 升级时打开num灯
    nrf_delay_ms( 3000 );
    for( i=0; i<31; i++ )
    {
        nrf_nvmc_page_erase( FLASH_BOOT_START + i*1024 );
    }
    nrf_nvmc_write_words( FLASH_BOOT_START, &BOOT_IMAGE_START, u32ImgLen/4 );

    // 升级完毕，关机
    DBGTL_LOG_STR( "Boot image update done .", NULL );
    // 正确升级，num灭1秒后重启至boot
    LedSetNumCap( false );
    nrf_delay_ms( 1000 );
    for (;;)
    {
        SysOffRestart();
    }
}

int dbgtl_uart_write( void *pvBuf, uint32 u32Len )
{
    uint8 *pu8 = pvBuf;

     while( u32Len -- )
    {
        app_uart_put( *pu8++ );
    }

    return 0;
}

void HardFault_Handler( void )
{
    while( 1 )
    {
        NRF_UART0->TXD = 0x55;
        nrf_delay_ms( 100 );
        LedInvNumCap();
    }
}
