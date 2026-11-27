
#define DBGTL_LOG_FILE_ENABLE   0

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

// softdevice
#include "softdevice_handler.h"

// gazell
#include "nrf_gzll.h"

// chip
#include "nrf_delay.h"
#include "nrf_gpio.h"
#include "nrf_nvmc.h"

// app_common

// app
#include "main.h"
#include "hids.h"

//////////////////////////////////////////////////////////////////////////

#define KEYBOARD_SCANCODE_BUFLEN        16

#define KEYBOARD_SCANCODE_NONE          0xfd
#define KEYBOARD_SCANCODE_FN            0xfe

#if BOARDTYPE_NONE
#define KEYBOARD_BANDSWITCH_ENABLE      0
#define KEYBOARD_BANDSWITCH_WIDTH       4
#endif

#define KEYCODE_PN                      0x00fd
#define KEYCODE_FN                      0x00fe

#define KEYCODE_FN0                     0x00e0
#define KEYCODE_FN1                     0x00e1
#define KEYCODE_FN2                     0x00e2
#define KEYCODE_FN3                     0x00e3
#define KEYCODE_FN4                     0x00e4
#define KEYCODE_FN5                     0x00e5
#define KEYCODE_FN6                     0x00e6
#define KEYCODE_FN7                     0x00e7
#define KEYCODE_FN0_LOCK                0x00e8
#define KEYCODE_FN1_LOCK                0x00e9
#define KEYCODE_FN2_LOCK                0x00ea
#define KEYCODE_FN3_LOCK                0x00eb
#define KEYCODE_FN4_LOCK                0x00ec
#define KEYCODE_FN5_LOCK                0x00ed
#define KEYCODE_FN6_LOCK                0x00ee
#define KEYCODE_FN7_LOCK                0x00ef
#define KEYCODE_FN_CLEAR                0x00f0

#define KEYCODE_FNx_MASK                0x00f0
#define KEYCODE_FNx_LOCK_MASK           0x0008

#define KEYCODE_PROGKEY0                0x00f1
#define KEYCODE_PROGKEY1                0x00f2
#define KEYCODE_PROGKEY2                0x00f3
#define KEYCODE_PROGKEY3                0x00f4
#define KEYCODE_PROGKEY4                0x00f5


#define KEYCODE_LAYER_KEYCNT            128         // 每层128个按键
#define KEYCODE_LAYER_SIZE              256         // 每层256字节
#define KEYCODE_LAYER_NUMS              8           // 支持8层按键

//////////////////////////////////////////////////////////////////////////

static TIMER_TASK_TCB                   s_stKeyboardTimerTCB;

static uint32 s_u32DrvPinMask;

#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
static uint32 s_au32PreSenPinSta[KEYBOARD_DRVSEN_MAXNUM+KEYBOARD_DRVSEN_MAXNUM];
#endif

static uint8  s_au8DebScanCode[KEYBOARD_SCANCODE_BUFLEN];
static uint8  s_au8PreScanCode[KEYBOARD_SCANCODE_BUFLEN];

static uint8  s_au8MsRepSendBuf[PNTDEV_EVENTSIZE_KB];

static uint8 s_u8ProgKeyPos;
static uint8 s_u8ProgKeyLen;
static uint8 s_u8ProgKeyDelay;

static bool  s_bSendScanKeyCode;
static bool  s_bKeyLayerClearMode;

static uint8 s_u8TpBtnSta;

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;
extern uint16                           g_u16CmdSta;
extern bool                             g_bRfConSta;
#if BOARDTYPE_MX | BOARDTYPE_MX60
extern uint8                            g_au8MxKeyScanSta[];
#endif
extern uint8                            g_au8RfInfo[3];

#if KEYBOARD_BANDSWITCH_ENABLE
static const uint8 sc_au8BandSwitchSenPin0[KEYBOARD_BANDSWITCH_WIDTH]  = { 23,  0, 19, 19 };
static const uint8 sc_au8BandSwitchSenPin1[KEYBOARD_BANDSWITCH_WIDTH]  = { 10, 14, 19, 19 };
static const uint8 sc_au8BandSwitchKeyCode0[KEYBOARD_BANDSWITCH_WIDTH] = { Keyboard_a, Keyboard_b, Keyboard_c, Keyboard_d };
static const uint8 sc_au8BandSwitchKeyCode1[KEYBOARD_BANDSWITCH_WIDTH] = { Keyboard_e, Keyboard_f, Keyboard_g, Keyboard_h };
static       uint8 s_u8BandSwitchPos0;
static       uint8 s_u8BandSwitchPos1;
#endif

//////////////////////////////////////////////////////////////////////////
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
// tp键盘到小键盘转换
static void KeyboardToKeypad( uint8 u8KeyScanCode, uint16 *pu16FnKeyCode )
{
    int i;

    for( i=0; i<sizeof(g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode); i++ )
    {
        if( u8KeyScanCode == g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode[i] )
        {
            *pu16FnKeyCode = g_pstProductCfg->m_stNumKeyTbl.m_au16Keycode[i];
        }
    }
}
#endif

// Fn功能转换
static void KeyScanCodeToFnKeyCode( uint8 u8KeyScanCode, uint16 *pu16FnKeyCode )
{
    int i;

    // 先搜索Fn转换表
    for( i=0; i<sizeof(g_pstProductCfg->m_stFnKeyTbl.m_au8KeyScanCode); i++ )
    {
        if( u8KeyScanCode == g_pstProductCfg->m_stFnKeyTbl.m_au8KeyScanCode[i] )
        {
            *pu16FnKeyCode = g_pstProductCfg->m_stFnKeyTbl.m_au16FnKeycode[i];
            return;
        }
    }

    // 如果TP板子小键盘没有使用，则其映射表也作为Fn映射表
    // 其它板子用Fn锁定功能，所以还需搜索小键盘映射表
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
    if( g_pstProductCfg->m_au8NumKeyScancode[0] == 0xff )
    {
#endif
        for( i=0; i<sizeof(g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode); i++ )
        {
            if( u8KeyScanCode == g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode[i] )
            {
                *pu16FnKeyCode = g_pstProductCfg->m_stNumKeyTbl.m_au16Keycode[i];
                return;
            }
        }
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
    }
#endif
}

// Pn功能转换
static void KeyScanCodeToPnKeyCode( uint8 u8KeyScanCode, uint16 *pu16FnKeyCode )
{
    int i;

    // Pn映射在默认键值表0x80以上区，双数地址键值表示扫描码，单数地址键值表示映射功能
    // tp键盘电源按钮等直接接地的开关占据扫描码最高区域，不可用于Pn
    for( i=0x80; i<KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum; i += 2 )
    {
        if( g_pstProductCfg->m_au16KeycodeTbl[i] == u8KeyScanCode )
        {
            (*pu16FnKeyCode) = g_pstProductCfg->m_au16KeycodeTbl[i+1];
        }
    }
}

//////////////////////////////////////////////////////////////////////////
static void KeyboardKbRepSend( uint8 *pu8KbRep )
{
    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        HidsKbSendRep( pu8KbRep );
        break;
    case RADIO_MODE_GZL:
        XyGzllKbSendRep( pu8KbRep );
        break;
#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        XyUartKbSendRep( pu8KbRep );
        break;
#endif
    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }
}

static void KeyboardMmRepSend( uint8 *pu8MmRep )
{
    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        HidsMmSendRep( pu8MmRep );
        break;
    case RADIO_MODE_GZL:
        XyGzllMmSendRep( pu8MmRep );
        break;
#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        XyUartMmSendRep( pu8MmRep );
        break;
#endif
    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }
}

//////////////////////////////////////////////////////////////////////////

void SenPinInit( void )
{
    int i;

    for( i=0; i<g_pstProductCfg->m_u8SenPinNum; i++ )
    {
        nrf_gpio_cfg_input( g_pstProductCfg->m_au8SenPinTbl[i], NRF_GPIO_PIN_PULLUP );
    }
}

static uint32 SenPinRead( void )
{
    int i;
    uint32 u32PortVal;
    uint32 u32Ret;

    u32PortVal = NRF_GPIO->IN;
    u32Ret     = 0xffffffff;
    for( i=0; i<g_pstProductCfg->m_u8SenPinNum; i++ )
    {
        if( !(u32PortVal & BIT32(g_pstProductCfg->m_au8SenPinTbl[i])) )
        {
            u32Ret ^= BIT32(i);
        }
    }

    return u32Ret;
}

void DrvPinInit( void )
{
    int i;

    for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
    {
        if( i < KEYBOARD_DRVSEN_MAXNUM )
        {
            nrf_gpio_cfg_input( g_pstProductCfg->m_au8DrvPinTbl[i], NRF_GPIO_PIN_PULLUP );
        }
        else
        {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
            nrf_gpio_cfg_input( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(i-KEYBOARD_DRVSEN_MAXNUM)-1], NRF_GPIO_PIN_PULLUP );
        }
    }
}

#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
static uint32 DrvPinRead( void )
{
    uint32 u32PortVal;

    u32PortVal = NRF_GPIO->IN;
    u32PortVal |= s_u32DrvPinMask;

    return u32PortVal;
}

// 依次驱动drvpin为低，读取其它drvpin判断是否有冲突
static uint8 DrvPinScan( void )
{
static uint8  s_u8CurDrvPin = 0;
       uint32 u32CurDrvPinNum;
       uint32 u32DrvRead;

    DBGTL_LOG_FUN_ENABLE( 0 );

    if( s_u8CurDrvPin < KEYBOARD_DRVSEN_MAXNUM )
    {
        u32CurDrvPinNum = g_pstProductCfg->m_au8DrvPinTbl[s_u8CurDrvPin];
    }
    else
    {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
        u32CurDrvPinNum = g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(s_u8CurDrvPin-KEYBOARD_DRVSEN_MAXNUM)-1];
    }
    // 将先前扫描的pin置高，等待20us，然后配成上拉输入
    nrf_gpio_pin_set  ( u32CurDrvPinNum );
    nrf_delay_us( 20 );
    nrf_gpio_cfg_input( u32CurDrvPinNum, NRF_GPIO_PIN_PULLUP );
    // 下一驱动pin
    s_u8CurDrvPin ++;
    if( s_u8CurDrvPin >= g_pstProductCfg->m_u8DrvPinNum )
    {
        s_u8CurDrvPin = 0;
    }
    if( s_u8CurDrvPin < KEYBOARD_DRVSEN_MAXNUM )
    {
        u32CurDrvPinNum = g_pstProductCfg->m_au8DrvPinTbl[s_u8CurDrvPin];
    }
    else
    {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
        u32CurDrvPinNum = g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(s_u8CurDrvPin-KEYBOARD_DRVSEN_MAXNUM)-1];
    }
    // 当前驱动pin置低
    nrf_gpio_cfg_output( u32CurDrvPinNum );
    nrf_gpio_pin_clear ( u32CurDrvPinNum );

    // 等待10us，读取驱动pin，除当前扫描pin外其余应全部为高，否则说明有按键冲突
    nrf_delay_us( 10 );
    u32DrvRead = DrvPinRead() | BIT32(u32CurDrvPinNum);
    if( u32DrvRead != 0xffffffff )
    {   // 有按键冲突，再次检测
        nrf_delay_us( 10 );
        u32DrvRead = DrvPinRead() | BIT32(u32CurDrvPinNum);
        if( u32DrvRead != 0xffffffff )
        {   // 确定有按键冲突，置冲突标志位，低7位为当前扫描pin序号
            DBGTL_LOG_HEX( "u32DrvRead", &u32DrvRead, 4 );
            DBGTL_LOG_FUN_RESTORE();
            return s_u8CurDrvPin | 0x80;
        }
    }

    // 没有按键冲突，返回当前扫描pin序号
    DBGTL_LOG_FUN_RESTORE();
    return s_u8CurDrvPin;
}

#endif

// 扫描一遍按键，返回按键数量(包括Fn)，无效返回0xff
static uint8 KeyboardScanOnce( uint8 *pau8ScanCode, uint8 *pu8FnKey )
{
    int i, j;
    uint32 u32SenDat;
    uint8  u8KeyScanCodePtr;
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    uint8  u8DrvPin;
#endif

    // 初始化scan code buffer
    u8KeyScanCodePtr = 0;
    memset( pau8ScanCode, KEYBOARD_SCANCODE_NONE, KEYBOARD_SCANCODE_BUFLEN );

    // 处理tp按钮扫描码
    for( i=0; i<3; i++ )
    {
        if( s_u8TpBtnSta & BIT8(i) )
        {   // tp按钮键值为最高端减去感知pin数量再减3
            pau8ScanCode[u8KeyScanCodePtr] = KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum - 3 + i;
            u8KeyScanCodePtr ++;
        }
    }

#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    // 所有驱动pin为上拉输入时，先检测SEN线上直接接地的开关（例如thinkpad键盘的电源按钮）
    u32SenDat = ~SenPinRead();  // 取反，1表示按下
    if( u32SenDat != 0x00000000 )
    {   // 有直接接地的开关按下，分析扫描码，退出，不继续扫描矩阵
        for( j=0; j<g_pstProductCfg->m_u8SenPinNum; j++ )
        {
            if( u32SenDat & BIT32(j) )
            {
                // 根据驱动pin和感知pin计算按键扫描码
                if( u8KeyScanCodePtr < KEYBOARD_SCANCODE_BUFLEN )
                {
                    pau8ScanCode[u8KeyScanCodePtr] = KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum + j;
                    if( pau8ScanCode[u8KeyScanCodePtr] >= KEYBOARD_KEY_MAXNUM )
                    {
                        APP_ERROR_HANDLER( 0x4378 );
                    }
                    u8KeyScanCodePtr ++;
                }
            }
        }
    }
    else
    {   // 没有直接接地，继续扫描矩阵开关
        // 扫描16个drv pin
        for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
        {
            // 扫描drvpin，读取senpin
            u8DrvPin  =  DrvPinScan();
            u32SenDat = ~SenPinRead();  // 取反，1表示按下

            // 在drvpin只有一个置低的情况下检测到有多个pin为低，则有按键冲突
            if( u8DrvPin & 0x80)
            {   // 有按键冲突
                u8DrvPin &= 0x7f;
                // 是否只有一个senpin为低
                if( IS_POWER_OF_TWO(u32SenDat) )
                {   // 只检测到一个按键，则按键有效
                    s_au32PreSenPinSta[u8DrvPin] = u32SenDat;
                }
                else
                {   // 有多键按下，采用上次有效的记录
                    u32SenDat = s_au32PreSenPinSta[u8DrvPin];
                }
            }
            else
            {   // 没有冲突，记录当前状态
                s_au32PreSenPinSta[u8DrvPin] = u32SenDat;
            }

            // 是否有键按下
            if( u32SenDat != 0x00000000)
            {
                for( j=0; j<g_pstProductCfg->m_u8SenPinNum; j++ )
                {
                    if( u32SenDat & BIT32(j) )
                    {
                        // 根据驱动pin和感知pin计算按键扫描码
                        if( u8KeyScanCodePtr < KEYBOARD_SCANCODE_BUFLEN )
                        {
                            pau8ScanCode[u8KeyScanCodePtr] = j * (g_pstProductCfg->m_u8DrvPinNum) + u8DrvPin;
                            if( pau8ScanCode[u8KeyScanCodePtr] >= KEYBOARD_KEY_MAXNUM )
                            {
                                APP_ERROR_HANDLER( 0x4378 );
                            }
                            u8KeyScanCodePtr ++;
                        }
                    }
                }
            }
        }
    }
    // 初始化驱动pins，全部为上拉输入，等待下次扫描
    DrvPinInit();
#endif
#if BOARDTYPE_MX | BOARDTYPE_MX60
    uint8 u8Keyscancode;

    for( i=0; i<BOARD_MX_DRVPIN_NUM; i++ )
    {
        u32SenDat = ~g_au8MxKeyScanSta[i];    // 取反，1表示按下
        for( j=0; j<BOARD_MX_SENPIN_NUM; j++ )
        {
            if( u32SenDat & BIT32(j) )
            {
                // 根据驱动pin和感知pin计算按键扫描码
                u8Keyscancode = (j<<4) + i;     // 高4位为sen，低4位为drv
                mx_bl_proc_keyscancode( u8Keyscancode );
                // 存入buffer
                if( u8KeyScanCodePtr < KEYBOARD_SCANCODE_BUFLEN )
                {
                    pau8ScanCode[u8KeyScanCodePtr] = u8Keyscancode;
                    if( pau8ScanCode[u8KeyScanCodePtr] >= KEYBOARD_KEY_MAXNUM )
                    {
                        APP_ERROR_HANDLER( 0x4378 );
                    }
                    u8KeyScanCodePtr ++;
                }
            }
        }
    }

    // 调用led timer，控制led延时等
    mx_bl_led_timer();
#endif

    // 判断Fn键
    *pu8FnKey = 0;
    // 由配置文件Fn配置字段指定方法判断Fn
    switch( g_pstProductCfg->m_u8FnMode )
    {
    case KEYBOARD_FNMODE_NONE:
        break;

    case KEYBOARD_FNMODE_IO:
#if BOARDTYPE_TP
        *pu8FnKey = TpGetFnSta();
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        *pu8FnKey = !nrf_gpio_pin_read( g_pstProductCfg->m_u8FnPinNumScanCode );
#endif
        break;

    case KEYBOARD_FNMODE_ARRAY:
        break;

    default:
        break;
    }
    // 在键值表中寻找KEYBOARD_FN。支持在键值表中配置Fn，可以配置多个Fn按键。
KeyboardScanOnce_FindFn:
    for( i=0; i<KEYBOARD_SCANCODE_BUFLEN; i++ )
    {
        if( pau8ScanCode[i] < KEYBOARD_KEY_MAXNUM )
        {
            if( g_pstProductCfg->m_au16KeycodeTbl[ pau8ScanCode[i] ] == KEYCODE_FN  )
            {
                // 找到KEYCODE_FN ，将后面的数据向前移动
                memcpy( &(pau8ScanCode[i]), &(pau8ScanCode[i+1]), KEYBOARD_SCANCODE_BUFLEN-i-1 );
                pau8ScanCode[KEYBOARD_SCANCODE_BUFLEN-1] = KEYBOARD_SCANCODE_NONE;
                u8KeyScanCodePtr --;    // 提出Fn，按键数量减一
                *pu8FnKey = 1;
                // 键值表中可能有多个Fn，所以重新寻找
                goto KeyboardScanOnce_FindFn;
            }
        }
    }

    // TP键盘有交换Fn和LCTRL功能
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3
    if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_TPSWAPFNCTRL )
    {   // 交换Fn和LCTRL
        u8DrvPin  = *pu8FnKey;  // 用u8DrvPin保存原始Fn状态
        // 寻找LCTRL扫描码0x6e
        *pu8FnKey = 0;          // 预先清除Fn状态
        for( i=0; i<KEYBOARD_SCANCODE_BUFLEN; i++ )
        {
            if( pau8ScanCode[i] == 0x6e )
            {   // 找到LCTRL，将后面的数据向前移动
                memcpy( &(pau8ScanCode[i]), &(pau8ScanCode[i+1]), KEYBOARD_SCANCODE_BUFLEN-i-1 );
                pau8ScanCode[KEYBOARD_SCANCODE_BUFLEN-1] = KEYBOARD_SCANCODE_NONE;
                u8KeyScanCodePtr --;    // 提出Fn，按键数量减一
                *pu8FnKey = 1;
                break;
            }
        }
        // Fn按下则填充LCTRL扫描码0x6e
        if( u8DrvPin )
        {
            pau8ScanCode[u8KeyScanCodePtr] = 0x6e;
            u8KeyScanCodePtr ++;
        }
    }
#endif

    // 此前的pau8ScanCode和u8KeyScanCodePtr不包括Fn
    // 如果Fn按下，将Fn特殊键值0xfe附加到末尾
    if( *pu8FnKey )
    {
        if( u8KeyScanCodePtr < KEYBOARD_SCANCODE_BUFLEN )
        {
            pau8ScanCode[u8KeyScanCodePtr] = KEYBOARD_SCANCODE_FN;
            u8KeyScanCodePtr ++;
        }
    }

    // 去抖
    if( memcmp( s_au8DebScanCode, pau8ScanCode, KEYBOARD_SCANCODE_BUFLEN ) )
    {   // 抖动本次扫描无效
        // 保存本次扫描到去抖缓存
        memcpy( s_au8DebScanCode, pau8ScanCode, KEYBOARD_SCANCODE_BUFLEN );
        return 0xff;
    }
    else
    {   // 稳定，返回本次按键数量
        return u8KeyScanCodePtr;
    }
}

//////////////////////////////////////////////////////////////////////////
static void KeyboardProgKeySend( uint8 u8Pos, uint8 u8Len )
{
    DBGTL_LOG_DEC( "KeyboardProgKeySend", u8Pos );
    DBGTL_LOG_DEC( "KeyboardProgKeySend", u8Len );

    s_u8ProgKeyPos = u8Pos;
    s_u8ProgKeyLen = u8Len;
    s_u8ProgKeyDelay = 0;
}
static bool KeyboardProgKeyProc( void )
{
    uint8 au8KbRepSendBuf[INPUT_REPORT_KB_MAX_LEN];

    switch( s_u8ProgKeyLen )
    {
    case 0xff:  // 不在发送状态
        return false;
        // break;

    case 0x00:  // 已发送完最后一个按键
        if( s_u8ProgKeyDelay == 0xff )
        {   // 最后一个按键延时是0xff,则不发送全部抬起，本次发送结束
            s_u8ProgKeyLen = 0xff;  //置不在发送状态标识
            s_u8ProgKeyDelay = 0;
            return true;
        }
        else if( s_u8ProgKeyDelay == 0 )
        {   // 已到延时，发送全部按键抬起
            memset( au8KbRepSendBuf, 0x00, sizeof(au8KbRepSendBuf) );
            s_u8ProgKeyLen = 0xff;  //置不在发送状态标识
            s_u8ProgKeyDelay = 0;
        }
        else
        {   // 未到延时，返回
            s_u8ProgKeyDelay --;
            return true;
        }
        break;

    default:    // 继续发送
        if( s_u8ProgKeyDelay == 0 )
        {   // 已到延时，发送下一按键
            memcpy( au8KbRepSendBuf,
                    g_pstProductCfg->m_stProgKeyCodeTbl[s_u8ProgKeyPos].m_au8ProgKeyCode,
                    sizeof(au8KbRepSendBuf) );
            s_u8ProgKeyDelay = g_pstProductCfg->m_stProgKeyCodeTbl[s_u8ProgKeyPos].m_u8Delay10ms;
            s_u8ProgKeyPos ++;
            s_u8ProgKeyLen --;
        }
        else
        {   // 未到延时，返回
            s_u8ProgKeyDelay --;
            return true;
        }
        break;
    }

    DBGTL_LOG_HEX( "KeyboardProgKeyProc", au8KbRepSendBuf, 8 );
    KeyboardKbRepSend( au8KbRepSendBuf );

    return true;
}

static bool KeyboardParseSpecialFun( uint8 *pu8ScanCode, uint8 u8KeyCnt, uint8 u8FnKey )
{
    int i;

    // 特殊功能为一个或两个按键
    if( (u8KeyCnt != 1) && (u8KeyCnt != 2) )
    {
        return false;
    }

    // 键盘关机
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8PwrOffKeyScancode, 2 ) )
    {   // 通过特定键关机，则只能用特定键唤醒
        DBGTL_LOG_STR( "System power off !!!", "KeyLog" )
        PowerOff( PWROFF_MODE_SPECWAKE | PWROFF_MODE_CLOSELEDBL | PWROFF_MODE_LEDDELAY | PWROFF_MODE_WAITKEYUP );
        return true;
    }

    // 切换小红点状态
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8TpPwrCtrlKeyScancode, 2 ) )
    {
        // 不带主USB的TP板子，或接有小红点的MX板子
#if BOARDTYPE_TP
        if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TPPRESENT )     // 由于MX板子不下电，万一初始化小红点失败认为没有小红点，则小红点再也不会打开。
                                                                      // 所以MX板子改为不需小红点存在也切换状态
#endif
        {   // 切换小红点状态
            g_pstRunstaVarl->m_u8RunSta0 ^= CFG_RUNSTA_TpPwrOn;
            if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn )
            {
                DBGTL_LOG_STR( "TP power on !!!", NULL );
                leds_event( LED_EVENT_TPDOWN, 0 );
                TrackPointRestart();
            }
            else
            {
                DBGTL_LOG_STR( "TP power off !!!", NULL );
                leds_event( LED_EVENT_TPDOWN, 1 );
                TrackPointPwrOff();
            }
        }
        return true;
    }
#endif

    // Think Pad小键盘功能。可用作Fn锁定功能。
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8NumKeyScancode, 2 ) )
    {
        g_pstRunstaVarl->m_u8RunSta0 ^= CFG_RUNSTA_NumKeyEna;
        leds_event( LED_EVENT_NUM, g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_NumKeyEna );
        DBGTL_LOG_DEC( "m_u8RunSta0", g_pstRunstaVarl->m_u8RunSta0 );
        return true;
    }

    // win键禁止功能
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8WinkeyDisKeyScancode, 2 ) )
    {
        g_pstRunstaVarl->m_u8RunSta0 ^= CFG_RUNSTA_WinkeyDisable;
        DBGTL_LOG_DEC( "m_u8RunSta0", g_pstRunstaVarl->m_u8RunSta0 );
        // 算新CRC
        CfgUpdateCrc();
        return true;
    }

    // 背光变亮
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8BlUpKeyScancode, 2 ) )
    {
        g_pstRunstaVarl->m_u8BlPwmPtr ++;
        if(    ( g_pstRunstaVarl->m_u8BlPwmPtr > (BL_LEVEL_NUM-1) )                         // 已到最亮
            || ( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] == 0xff ) )  // 已到表结束标志
        {
            if( g_pstProductCfg->m_au8BlDnKeyScancode[0] == 0xff )
            {   // 没有背光变暗按键，返回到关闭状态
                g_pstRunstaVarl->m_u8BlPwmPtr = 0;
            }
            else
            {   // 有背光变暗按键，恢复原值
                g_pstRunstaVarl->m_u8BlPwmPtr --;
            }
        }
        // 设置新值
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
#endif
#if BOARDTYPE_MX | BOARDTYPE_MX60
        mx_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
#endif
        DBGTL_LOG_DEC( "m_u8BlPwmPtr", g_pstRunstaVarl->m_u8BlPwmPtr );
        return true;
    }
    // 背光变暗
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8BlDnKeyScancode, 2 ) )
    {
        if( g_pstRunstaVarl->m_u8BlPwmPtr > 0 )
        {
            g_pstRunstaVarl->m_u8BlPwmPtr --;
            DBGTL_LOG_DEC( "m_u8BlPwmPtr", g_pstRunstaVarl->m_u8BlPwmPtr );
        }
        // 设置新值
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
#endif
#if BOARDTYPE_MX | BOARDTYPE_MX60
        mx_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
#endif
        return true;
    }

    // 可编程按键
    for( i=0; i<PROGKEY_NUM; i++ )
    {
        if( !memcmp( pu8ScanCode, g_pstProductCfg->m_stProgKeyCfgTbl[i].m_au8ProgKeyScancode, 2 ) )
        {
            KeyboardProgKeySend( g_pstProductCfg->m_stProgKeyCfgTbl[i].m_u8ProgKeyPos,
                                 g_pstProductCfg->m_stProgKeyCfgTbl[i].m_u8ProgKeyLen );
            return true;
        }
    }

    return false;
}

static void KeyboardParseHidFun( uint8 *pu8ScanCode, uint8 u8KeyCnt, uint8 u8FnKey )
{
    int i;
    bool bKbPressed;
    bool bMmPressed;
    bool bPnPressed;
    uint8 u8ScanKeyCode;
    uint16 u16KeyCode;
    uint8 u8KbLogPtr;
    uint16 *pu16KeyCodeLayerPtr;
    uint8 au8KbRepSendBuf[INPUT_REPORT_KB_MAX_LEN];
    uint8 au8CfgKeyBuf[3];                          // 配置模块只需要控制按键和一个普通按键，所以3字节buffer就够了
    uint8 au8MmRepSendBuf[INPUT_REPORT_MM_MAX_LEN];
static bool   s_bPreKbPressed = false;
static bool   s_bPreMmPressed = false;
static uint8  s_u8MsBtnStaPre = 0x00;

    // 初始化变量
    memset( au8KbRepSendBuf,   0x00, sizeof(au8KbRepSendBuf)   );
    memset( au8MmRepSendBuf,   0x00, sizeof(au8MmRepSendBuf)   );
    memset( s_au8MsRepSendBuf, 0x00, sizeof(s_au8MsRepSendBuf) );   // s_au8MsRepSendBuf用于按键没有变化时重复发送位移信息，每次按键有变化均重新计算。
    bKbPressed = false;
    bMmPressed = false;
    u8KbLogPtr = 2;

    // 寻找pn键
    bPnPressed = false;
    for( i=0; i<u8KeyCnt; i++ )
    {
        u8ScanKeyCode = pu8ScanCode[i];
        if( u8ScanKeyCode < KEYBOARD_KEY_MAXNUM )
        {
            if( g_pstProductCfg->m_au16KeycodeTbl[u8ScanKeyCode] == KEYCODE_PN )
            {
                bPnPressed = true;
            }
        }
    }

    // 处理层切换
    DBGTL_LOG_DEC( "m_u8CurKeyCodelayer = ", g_pstRunstaVarl->m_u8CurKeyCodelayer - KEYCODE_FN0_LOCK );
    if( (g_pstRunstaVarl->m_u8CurKeyCodelayer & KEYCODE_FNx_MASK) == KEYCODE_FN0 )
    {   // 之前有锁定层，计算层指针
        pu16KeyCodeLayerPtr  = (uint16 *)FLASH_DATA_KBLAY0;                                                   // 层在flash中的基地址
        pu16KeyCodeLayerPtr +=   KEYCODE_LAYER_KEYCNT
                               * ((g_pstRunstaVarl->m_u8CurKeyCodelayer & ~KEYCODE_FNx_LOCK_MASK) - KEYCODE_FN0);       // 计算偏移
    }
    else
    {   // 之前没有锁定层，默认键值表
        pu16KeyCodeLayerPtr = g_pstProductCfg->m_au16KeycodeTbl;
    }
    // 本次层信息，如果没有层切换则沿用上面计算的
    for( i=0; i<u8KeyCnt; i++ )
    {
        u8ScanKeyCode = pu8ScanCode[i];

        if( u8ScanKeyCode < KEYBOARD_KEY_MAXNUM )
        {
            // 层切换按键只能在基本键值表或Fn映射表中
            u16KeyCode = g_pstProductCfg->m_au16KeycodeTbl[u8ScanKeyCode];
            if( bPnPressed )
            {
                KeyScanCodeToPnKeyCode( u8ScanKeyCode, &u16KeyCode );
            }
            if( u8FnKey )
            {
                KeyScanCodeToFnKeyCode( u8ScanKeyCode, &u16KeyCode );
            }
            DBGTL_LOG_HEX( "u16KeyCode = ", &u16KeyCode, 2 );

            // 清除层切换？
            if( u16KeyCode == KEYCODE_FN_CLEAR )
            {   // 切换回默认键值表
                g_pstRunstaVarl->m_u8CurKeyCodelayer = 0x00;
                pu16KeyCodeLayerPtr = g_pstProductCfg->m_au16KeycodeTbl;
                DBGTL_LOG_STR( "KEYCODE_FN_CLEAR", NULL );
            }

            // 是层切换按键?
            if( (u16KeyCode & (KEYCODE_FNx_MASK | 0xc000)) == KEYCODE_FN0 )
            {   // 切换层
                // 分别处理锁定层和非锁定层
                if( u16KeyCode & KEYCODE_FNx_LOCK_MASK )
                {   // 是锁定层按键
                    if( (!s_bKeyLayerClearMode) && (g_pstRunstaVarl->m_u8CurKeyCodelayer == (u16KeyCode & 0xff)) )
                    {   // 非一键清除模式，切与原层相同，切换回默认键值表
                        g_pstRunstaVarl->m_u8CurKeyCodelayer = 0x00;
                        pu16KeyCodeLayerPtr = g_pstProductCfg->m_au16KeycodeTbl;
                        DBGTL_LOG_DEC( "KEYCODE_FN0_LOCK clear + ", u16KeyCode - KEYCODE_FN0_LOCK );
                    }
                    else
                    {   // 一键清除模式，或切换至新层
                        g_pstRunstaVarl->m_u8CurKeyCodelayer = u16KeyCode & 0xff;
                        pu16KeyCodeLayerPtr  = (uint16 *)FLASH_DATA_KBLAY0;                                 // 层在flash中的基地址
                        pu16KeyCodeLayerPtr += KEYCODE_LAYER_KEYCNT * (u16KeyCode - KEYCODE_FN0_LOCK);      // 计算偏移
                        DBGTL_LOG_DEC( "KEYCODE_FN0_LOCK + ", u16KeyCode - KEYCODE_FN0_LOCK );
                    }
                }
                else
                {   // 非锁定层按键
                    pu16KeyCodeLayerPtr  = (uint16 *)FLASH_DATA_KBLAY0;                                 // 层在flash中的基地址
                    pu16KeyCodeLayerPtr += KEYCODE_LAYER_KEYCNT * (u16KeyCode - KEYCODE_FN0);           // 计算偏移
                    DBGTL_LOG_DEC( "KEYCODE_FN0 + ", u16KeyCode - KEYCODE_FN0 );
                }
            }
        }
    }
    DBGTL_LOG_HEX( "pu16KeyCodeLayerPtr = ", &pu16KeyCodeLayerPtr, 4 );

    // 处理
    for( i=0; i<u8KeyCnt; i++ )
    {
        // 获取扫描码
        u8ScanKeyCode = pu8ScanCode[i];
        if( u8ScanKeyCode < KEYBOARD_KEY_MAXNUM )
        {   // 是有效按键
            // 从键码表获取HID键值
            u16KeyCode = pu16KeyCodeLayerPtr[u8ScanKeyCode];

            // 转换到小键盘，如果tp的num未锁定，或不在转换列表，则&u16KeyCode不会改变
            if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_NumKeyEna )
            {
#if BOARDTYPE_TP | BOARDTYPE_TP2 | BOARDTYPE_TP3                    // tp板子转换小键盘
                KeyboardToKeypad( u8ScanKeyCode, &u16KeyCode );
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_MX602  // 其它板子用作Fn锁定功能，转换Fn映射
                KeyScanCodeToFnKeyCode( u8ScanKeyCode, &u16KeyCode );
#endif
            }
            // Fn,Pn功能转换，如果未按下，或不在转换列表，则&u16KeyCode不会改变
            if( bPnPressed )
            {
                KeyScanCodeToPnKeyCode( u8ScanKeyCode, &u16KeyCode );
            }
            if( u8FnKey )
            {
                KeyScanCodeToFnKeyCode( u8ScanKeyCode, &u16KeyCode );
            }

            // 通过键值表，Fn映射，按键层最终获得u16KeyCode。bit15和bit14为按键类型
            switch( u16KeyCode & 0xc000 )
            {
            case 0x0000:    // 普通按键，bit13-bit8为控制按键(不能实现RGUI和RALT)，bit7-bit0为键值
                // 层切换等特殊按键用普通键值0xe0以上部分，需要过滤特殊功能按键
                if( (u16KeyCode&0x00ff) < KEYCODE_FN0 )
                {   // 标准HID按键
                    bKbPressed = true;
                    if( u8KbLogPtr < INPUT_REPORT_KB_MAX_LEN )
                    {   // 按键未满
                        au8KbRepSendBuf[0]          |= (u16KeyCode >> 8) & 0x3f;    // bit13-bit8为控制按键
                        au8KbRepSendBuf[u8KbLogPtr]  = u16KeyCode & 0xff;           // bit7-bit0为键值
                        // 指针增加
                        u8KbLogPtr ++;
                    }
                    else
                    {   // 按键已满
                        memcpy( au8KbRepSendBuf, "\x00\x00\x01\x00\x00\x00\x00\x00", sizeof(au8KbRepSendBuf) );
                    }
                }
                else if( (KEYCODE_PROGKEY0 <= u16KeyCode) && (u16KeyCode <= KEYCODE_PROGKEY4) )
                {   // 发送可编程按键
                    KeyboardProgKeySend( g_pstProductCfg->m_stProgKeyCfgTbl[u16KeyCode-KEYCODE_PROGKEY0].m_u8ProgKeyPos,
                                         g_pstProductCfg->m_stProgKeyCfgTbl[u16KeyCode-KEYCODE_PROGKEY0].m_u8ProgKeyLen );
                }
                else
                {   // 层切换或未使用等，不需处理
                }
                break;

            case 0x4000:    // 控制按键或模拟鼠标。bit13和bit12为细分类型
                switch( u16KeyCode & 0x3000 )
                {
                case 0x0000:    // 控制按键，bit11-bit3保留，bit2-bit0为控制按键的左移位数
                    bKbPressed = true;
                    au8KbRepSendBuf[0] |= ( 1 << (u16KeyCode&0x7) );
                    break;

                case 0x1000:    // 模拟鼠标, bit11和bit10保留，bit9和bit8表示rep位置，bit7-bit0为数值
                    if(    (u8ScanKeyCode < KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum - 3)
                        || (u8ScanKeyCode > KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum - 1) )
                    {   // 不是tp按钮
                        // buffer预先清零，由于左中右按键是或的关系，所以不能直接赋值。
                        s_au8MsRepSendBuf[ (u16KeyCode&0x0300)>>8 ] |= u16KeyCode & 0xff;
                    }
                    break;

                default:
                    break;
                }
                break;

            case 0x8000:    // 多媒体按键，bit13-bit0为键值
                bMmPressed = true;
                u16KeyCode &= 0x3fff;
                au8MmRepSendBuf[0] = u16KeyCode & 0xff;
                au8MmRepSendBuf[1] = u16KeyCode >> 8;
                break;

            case 0xc000:    // 保留
                break;

            default:
                break;
            }
        }
    }

    // 是否禁止win键
    if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_WinkeyDisable )
    {   // 禁止win键，去掉RGUI和LGUI
        au8KbRepSendBuf[0] &= 0x77;
    }

    // 模拟鼠标按键有变化，或者指针有移动则发送
    if(    (s_au8MsRepSendBuf[0] != s_u8MsBtnStaPre)
        || (s_au8MsRepSendBuf[1] != 0)
        || (s_au8MsRepSendBuf[2] != 0)
        || (s_au8MsRepSendBuf[3] != 0)               )
    {
        s_u8MsBtnStaPre = s_au8MsRepSendBuf[0];
        app_sched_event_put( s_au8MsRepSendBuf, PNTDEV_EVENTSIZE_KB, PoinitDevProc );
    }

    // 本次或之前扫描有键按下则发送，用于去抖
    if( bKbPressed || s_bPreKbPressed )
    {
        s_bPreKbPressed = bKbPressed;

        // 配置模块只从默认键值表中取键值，只取2个
        memset( au8CfgKeyBuf, 0x00, sizeof(au8CfgKeyBuf) );
        for( i=0; i<2; i++ )
        {
            // 获取扫描码
            u8ScanKeyCode = pu8ScanCode[i];
            if( u8ScanKeyCode < KEYBOARD_KEY_MAXNUM )
            {   // 是有效按键
                // 从键码表获取HID键值
                u16KeyCode = g_pstProductCfg->m_au16KeycodeTbl[u8ScanKeyCode];
                // bit15和bit14为按键类型
                switch( u16KeyCode & 0xc000 )
                {
                case 0x0000:    // 普通按键，bit13-bit8为控制按键(不能实现RGUI和RALT)，bit7-bit0为键值
                    if( (u16KeyCode&0x00ff) < KEYCODE_FN0 )
                    {   // 标准HID按键
                        au8CfgKeyBuf[2] = u16KeyCode & 0xff;           // bit7-bit0为键值
                    }
                    break;

                case 0x4000:    // 控制按键或模拟鼠标。bit13和bit12为细分类型
                    switch( u16KeyCode & 0x3000 )
                    {
                    case 0x0000:    // 控制按键，bit11-bit3保留，bit2-bit0为控制按键的左移位数
                        au8CfgKeyBuf[0] |= ( 1 << (u16KeyCode&0x7) );
                        break;

                    default:
                        break;
                    }
                    break;

                default:
                    break;
                }
            }
        }
        // 通知配置模块
        if( CfgProc( au8CfgKeyBuf, u8FnKey ) )
        {   // 进入配置模式则不再发送hid报文
            return;
        }

        // 通知蓝牙配对码输入模块
        if( BleGapAuthKeyInput( au8KbRepSendBuf[2] ) )
        {
            return;
        }

        // 发送hid报文
        DBGTL_LOG_HEX( "KeySend", au8KbRepSendBuf, INPUT_REPORT_KB_MAX_LEN );
        KeyboardKbRepSend( au8KbRepSendBuf );

#if KEYBOARD_BANDSWITCH_ENABLE
        if( u8KeyCnt == 0 )
        {
            // 所有按键抬起，置波段开关位置为无效，重新发送波段开关位置
            s_u8BandSwitchPos0 = 0xff;
            s_u8BandSwitchPos1 = 0xff;
        }
#endif
    }
    if( bMmPressed || s_bPreMmPressed )
    {
        s_bPreMmPressed = bMmPressed;
        // 发送hid报文
        DBGTL_LOG_HEX( "MmSend", au8MmRepSendBuf, INPUT_REPORT_MM_MAX_LEN );
        KeyboardMmRepSend( au8MmRepSendBuf );
    }
}

//////////////////////////////////////////////////////////////////////////
void KeyboardTimerHandler( void )
{
    uint8 u8FnKey;
    uint8 u8KeyDownCnt;
    uint8 au8CurScanCode[KEYBOARD_SCANCODE_BUFLEN];
static uint8 s_u8NoKeyPressCnt = 0;

#if KEYBOARD_BANDSWITCH_ENABLE
    int   i;
    uint8 u8BandSwitchPos0, u8BandSwitchPos1;

    u8BandSwitchPos0 = 0xff;
    u8BandSwitchPos1 = 0xff;
    // 扫描两个波段开关，记录位置
    for( i=0; i<KEYBOARD_BANDSWITCH_WIDTH; i++ )
    {
        if( !nrf_gpio_pin_read( sc_au8BandSwitchSenPin0[i] ) )
        {
            u8BandSwitchPos0 = i;
        }
        if( !nrf_gpio_pin_read( sc_au8BandSwitchSenPin1[i] ) )
        {
            u8BandSwitchPos1 = i;
        }
    }

    // 发送波段开关
    if( s_u8BandSwitchPos0 != u8BandSwitchPos0 )
    {
        KeyboardSendKey( 0x00, sc_au8BandSwitchKeyCode0[u8BandSwitchPos0] );
        s_u8BandSwitchPos0 = u8BandSwitchPos0;
        KeyboardSendKey( 0x00, 0x00 );
        return;
    }
    if( s_u8BandSwitchPos1 != u8BandSwitchPos1 )
    {
        KeyboardSendKey( 0x00, sc_au8BandSwitchKeyCode1[u8BandSwitchPos1] );
        s_u8BandSwitchPos1 = u8BandSwitchPos1;
        KeyboardSendKey( 0x00, 0x00 );
        return;
    }
#endif

    // 是否有可编程按键要发送，如果有则本次不扫描
    if( KeyboardProgKeyProc() )
    {
        return;
    }

    // 扫描一遍按键
    u8KeyDownCnt = KeyboardScanOnce( au8CurScanCode, &u8FnKey );
    if( u8KeyDownCnt == 0xff )
    {   // 抖动，本次不处理，直接返回
        return;
    }

    // 发送扫描码模式？
    if( s_bSendScanKeyCode )
    {
        // 第5字节填充按键数量
        au8CurScanCode[4] = u8KeyDownCnt;
        // 第678字节填充为无线信道信息
        memcpy( au8CurScanCode+5, g_au8RfInfo, sizeof(g_au8RfInfo) );
        // 只发送前8字节
        XyRepSend( au8CurScanCode, 8 );
        // 清除自动断电计数器
        PowerOffTickCntClear();

        return;
    }

    // 能否进入关机模式
    if( u8KeyDownCnt == 0 )     // 没有按键按下
    {
        s_u8NoKeyPressCnt ++;
        if(    (s_u8NoKeyPressCnt > 10)                                 // 超过10次没有按键按下, 100ms gazell连接丢失保证能检测到
            && (g_pstProductCfg->m_u8OptByte0 & CFG_OPTBYTE_USBLOWPOWER)// 是否允许进入低功耗
            && (g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_GZL)    // 在GAZELL模式
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
            && (!(g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn))   // tp板子且小红点关闭
#endif
            && (g_pstRunstaVarl->m_u8BlPwmPtr == 0)                     // 背光打开则不进入低功耗模式
            && (g_bRfConSta)                                            // RF没有连接则不进入低功耗模式
            && (g_u16CmdSta == 0x0000)                                  // 命令状态是空闲
            && (g_pstProductCfg->m_u8DrvPinNum != 0)                    // 已被下载配置
            && (g_pstRunstaVarl->m_u8CfgProcSta == CFGPROC_STA_IDLE)    // 不在配置模式
            && (XyGzllGettxFifoPacketCount() == 0)                    ) // xygazell 发送完毕
        {
            PowerOff( PWROFF_MODE_RTC | PWROFF_MODE_GPIO );
        }
    }
    else
    {
        s_u8NoKeyPressCnt = 0;
    }

    // 按键是否有变化，有变化才处理
    if( memcmp( s_au8PreScanCode, au8CurScanCode, KEYBOARD_SCANCODE_BUFLEN ) )
    {   // 有变化，保存并处理
        memcpy( s_au8PreScanCode, au8CurScanCode, KEYBOARD_SCANCODE_BUFLEN );

        DBGTL_LOG_DEC( "\r\n\r\nu8KeyDownCnt", u8KeyDownCnt );
        DBGTL_LOG_HEX( "au8CurScanCode", au8CurScanCode, 8 );
#if BOARDTYPE_MX | BOARDTYPE_MX60
        DBGTL_LOG_HEX( "g_au8MxKeyScanSta", g_au8MxKeyScanSta, 8 );
#endif
        // 清除自动断电计数器
        PowerOffTickCntClear();

        // 处理特殊功能按键，如果有特殊功能按键，处理后返回，不发送report
        if( KeyboardParseSpecialFun( au8CurScanCode, u8KeyDownCnt, u8FnKey ) )
        {   // 是特殊功能按键，则不处理HID按键，直接返回
            return;
        }

        // 处理HID按键
        KeyboardParseHidFun( au8CurScanCode, u8KeyDownCnt, u8FnKey );
    }
    else
    {   // 按键没有变化，如果模拟鼠标位移信息不为0，则重复发送位移信息。
        if(    (s_au8MsRepSendBuf[1] != 0)
            || (s_au8MsRepSendBuf[2] != 0)
            || (s_au8MsRepSendBuf[3] != 0) )
        {
            app_sched_event_put( s_au8MsRepSendBuf, PNTDEV_EVENTSIZE_KB, PoinitDevProc );
        }
    }
}

//////////////////////////////////////////////////////////////////////////
int KeyBoardInit( void )
{
    int i;

    // 初始化IO
    DBGTL_LOG_HEX( "m_au8DrvPinTbl", g_pstProductCfg->m_au8DrvPinTbl, g_pstProductCfg->m_u8DrvPinNum );
    DBGTL_LOG_HEX( "m_au8SenPinTbl", g_pstProductCfg->m_au8SenPinTbl, g_pstProductCfg->m_u8SenPinNum);
#if BOARDTYPE_TP | BOARDTYPE_NONE | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    DrvPinInit();
    SenPinInit();
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
    if( g_pstProductCfg->m_u8FnMode == KEYBOARD_FNMODE_IO )
    {
        nrf_gpio_cfg_input( g_pstProductCfg->m_u8FnPinNumScanCode, NRF_GPIO_PIN_PULLUP );
    }
#endif
#if KEYBOARD_BANDSWITCH_ENABLE
    // 初始化波段开关感知引脚为上拉输入
    for( i=0; i<KEYBOARD_BANDSWITCH_WIDTH; i++ )
    {
        nrf_gpio_cfg_input( sc_au8BandSwitchSenPin0[i], NRF_GPIO_PIN_PULLUP );
        nrf_gpio_cfg_input( sc_au8BandSwitchSenPin1[i], NRF_GPIO_PIN_PULLUP );
    }
    // 初始化波段开关位置为无效
    s_u8BandSwitchPos0 = 0xff;
    s_u8BandSwitchPos1 = 0xff;
#endif

    // 初始化静态变量
    s_bSendScanKeyCode = false;
    s_u8ProgKeyPos     = 0;
    s_u8ProgKeyLen     = 0xff;  // 0xff表示不在发送状态
//     memset( s_au32PreSenPinSta, 0x00, sizeof(s_au32PreSenPinSta) );  // bss段，不需重复清零，加快启动速度
    memset( s_au8DebScanCode,   KEYBOARD_SCANCODE_NONE, sizeof(s_au8DebScanCode)   );
    memset( s_au8PreScanCode,   KEYBOARD_SCANCODE_NONE, sizeof(s_au8PreScanCode)   );
    s_u32DrvPinMask = 0xffffffff;
    for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
    {
        if( i < KEYBOARD_DRVSEN_MAXNUM )
        {
            s_u32DrvPinMask ^= BIT32( g_pstProductCfg->m_au8DrvPinTbl[i] );
        }
        else
        {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
            s_u32DrvPinMask ^= BIT32( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(i-KEYBOARD_DRVSEN_MAXNUM)-1] );
        }
    }
    DBGTL_LOG_HEX( "s_u32DrvPinMask", &s_u32DrvPinMask, 4 );
    // 分析层切换清除模式
    s_bKeyLayerClearMode = false;
    for( i=0; i<KEYBOARD_KEY_MAXNUM; i++ )
    {
        if( g_pstProductCfg->m_au16KeycodeTbl[i] == KEYCODE_FN_CLEAR )
        {   // 在键值表中找到一键清除，否则反转方式
            s_bKeyLayerClearMode = true;
        }
    }
    for( i=0; i<sizeof(g_pstProductCfg->m_stFnKeyTbl.m_au8KeyScanCode); i++ )
    {
        if( g_pstProductCfg->m_stFnKeyTbl.m_au16FnKeycode[i] == KEYCODE_FN_CLEAR )
        {
            s_bKeyLayerClearMode = true;
        }
    }
    for( i=0; i<sizeof(g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode); i++ )
    {
        if( g_pstProductCfg->m_stNumKeyTbl.m_au16Keycode[i] == KEYCODE_FN_CLEAR )
        {
            s_bKeyLayerClearMode = true;
        }
    }

    // Create keyboard scan timer.
    TimerTaskRegister(&s_stKeyboardTimerTCB, KeyboardTimerHandler );

    // 初始化层储存
#if DBGTL_LOG_FILE_ENABLE
    for( i=0; i < KEYCODE_LAYER_NUMS; i++ )
    {
        DBGTL_LOG_MEMDUMP8( "", FLASH_DATA_KBLAY0 + KEYCODE_LAYER_SIZE*i, 16 );
        nrf_delay_ms( 100 );
    }
#endif

    return 0;
}

void KeyBoardStart( uint32 u32Interval )
{
    KeyboardTimerHandler();
    TimerTaskStart( &s_stKeyboardTimerTCB, u32Interval );
}

void KeyBoardStop( void )
{
#if KEYBOARD_BANDSWITCH_ENABLE
    int i;

    // 初始化波段开关感知引脚为上拉输入
    for( i=0; i<KEYBOARD_BANDSWITCH_WIDTH; i++ )
    {
        nrf_gpio_cfg_input( sc_au8BandSwitchSenPin0[i], NRF_GPIO_PIN_NOPULL );
        nrf_gpio_cfg_input( sc_au8BandSwitchSenPin1[i], NRF_GPIO_PIN_NOPULL );
    }
#endif
    TimerTaskStop( &s_stKeyboardTimerTCB );
}

void KeyBoardSendBackkey( void )
{
    uint8 au8RepSendBuf[INPUT_REPORT_KB_MAX_LEN];

    memset( au8RepSendBuf, 0x00, sizeof(au8RepSendBuf) );
    switch( g_pstProductCfg->m_u8BackkeyType )
    {
    case BACKKEY_TYPE_KB:
        // 发送按键
        au8RepSendBuf[0] = g_pstProductCfg->m_au8BackeyCode[0];
        au8RepSendBuf[2] = g_pstProductCfg->m_au8BackeyCode[1];
        KeyboardKbRepSend( au8RepSendBuf );
        // 发送按键抬起
        memset( au8RepSendBuf, 0x00, sizeof(au8RepSendBuf) );
        KeyboardKbRepSend( au8RepSendBuf );
        break;

    case BACKKEY_TYPE_MM:
        // 发送按键
        KeyboardMmRepSend( g_pstProductCfg->m_au8BackeyCode );
        // 发送按键抬起
        memset( au8RepSendBuf, 0x00, sizeof(au8RepSendBuf) );
        KeyboardMmRepSend( au8RepSendBuf );
        break;

    default:
        break;
    }
}

void KeyboardSendKey( uint8 u8CtrlKey, uint8 u8KeyCode )
{
    uint8 au8RepSendBuf[INPUT_REPORT_KB_MAX_LEN];

    // 发送按键
    memset( au8RepSendBuf, 0x00, sizeof(au8RepSendBuf) );
    au8RepSendBuf[0] = u8CtrlKey;
    au8RepSendBuf[2] = u8KeyCode;
    KeyboardKbRepSend( au8RepSendBuf );
}

void KeyBoardCharWrite( uint8 u8CharVal )
{
    DBGTL_LOG_DEC( "KeyBoardCharWrite", u8CharVal )
    // tp键盘的小键盘功能。用作Fn锁定功能。
    // 如果没有用到Fn锁定功能，则NUM由主机控制，否则由键盘控制
    if( g_pstProductCfg->m_au8NumKeyScancode[0] == 0xff )
    {
        leds_event( LED_EVENT_NUM,  (u8CharVal&BIT8(0)) );
    }
    // 改变CapsLock和ScrollLock
    leds_event( LED_EVENT_CAPS, (u8CharVal&BIT8(1)) );
    leds_event( LED_EVENT_SCR,  (u8CharVal&BIT8(2)) );

#if BOARDTYPE_TP3
    if(    (g_pstProductCfg->m_u8CapPin == 0xfe)
        && (g_pstRunstaVarl->m_u8CurRadioMode == RADIO_MODE_URT) )
    {
        if( u8CharVal & BIT8(1) )
        {
            XyUartCtSendRep( "\x11", 1 );
        }
        else
        {
            XyUartCtSendRep( "\x12", 1 );
        }
    }
#endif
}

// 等待所有按键释放，只能在所有TImer停止时使用
void KeyBoardWaitAllKeyUp( void )
{
    int i;
    int iWaitCnt;
#define WAIT_CNT_MAX    5000     // 大约5s

    iWaitCnt = 0;

    // 等待释放Fn
    if( g_pstProductCfg->m_u8FnMode == KEYBOARD_FNMODE_IO )
    {
#if BOARDTYPE_TP
        while( TpGetFnSta() )
#endif
#if BOARDTYPE_NONE | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
        nrf_gpio_cfg_input( g_pstProductCfg->m_u8FnPinNumScanCode, NRF_GPIO_PIN_PULLUP );
        while( !nrf_gpio_pin_read( g_pstProductCfg->m_u8FnPinNumScanCode ) )
#endif
        {
            nrf_delay_ms( 1 );
            iWaitCnt ++;
            if( iWaitCnt > WAIT_CNT_MAX )
            {
                break;
            }
        }
    }

    // 等待矩阵按键释放
    // 配置所有驱动pin为低
    for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
    {
        if( i < KEYBOARD_DRVSEN_MAXNUM )
        {
            nrf_gpio_cfg_output( g_pstProductCfg->m_au8DrvPinTbl[i] );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_au8DrvPinTbl[i] );
        }
        else
        {   // 超出m_au8DrvPinTbl，从m_au8SenPinTbl末尾开始
            nrf_gpio_cfg_output( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(i-KEYBOARD_DRVSEN_MAXNUM)-1] );
            nrf_gpio_pin_clear ( g_pstProductCfg->m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM-(i-KEYBOARD_DRVSEN_MAXNUM)-1] );
        }
    }

    // 等待所有按键释放
    SenPinInit();
    while( SenPinRead() != 0xffffffff )
    {
        nrf_delay_ms( 1 );
        iWaitCnt ++;
        if( iWaitCnt > WAIT_CNT_MAX )
        {
            break;
        }
    }

    // 重新设置驱动pin为上拉输入
    DrvPinInit();
}

void KeyBoardSendScanKeyCodeStart( void )
{
    s_bSendScanKeyCode = true;
}

void KeyBoardSendScanKeyCodeStop( void )
{
    s_bSendScanKeyCode = false;
}

void KeyboardLayerClear( void )
{
    uint32 u32Addr0;
    uint32 u32Addr1;

    u32Addr0 = FLASH_DATA_KBLAY0;
    DBGTL_LOG_HEX( "KeyboardLayerClear", &u32Addr0, sizeof(u32Addr0) );
    u32Addr1 = FLASH_DATA_KBLAY1;
    DBGTL_LOG_HEX( "KeyboardLayerClear", &(u32Addr1), sizeof(u32Addr1) );

    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        sd_flash_erase_wait( u32Addr0 );
        sd_flash_erase_wait( u32Addr1 );
        break;

    case RADIO_MODE_GZL:
        // 停止gazell，否则无法操作flash
        nrf_gzll_disable();
        while( true == nrf_gzll_is_enabled() );
        // 擦除第一页
        nrf_nvmc_page_erase( u32Addr0 );
        // 擦除第二页
        nrf_nvmc_page_erase( u32Addr1 );
        // 使能gazell
        nrf_gzll_enable();
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );
        break;

#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        // 擦除第一页
        nrf_nvmc_page_erase( u32Addr0 );
        // 擦除第二页
        nrf_nvmc_page_erase( u32Addr1 );
        break;
#endif

    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }
}

int KeyboardLayerWrite( uint16 u16PkgIdx, uint8 *pu8KeyCodeData )
{
    uint32 u32Addr;
    uint32 au32DataBuf[16/4];

    DBGTL_LOG_DEC( "KeyboardLayerWrite", u16PkgIdx );
    u32Addr = FLASH_DATA_KBLAY0 + u16PkgIdx*16;         // 每包16字节
    if( u32Addr >= (FLASH_DATA_KBLAY0 + KEYCODE_LAYER_SIZE*KEYCODE_LAYER_NUMS) )
    {   // 地址超出范围
        return -1;
    }

    DBGTL_LOG_HEX( "KeyboardLayerWrite", &(u32Addr), sizeof(u32Addr) );
    switch( g_pstRunstaVarl->m_u8CurRadioMode )
    {
    case RADIO_MODE_BLE:
        memcpy( au32DataBuf, pu8KeyCodeData, 16 );
        sd_flash_write_wait( u32Addr, au32DataBuf, 16 );
        break;

    case RADIO_MODE_GZL:
        // 停止gazell，否则无法操作flash
        nrf_gzll_disable();
        while( true == nrf_gzll_is_enabled() );
        // 写入新数据，gazell模式下
        nrf_nvmc_write_bytes( u32Addr, pu8KeyCodeData, 16 );
        // 使能gazell
        nrf_gzll_enable();
        APP_ERROR_CHECK( nrf_gzll_get_error_code() );
        break;

#if BOARDTYPE_TP3
    case RADIO_MODE_URT:
        // 写入新数据，uart模式下
        nrf_nvmc_write_bytes( u32Addr, pu8KeyCodeData, 16 );
        break;
#endif

    default:
        APP_ERROR_HANDLER( g_pstRunstaVarl->m_u8CurRadioMode );
        break;
    }

    return 0;
}

uint8_t KeyboardProcTpBtn( uint8_t *pu8TpData )
{
    int    i;
    uint16 u16KeyCode;

    // 如果没有下载过引脚配置，则直接返回原值
    if( !CfgChkKbPinWritten() )
    {
        return *pu8TpData;
    }

    // 备份tp按钮，用于键盘扫描
    s_u8TpBtnSta = *pu8TpData;

    // 如果键码表没有配置过映射，则返回原值
    if( !memchk( (uint8 *)&(g_pstProductCfg->m_au16KeycodeTbl[KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum - 3]),
                 0xff, 6 ) )
    {
        return *pu8TpData;
    }

    // 映射转换
    *pu8TpData = 0;     // 先清零所有按钮，其它位置有定义则覆盖，否则保持原值
    for( i=0; i<3; i++ )
    {
        if( s_u8TpBtnSta & BIT8(i) )
        {   // tp按钮键值为最高端减去感知pin数量再减3
            u16KeyCode = g_pstProductCfg->m_au16KeycodeTbl[KEYBOARD_KEY_MAXNUM - g_pstProductCfg->m_u8SenPinNum - 3 + i];
            if( (u16KeyCode & 0xf000) == 0x5000 )
            {   // 键值高4bit为5，表示是指针设备。
                // bit11-bit3保留，bit2-bit0为控制按键的左移位数
                if( ((u16KeyCode&0x0300)>>8) == 0 )
                {   // 是按钮，或上原值
                    pu8TpData[0] |= u16KeyCode & 0xff;
                }
                else
                {   // 不是按钮则覆盖原值
                    pu8TpData[ (u16KeyCode&0x0300)>>8 ] = u16KeyCode & 0xff;
                }
            }
        }
    }

    return *pu8TpData;
}
