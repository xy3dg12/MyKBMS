
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"

// app
#include "main.h"
#include "hids.h"
#include "app_error.h"
#include "app_scheduler.h"

//////////////////////////////////////////////////////////////////////////
extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

/////////////////////////////////////////////////////////////////////////
static void CfgParaInit( uint8 u8RstPinCfg )
{
    // 是否重置引脚配置
    if( u8RstPinCfg )
    {
        memset( g_pstProductCfg, 0xff, sizeof(PRODUCT_CONFIG_T) );

        // 初始化板子参数
        g_pstProductCfg->m_u8NumCapPin          = LED_NUMCAP_PIN;
        g_pstProductCfg->m_u8CapPin             = LED_CAP_PIN;
        g_pstProductCfg->m_u8ScrPin             = LED_SCR_PIN;
        g_pstProductCfg->m_u8BatLowVolt         = 0;                            // 电量低阀值默认0V
        g_pstProductCfg->m_u8BatChgPin          = CHG_STATE_PIN;
        g_pstProductCfg->m_u8BlPwmPin           = 0xff;
        g_pstProductCfg->m_u8DrvPinNum          = 0;
        g_pstProductCfg->m_u8SenPinNum          = 0;
        g_pstProductCfg->m_u8FnMode             = KEYBOARD_FNMODE_NONE;
        g_pstProductCfg->m_u8CfgPinVer          = CFG_VERSION;

        g_pstProductCfg->m_u8FnMode             = KEYBOARD_FNMODE_IO;
        g_pstProductCfg->m_u8FnPinNumScanCode   = 5;
    }

    // 初始化功能参数
    g_pstProductCfg->m_u8CfgVer             = CFG_VERSION;                      // 配置结构体版本
    g_pstProductCfg->m_u8BoardTypeCode      = GetBoardTypeCode();               // 硬件板子型号
    g_pstProductCfg->m_u16PwrOffTicks       = 60;                               // 自动关机时间
    g_pstProductCfg->m_u16TpPwrOffTicks     = 0xffff;                           // 不自动关闭小红点
    g_pstProductCfg->m_u16TpBaudrate        = 14400;                            // 小红点波特率
    g_pstProductCfg->m_i8WheelSpeed         = 7;                                // 滚动速度
    g_pstProductCfg->m_u8TpMoveSpeed        = 155;                              // 小红点移动速度
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_TpWheelEnable;        // 使能tp中键滚轮
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_TpMkBackspace;        // 使能tp中键双击模拟backspace
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_MsMkBackspace;        // 使能鼠标中模拟模拟backspace
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_KeepLedOnSysoff;     // SYSOFF后不点亮LED
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_WinkeyDisable;       // 使能win键
    g_pstProductCfg->m_u8OptByte0          |= CFG_OPTBYTE_TpPwrOnPwrUp;         // 键盘上电时打开小红点
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_TpInvXY;             // 默认tp XY不取反
    g_pstProductCfg->m_u8OptByte0          &= ~CFG_OPTBYTE_USBLOWPOWER;         // USB接收器模式下无按键是否进入低功耗状态
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_STALEDNOFLASH;       // 禁止正常模式下STA闪烁
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_STALEDOFF;           // STA不闪烁时长灭
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_TPSWAPFNCTRL;        // 不交换Fn和LCTRL
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_BlePairCode;         // 禁止蓝牙配对码(Win7下CSR协议栈需要)
    g_pstProductCfg->m_u8OptByte1          &= ~CFG_OPTBYTE_SPECKEYONONLY;       // 禁止只能由特定按键开机
    strcpy( g_pstProductCfg->m_acBleName, "XY Keyboard" );                      // 蓝牙设备名称
    g_pstProductCfg->m_u8RadioMode          = RADIO_MODE_GZL;                   // 默认usb接收器模式
    g_pstProductCfg->m_u8RadioCentralNum    = 0;                                // 信道0
    // 全部为广播地址
    memset( g_pstProductCfg->m_au8DongleAddrList, 0xff, sizeof(g_pstProductCfg->m_au8DongleAddrList) );

    // 初始化高端ram的静态变量
    g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_NumKeyEna;
    g_pstRunstaVarl->m_u8LedNumCapScr   = 0x00;
    g_pstRunstaVarl->m_u8RunSta0       |= CFG_RUNSTA_TpPwrOn;
    g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_BTCFG;
    g_pstRunstaVarl->m_u8RunSta0       &= ~CFG_RUNSTA_WinkeyDisable;
    g_pstRunstaVarl->m_u8CfgProcSta     = CFGPROC_STA_IDLE;
    g_pstRunstaVarl->m_u8CfgProcKeyCnt  = 0;
    g_pstRunstaVarl->m_u8RfChSelKeyCnt  = 0;
    g_pstRunstaVarl->m_u8CfgFunKey      = 0x00;
    g_pstRunstaVarl->m_u8BlPwmPtr       = 0;
    g_pstRunstaVarl->m_u16BootResRtcCnt = 0;
    g_pstRunstaVarl->m_u8CurKeyCodelayer= 0;

    // 由于此函数可能在CfgInit中调用，还没有初始化调度器，所以不能app_sched_event_put
    // 此函数不返回
    CfgWrite( NULL, 0 );
}

//////////////////////////////////////////////////////////////////////////
int CfgInit( void )
{
    PRODUCT_CONFIG_T  *pstProductCfg = (PRODUCT_CONFIG_T  *)FLASH_DATA_SYSCFG;
    uint32            u32Crc;

    // 检查FLASH中CRC是否正确
    u32Crc  = Crc32( 0xffffffff, (uint8_t *)pstProductCfg, CFGCRC_LENGTH );
    u32Crc ^= 0xffffffff;
    if( u32Crc != pstProductCfg->m_u32CfgCrc )
    {   // 不正确，初始化默认配置
        CfgParaInit( 1 );
        return -1;
    }

    // 检查参数合法性
    if( (pstProductCfg->m_u8NumCapPin > 0x27) && (pstProductCfg->m_u8NumCapPin != 0xff) )
    {   // led引脚不对
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8CapPin > 0x27) && (pstProductCfg->m_u8CapPin != 0xff) )
    {   // led引脚不对
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8ScrPin > 0x27) && (pstProductCfg->m_u8ScrPin != 0xff) )
    {   // led引脚不对
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8BatChgPin > 0x27) && (pstProductCfg->m_u8BatChgPin != 0xff) )
    {   // 电池充电检测引脚不对
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8BlPwmPin > 0x27) && (pstProductCfg->m_u8BlPwmPin != 0xff) )
    {   // 背光控制引脚不对
        CfgParaInit( 1 );
        return -1;
    }

    if( (pstProductCfg->m_u8DrvPinNum + pstProductCfg->m_u8SenPinNum) > (KEYBOARD_DRVSEN_MAXNUM + KEYBOARD_DRVSEN_MAXNUM) )
    {   // 驱动引脚数量不对
        CfgParaInit( 1 );
        return -1;
    }
    if( (pstProductCfg->m_u8DrvPinNum * pstProductCfg->m_u8SenPinNum) > KEYBOARD_KEY_MAXNUM )
    {   // 感知引脚数量不对
        CfgParaInit( 1 );
        return -1;
    }

    if( (pstProductCfg->m_u8FnMode > KEYBOARD_FNMODE_ARRAY) && (pstProductCfg->m_u8FnMode != KEYBOARD_FNMODE_NONE) )
    {   // 电池检测引脚不对
        CfgParaInit( 1 );
        return -1;
    }

    // 正确，从flash中拷贝到高端ram
    memcpy( g_pstProductCfg, (uint8_t *)pstProductCfg, sizeof(PRODUCT_CONFIG_T) );

    return 0;
}

// 此函数不返回
void CfgWrite(void * p_event_data, uint16_t event_size)
{
    // 检查配置结构体版本
    if( g_pstProductCfg->m_u8CfgVer    != CFG_VERSION )
    {
        APP_ERROR_HANDLER( 0x7654 );
    }
    if( g_pstProductCfg->m_u8CfgPinVer != CFG_VERSION )
    {
        APP_ERROR_HANDLER( 0x7654 );
    }
    // 检查板子类型
    if(    (GetBoardTypeCode() != g_pstProductCfg->m_u8BoardTypeCode)
        && (GetBoardTypeCode() != 0x00000000)
        && (g_pstProductCfg->m_u8BoardTypeCode != 0x00000000) )
    {
        APP_ERROR_HANDLER( 0x7654 );
    }

    // 算新CRC
    CfgUpdateCrc();
    // 写入FLASH
    CfgWriteFlash();
}

// 设置BOOTKEY_WRFLASH重启后，调用此函数写入flash
void CfgWriteFlash( void )
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    int      i;
    uint32_t SectorError = 0;

    HAL_FLASH_Unlock();

    // 清除原数据
    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = FLASH_DATA_START;
    EraseInitStruct.NbPages     = 1;
    HAL_FLASHEx_Erase( &EraseInitStruct, &SectorError );

    // 写入新数据
    for( i=0; i<1024/4; i++ )
    {
        HAL_FLASH_Program( FLASH_TYPEPROGRAM_WORD, FLASH_DATA_START+i*4, *((uint32_t *)g_pstProductCfg+i) );
    }

    HAL_FLASH_Lock();

    g_pstRunstaVarl->m_u16BootKey = BOOTKEY_RES_SW;
    SystemOffRestart();
}

void CfgUpdateCrc( void )
{
    g_pstProductCfg->m_u32CfgCrc = Crc32( 0xffffffff, (uint8_t *)g_pstProductCfg, CFGCRC_LENGTH );
    g_pstProductCfg->m_u32CfgCrc ^= 0xffffffff;
}

// 检查是否下载过配置，用于防止没有下载过配置的键盘休眠无法唤醒等
bool CfgChkKbPinWritten( void )
{
    if( g_pstProductCfg->m_u8SenPinNum == 0 )
    {
        return 0;
    }
    return 1;
}
