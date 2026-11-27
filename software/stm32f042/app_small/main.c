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


/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : main.c
* @brief          : Main program body
******************************************************************************
* @attention
*
* <h2><center>&copy; Copyright (c) 2019 STMicroelectronics.
* All rights reserved.</center></h2>
*
* This software component is licensed by ST under Ultimate Liberty license
* SLA0044, the "License"; You may not use this file except in compliance with
* the License. You may obtain a copy of the License at:
*                             www.st.com/SLA0044
*
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>

#include "include/wttc_types.h"

#include "main.h"
#include "usb_device.h"
#include "gpio.h"
#include "app_util.h"
#include "app_scheduler.h"

//////////////////////////////////////////////////////////////////////////
       PRODUCT_CONFIG_T                *g_pstProductCfg = (PRODUCT_CONFIG_T *)(0x20001800 - sizeof(PRODUCT_CONFIG_T));
       RUNSTA_VAR_T                    *g_pstRunstaVarl = (RUNSTA_VAR_T     *)(0x20001800 - sizeof(PRODUCT_CONFIG_T) - sizeof(RUNSTA_VAR_T));


/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* USER CODE BEGIN PFP */
void DisableDFUBoot( void )
{
    FLASH_OBProgramInitTypeDef obData;

    HAL_FLASHEx_OBGetConfig(&obData);
    if(      obData.USERConfig & OB_BOOT_SEL_SET        // sel   == 1
        || ((obData.USERConfig & OB_BOOT0_SET) == 0) )  // boot0 == 0
    {
        // sel=0, boot0=1, boot1=1. Main Flash memory
        obData.USERConfig &= ~OB_BOOT_SEL_SET;
        obData.USERConfig |= (OB_BOOT1_SET | OB_BOOT0_SET);

        HAL_FLASH_Unlock();
        HAL_FLASH_OB_Unlock();

        HAL_FLASHEx_OBErase();
        HAL_FLASHEx_OBProgram( &obData );

        HAL_FLASH_Lock();
        HAL_FLASH_OB_Lock();
    }
}

void EnableDFUBoot( void )
{
    FLASH_OBProgramInitTypeDef obData;

    HAL_FLASHEx_OBGetConfig(&obData);
    // sel=0, boot0=0, boot1=1. System memory
    obData.USERConfig &= ~(OB_BOOT_SEL_SET | OB_BOOT0_SET);
    obData.USERConfig |= OB_BOOT1_SET;

    HAL_FLASH_Unlock();
    HAL_FLASH_OB_Unlock();

    HAL_FLASHEx_OBErase();
    HAL_FLASHEx_OBProgram( &obData );

    HAL_FLASH_Lock();
    HAL_FLASH_OB_Lock();
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void DoRfCmd( uint8 *pu8CmdPara )
{
    uint8  u8BatPercent;
    uint32 u32BatVol;
    int    i;

    switch( pu8CmdPara[0] )
    {
    case 0x44:  // 开始发送扫描码
        XyGzllXySendRep( pu8CmdPara, 1 );
        KeyBoardSendScanKeyCodeStart();
        KeyBoardStop();
        KeyBoardStart( 300 );      // 键盘慢速扫描，防止发送频率过高
        break;

    case 0x45:  // 停止发送扫描码
        XyGzllXySendRep( pu8CmdPara, 1 );
        KeyBoardSendScanKeyCodeStop();
        KeyBoardStop();
        KeyBoardStart( 10 );        // 恢复正常扫描
        break;

    case 0x60:  // IO全部为输入，参数为上下拉配置
        XyGzllXySendRep( pu8CmdPara, 1 );
        for( i=0; i<31; i++ )
        {
            //nrf_gpio_cfg_input( i, (nrf_gpio_pin_pull_t)pu8CmdPara[1] );
        }
        break;
    case 0x61:  // 设置IO方向
        XyGzllXySendRep( pu8CmdPara, 1 );
        //NRF_GPIO->DIR = MAKE_U32_LITENDIAN( &pu8CmdPara[1] );
        break;
    case 0x62:  // 设置IO输出
        XyGzllXySendRep( pu8CmdPara, 1 );
        //NRF_GPIO->OUT = MAKE_U32_LITENDIAN( &pu8CmdPara[1] );
        break;
    case 0x63:  // 读取IO电平
        //XyGzllXySendRep( (uint8 *)&(NRF_GPIO->IN), sizeof(NRF_GPIO->IN) );
        break;

    case 0x66:  // 调整pwm
        XyGzllXySendRep( pu8CmdPara, 1 );
        led_bl_set( pu8CmdPara[1] );
        break;

    case 0x67:  // IO置高
        XyGzllXySendRep( pu8CmdPara, 1 );
        if( pu8CmdPara[1] < 31 )
        {
//             nrf_gpio_cfg_output( pu8CmdPara[1] );
//             nrf_gpio_pin_set   ( pu8CmdPara[1] );
        }
        break;

    case 0x68:  // IO置低
        XyGzllXySendRep( pu8CmdPara, 1 );
        if( pu8CmdPara[1] < 31 )
        {
//             nrf_gpio_cfg_output( pu8CmdPara[1] );
//             nrf_gpio_pin_clear ( pu8CmdPara[1] );
        }
        break;

    case 0x69:  // 读取电池电量
        u8BatPercent = 100;
        XyGzllXySendRep( &u8BatPercent, sizeof(u8BatPercent) );
        break;

    case 0x6a:  // 读取电池电压
        u32BatVol = 3300;
        XyGzllXySendRep( (uint8 *)&u32BatVol, sizeof(u32BatVol) );
        break;

    case 0x6b:  // 读取版本号
        XyGzllXySendRep( __DATE__, strlen(__DATE__) + 1 );
        break;

    case 0xcc:  // 重启到boot
        XyGzllXySendRep( pu8CmdPara, 1 );
        EnableDFUBoot();
        break;
    }
}


void radio_recv_pack(void * p_event_data, uint16_t event_size)
{
    uint8  *pu8RecvData = p_event_data;
    uint16 u16PkgIdx;
static uint16   g_u16CmdSta       = 0x0000;   // 命令状态
static uint16   g_u16PkgIdxWanted = 0;

    // xygzl协议bug，键盘led状态不带report ID，而xy report则带ID，需分别处理有效数据位置
    // ble协议均不带report ID

    // 判断包类型
    if( event_size == 1 )
    {   // 键盘LED控制
        KeyBoardCharWrite( *pu8RecvData );
    }
    else if(    ((event_size == 19) && (*pu8RecvData == 0x02))  // 来自gzl
             || ( event_size == 18 ) )                          // 来自ble
    {   // 自定义report，长度和report ID都符合
        // 来自gzl需跳过report ID
        if( event_size == 19 )
        {   // skip ID
            pu8RecvData++;
        }

        switch( g_u16CmdSta )
        {
        case 0x0000:  // 空闲，主机没有发送命令
            switch( pu8RecvData[0] )
            {
            case 0x3e:  // 直接执行
                DoRfCmd( pu8RecvData+1 );
                break;

            case 0x3f:  // 改变状态
                g_u16CmdSta = MAKE_U16_LITENDIAN( pu8RecvData );
                g_u16PkgIdxWanted = 0;
                XyGzllXySendRep( (uint8 *)&g_u16CmdSta, sizeof(g_u16CmdSta) );
                TrackPointStop();
                KeyBoardStop();
                break;

            default:    // 无效命令类
                break;
            }
            break;

        case 0x113f:  // 接收配置
            u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
            // 是否是期望的u16PkgIdx
            if( g_u16PkgIdxWanted == u16PkgIdx )
            {
                // 是否接收完毕
                if( (u16PkgIdx*16) == sizeof(PRODUCT_CONFIG_T) )
                {   // 接收完毕
                    APP_ERROR_CHECK( app_sched_event_put( NULL, 0, CfgWrite ) );
                    // 恢复命令状态
                    g_u16CmdSta = 0x0000;
                    TrackPointStart();
                    KeyBoardStart( 10 );        // 恢复正常扫描
                }
                else if( (u16PkgIdx*16) < sizeof(PRODUCT_CONFIG_T) )
                {   // 未接收完毕
                    memcpy( (uint8 *)g_pstProductCfg + u16PkgIdx*16, pu8RecvData+2, 16 );
                    // 下一包
                    g_u16PkgIdxWanted ++;
                }
                else
                {   // 出错
                    // 恢复命令状态
                    g_u16CmdSta = 0x0000;
                    TrackPointStart();
                    KeyBoardStart( 10 );        // 恢复正常扫描
                }
            }

            if( u16PkgIdx == 0x113f )
            {   // 重复收到改变状态命令
                XyGzllXySendRep( (uint8 *)&u16PkgIdx, sizeof(u16PkgIdx) );
            }
            else
            {   // 返回期望的包ID
                XyGzllXySendRep( (uint8 *)&g_u16PkgIdxWanted, sizeof(g_u16PkgIdxWanted) );
            }
            break;

        case 0x223f:  // 发送配置
            u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
            // 判断包地址合法性
            if( (u16PkgIdx*8) <= (sizeof(PRODUCT_CONFIG_T)-8) )
            {
                // u16PkgIdx指定读取位置，每次读取8字节
                memcpy( pu8RecvData+2, (uint8 *)g_pstProductCfg + u16PkgIdx*8, 8 );
                // 发送2字节u16PkgIdx，8字节数据
                XyGzllXySendRep( pu8RecvData, 2+8 );
            }
            else if( u16PkgIdx == 0x223f )
            {   // 重复收到改变状态命令
                XyGzllXySendRep( (uint8 *)&u16PkgIdx, sizeof(u16PkgIdx) );
            }
            else
            {   // 不合法或读取完毕
                // 恢复命令状态
                g_u16CmdSta = 0x0000;
                TrackPointStart();
                KeyBoardStart( 10 );        // 恢复正常扫描
            }
            break;

        case 0x333f:  // 接收按键层数据
            u16PkgIdx  = MAKE_U16_LITENDIAN( pu8RecvData );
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
            }

            // 下载完成？
            if( u16PkgIdx == 0xffff )
            {   // 完成，恢复状态
                g_u16CmdSta = 0x0000;
                TrackPointStart();
                KeyBoardStart( 10 );        // 恢复正常扫描
            }
            else if( u16PkgIdx == 0x333f )
            {   // 重复收到改变状态命令
                XyGzllXySendRep( (uint8 *)&u16PkgIdx, sizeof(u16PkgIdx) );
            }
            else
            {   // 未完成，发送期望的包ID
                XyGzllXySendRep( (uint8 *)&g_u16PkgIdxWanted, sizeof(g_u16PkgIdxWanted) );
            }
            break;

        default:
            XyGzllXySendRep( (uint8 *)&g_u16CmdSta, sizeof(g_u16CmdSta) );
            g_u16CmdSta = 0x0000;
            break;
        }
    }
}

/* USER CODE END 0 */

/**
* @brief  The application entry point.
* @retval int
*/
int main(void)
{
//////////////////////////////////// 早期初始化 //////////////////////////////////////
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    DisableDFUBoot();

    // 打开串口


    // 检查高端ram结构体大小，用于调试，编译优化后不起作用
    if( sizeof(RUNSTA_VAR_T) != 32 )
    {
        while( 1 );
    }
    if( sizeof(PRODUCT_CONFIG_T) != 1024 )
    {
        while( 1 );
    }
    if( ((uint32)(&(g_pstProductCfg->m_u8NumCapPin)) % 4) != 0 )
    {
        while( 1 );
    }
    if( ((uint32)(&(g_pstRunstaVarl->m_u8RunSta0)) % 4) != 0 )
    {
        while( 1 );
    }

    // 初始化CRC32
    Crc32TableGen();

    // 系统初始化，用于读取flash中的配置结构体
    APP_SCHED_INIT(SCHED_MAX_EVENT_DATA_SIZE, SCHED_QUEUE_SIZE);
    TimerTaskInit();

//////////////////////////////////// 初始化配置 //////////////////////////////////////
    CfgInit();
    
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
    if( g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_WinkeyDisable )
    {   // 默认上电禁止win键
        g_pstRunstaVarl->m_u8RunSta0 |= CFG_RUNSTA_WinkeyDisable;
    }
    else
    {   // 默认上电使能win键
        g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_WinkeyDisable;
    }
    g_pstRunstaVarl->m_u8BlPwmPtr       = 0;
    g_pstRunstaVarl->m_u8CurKeyCodelayer= 0;

    // 打印boot版本

//////////////////////////////////// 正确开机，继续初始化 //////////////////////////////////////

    // 初始化LED, 恢复背光
    leds_init();
    led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );

    // 初始化指针设备
    PointDevInit();
    // 初始化TP
    if(    (g_pstRunstaVarl->m_u8RunSta0   & CFG_RUNSTA_TpPwrOn) )       // 小红点电源打开
    {   // 等待TP准备好，初始化TP
        leds_event( LED_EVENT_PWR, 2 );     // led 全亮
        HAL_Delay( 100 );
        TrackPointPwrOn();
        HAL_Delay( 500 );
        TrackpointInit();
        // 没有发现小红点？
        if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT) )
        {
            g_pstRunstaVarl->m_u8RunSta0 &= ~CFG_RUNSTA_TpPwrOn;
        }

        leds_event( LED_EVENT_PWR, 0 );     // led 正常模式
        leds_event( LED_EVENT_TPDOWN, 0 );  // 小红点打开
    }

    // 是否默认关闭小红点
    if( !(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn) )
    {
        TrackPointPwrOff();
        leds_event( LED_EVENT_TPDOWN, 1 );  // 小红点关闭
    }

    // 在初始化radio前初始化键盘，用于检测hotkey
    KeyBoardInit();

//////////////////////////////////// 初始化完毕，开始主循环 //////////////////////////////////////
    // 开启各模块定时器，过早开启可能导致调度器溢出
    KeyBoardStart( 10 );    // 10ms扫描周期
    TrackPointStart();

    // Enter main loop.

    // 打开USB
    MX_USB_DEVICE_Init();
    while (1)
    {
        app_sched_execute();
    }
    /* USER CODE END 3 */
}

uint8 GetBoardTypeCode( void )
{
    return 10;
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

void sw_delay_us( uint32 us )
{
    volatile uint32 i;

    for( i=0; i<6*us; i++ );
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
    RCC_CRSInitTypeDef RCC_CRSInitStruct = {0};
    
    /** Initializes the CPU, AHB and APB busses clocks 
    */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
    RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }
    /** Initializes the CPU, AHB and APB busses clocks 
    */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
        |RCC_CLOCKTYPE_PCLK1;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
    {
        Error_Handler();
    }
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
    PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;
    
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        Error_Handler();
    }
    /** Enable the SYSCFG APB clock 
    */
    __HAL_RCC_CRS_CLK_ENABLE();
    /** Configures CRS 
    */
    RCC_CRSInitStruct.Prescaler = RCC_CRS_SYNC_DIV1;
    RCC_CRSInitStruct.Source = RCC_CRS_SYNC_SOURCE_USB;
    RCC_CRSInitStruct.Polarity = RCC_CRS_SYNC_POLARITY_RISING;
    RCC_CRSInitStruct.ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(48000000,1000);
    RCC_CRSInitStruct.ErrorLimitValue = 34;
    RCC_CRSInitStruct.HSI48CalibrationValue = 32;
    
    HAL_RCCEx_CRSConfig(&RCC_CRSInitStruct);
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

void app_error_handler(uint32_t error_code, uint32_t line_num, const uint8_t * p_file_name)
{
    CRITICAL_REGION_ENTER();

    error_code  = error_code;
    line_num    = line_num;
    p_file_name = p_file_name;

    while( 1 );
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
