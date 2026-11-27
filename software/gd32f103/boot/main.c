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

#include <stdbool.h>

#include "include/wttc_types.h"

#include "main.h"
#include "usb_device.h"
#include "gpio.h"
#include "app_util.h"
#include "app_scheduler.h"
#include "des.h"

void SystemClock_Config(void);
void __MSR_MSP( uint32_t TopOfMainStack );

//////////////////////////////////////////////////////////////////////////
int  XyGzllXySendRep( uint8_t *pu8Rep, uint32 u32RepLen );

//////////////////////////////////////////////////////////////////////////

#define BOOT_RESTART_CNT                0x80000         // 大约30s

uint32_t                                g_u32PwrDnTimerCnt = BOOT_RESTART_CNT;

PRODUCT_CONFIG_T                       *g_pstProductCfg = (PRODUCT_CONFIG_T *)(0x20000000  + (20*1024) - sizeof(PRODUCT_CONFIG_T));
RUNSTA_VAR_T                           *g_pstRunstaVarl = (RUNSTA_VAR_T     *)(0x20000000  + (20*1024) - sizeof(PRODUCT_CONFIG_T) - sizeof(RUNSTA_VAR_T));

bool                                    g_bPkgIdxSync = FALSE;

//////////////////////////////////////////////////////////////////////////

static bool TpFnCheck( void )
{
    gpio_cfg_input( 0x05 );   // hotkey

    if( !gpio_pin_read ( 0x05 ) )
    {
        HAL_Delay( 10 );
        if( !gpio_pin_read ( 0x05 ) )
        {
            return TRUE;
        }
    }

    return FALSE;
}

static void LedInit( void )
{
    gpio_cfg_output( 0x23 );  // LED2
    gpio_pin_clear ( 0x23 );
}

static void LedInvNumCap( void )
{
    if( gpio_pin_read( 0x23 ) )
    {
        gpio_pin_clear ( 0x23 );
    }
    else
    {
        gpio_pin_set ( 0x23 );
    }
}

void LedSetNumCap( bool bSta )
{
    if( bSta )
    {
        gpio_pin_clear ( 0x23 );
    }
    else
    {
        gpio_pin_set ( 0x23 );
    }
}

static void SysOffRestart( void )
{
    // 重新启动
    LedSetNumCap( false );
    MX_USB_DEVICE_DeInit();
    
    __disable_irq();
    HAL_NVIC_SystemReset();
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

    HAL_Delay( 10*1000 );
    SysOffRestart();
}

void app_start( uint32_t u32AppAddr )
{
    __disable_irq();
    __MSR_MSP( *(uint32_t *)u32AppAddr );   // Initialize user application's Stack Pointer
    ( (void (*)(void)) (*(uint32_t *)(u32AppAddr+4)) )();
}

//////////////////////////////////////////////////////////////////////////


void boot_flash_write_page( uint32 *pu32Src, uint32 u32Addr )
{
    int      i;
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;

    // 检查写入地址
    if(    ( u32Addr < FLASH_APP_START )
        && ( u32Addr > (FLASH_BOOT_START-FLASH_PAGE_SIZE) ) )
    {
        // 升级失败，关机
        SysOffRestart();
    }

    HAL_FLASH_Unlock();

    // 清除原数据
    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = u32Addr;
    EraseInitStruct.NbPages     = 1;
    HAL_FLASHEx_Erase( &EraseInitStruct, &SectorError );

    Single_DES( 0,                   // 解密
                "xy3dg12xy3dg12xy",  // 秘钥
                FLASH_PAGE_SIZE,     // 长度
                (uint8 *)pu32Src,    // 密文
                (uint8 *)pu32Src );  // 明文

    // 写入新数据
    for( i=0; i<1024/4; i++ )
    {
        HAL_FLASH_Program( FLASH_TYPEPROGRAM_WORD, u32Addr+i*4, *((uint32_t *)pu32Src+i) );
    }

    HAL_FLASH_Lock();
}

static void boot_flash_erease_userdata( void )
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;

    HAL_FLASH_Unlock();

    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = FLASH_DATA_SYSCFG;
    EraseInitStruct.NbPages     = 3;
    HAL_FLASHEx_Erase( &EraseInitStruct, &SectorError );
    
    HAL_FLASH_Lock();
}

void radio_recv_pack(void * p_event_data, uint16_t event_size)
{
    uint8  *pu8RecvData = p_event_data;
    uint16 u16PkgIdx;
    uint32 u32BinAddr;
static uint32 s_au32PageBuf[FLASH_PAGE_SIZE/4];
static uint16 g_u16PkgIdxWanted = 0;

     // 判断包类型
    if( event_size == 1 )
    {   // 键盘LED控制
    }
    else if(    ((event_size == 19) && (*pu8RecvData == 0x02))  // 来自gzl
             || ( event_size == 18 ) )                          // 来自ble
    {   // 自定义report，长度和report ID都符合
        // 来自gzl需跳过report ID
        if( event_size == 19 )
        {   // skip ID
            pu8RecvData++;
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
                break;

            case 0x8000:    // 升级结束标志
                LedSetNumCap( true );

                // 清除用户信息
                boot_flash_erease_userdata();

                // 升级完毕，关机

                // 等待打印信息
                for( u16PkgIdx=0; u16PkgIdx<1000; u16PkgIdx++ )
                {
                    app_sched_execute();
                    HAL_Delay( 1 );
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
            XyGzllXySendRep( "\x11\x22\x33\x44\x55\x66\x77\x88\x99\xaa\xbb\xcc\xdd\xee\xff", 16 );
        }
        else
        {
            g_bPkgIdxSync = FALSE;

            // u16PkgIdx不符，丢弃

            // 发送期望的id
            XyGzllXySendRep( (uint8 *)&g_u16PkgIdxWanted, sizeof(g_u16PkgIdxWanted) );
        }
    }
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
int main(void)
{
    int i;
    uint32_t u32CalCrcCal;
    uint32_t u32ImgLen;
    uint32_t u32ImgCrc;
    uint8_t  u8BootBoardtype = 0;
    uint8_t  u8AppBoardtype  = 0;

//////////////////////////////////// 早期初始化 //////////////////////////////////////
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    __enable_irq();

    // 生成CRC32表
    Crc32TableGen();

    // 计算高端ram中的crc
    u32CalCrcCal = Crc32( 0xffffffff, (uint8_t *)g_pstProductCfg, CFGCRC_LENGTH );
    u32CalCrcCal ^= 0xffffffff;
    if( u32CalCrcCal != g_pstProductCfg->m_u32CfgCrc )
    {   // 上电重启或高端ram中的内容无效，重置配置。不要计算CRC，让应用程序知道配置结构体无效
        memset( g_pstProductCfg, 0x00, sizeof(PRODUCT_CONFIG_T) );
        // 广播地址，GAZELL模式信道0
        memset( g_pstProductCfg->m_au8DongleAddrList, 0xff, sizeof(g_pstProductCfg->m_au8DongleAddrList) );
        // 更新CRC
        CfgUpdateCrc();

        memset( g_pstRunstaVarl->m_au8CurGzlAddr, 0xff, GZLL_ADDR_LEN );
        // 通知app是por启动
        g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_POR;
    }

    // 是否进入boot模式？
    if( !TpFnCheck() )
    {   // Fn键没有按下
        // 检查bootkey
        if( g_pstRunstaVarl->m_u16BootKey != BOOTKEY_ENBOOT )
        {   // bootkey不需进入boot，检查板子类型
            u8BootBoardtype = *(uint8 *)(FLASH_BOOT_START + IMG_BDT_ADDR);
            u8AppBoardtype  = *(uint8 *)(FLASH_APP_START  + IMG_BDT_ADDR);
            // 判断板子类型，app与boot相同或任意一个为0（调试模式）
            if( (u8BootBoardtype==u8AppBoardtype) || (u8BootBoardtype==0x00000000) || (u8AppBoardtype==0x00000000) )
            {   // 板子类型相同或为调试固件
                // 判断app类型
                if     ( *(uint32 *)(FLASH_APP_START  + IMG_IMT_ADDR) == IMG_TYPE_APP )
                {   // 是app，加快速度直接启动
                    app_start( FLASH_APP_START );
                }
                else if( *(uint32 *)(FLASH_APP_START  + IMG_IMT_ADDR) == IMG_TYPE_BOOTUPDATE )
                {   // 是boot升级程序，检查完整性
                    // 获取CRC和长度
                    memcpy( &u32ImgCrc,  (uint8 *)(FLASH_APP_START+IMG_CRC_ADDR),  4 );
                    memcpy( &u32ImgLen, (uint8 *)(FLASH_APP_START+IMG_CRC_ADDR+4), 4 );
                    // 检查长度，长度有错则进入boot
                    if( (u32ImgLen>0) && (u32ImgLen<=FLASH_APP_LEN_MAX) )
                    {
                        // 计算app image的crc
                        u32CalCrcCal  = Crc32( 0xffffffff,   (uint8 *)(FLASH_APP_START),                IMG_CRC_ADDR                 );
                        u32CalCrcCal  = Crc32( u32CalCrcCal, (uint8 *)(FLASH_APP_START+IMG_LEN_ADDR+4), u32ImgLen - (IMG_LEN_ADDR+4) );
                        u32CalCrcCal ^= 0xffffffff;

                        // 是否损坏？
                        if( u32CalCrcCal == u32ImgCrc )
                        {   // image CRC正确，启动应用程序
                            app_start( FLASH_APP_START );
                        }
                        else
                        {   // 升级app损坏，三长两短。进入boot。
                            LedInit();
                            LedSetNumCap( true );

                            for( i=0; i<20; i++ )
                            {
                                LedSetNumCap( true );
                                HAL_Delay( 1000 );
                                LedInvNumCap();
                                HAL_Delay( 1000 );
                                LedInvNumCap();
                                HAL_Delay( 1000 );

                                LedInvNumCap();
                                HAL_Delay( 100 );
                                LedInvNumCap();
                                HAL_Delay( 100 );

                                LedSetNumCap( false );
                                HAL_Delay( 3000 );
                            }
                        }
                    }
                }
                else
                {
                }
            }
        }
    }

    // 打开USB
    MX_USB_DEVICE_Init();

    // bootkey有效，或appimg无效，进入boot模式

    // 初始化LED，点亮num
    LedInit();
    LedSetNumCap( true );

    // 初始化调度器和定时器
    APP_SCHED_INIT(SCHED_MAX_EVENT_DATA_SIZE, SCHED_QUEUE_SIZE);
    TimerTaskInit();

    // 开始主循环
    while( 1 )
    {
        // 检测应用调度器
        app_sched_execute();

        g_u32PwrDnTimerCnt --;
        if( (g_u32PwrDnTimerCnt%200000) == 0 )
        {
            LedInvNumCap();
        }
    }
}
/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL6;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
* @brief  This function is executed in case of error occurrence.
* @retval None
*/
void Error_Handler(void)
{
    /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    
    /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
* @brief  Reports the name of the source file and the source line number
*         where the assert_param error has occurred.
* @param  file: pointer to the source file name
* @param  line: assert_param error line source number
* @retval None
*/
void assert_failed(char *file, uint32_t line)
{ 
    /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
