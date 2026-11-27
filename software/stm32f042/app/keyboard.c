
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"

#include "main.h"
#include "hids.h"
#include "app_error.h"
#include "app_util.h"
#include "app_scheduler.h"

//////////////////////////////////////////////////////////////////////////

#define KEYBOARD_SCANCODE_BUFLEN        16

#define KEYBOARD_SCANCODE_NONE          0xfd
#define KEYBOARD_SCANCODE_FN            0xfe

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

static uint32 s_au32PreSenPinSta[KEYBOARD_DRVSEN_MAXNUM+KEYBOARD_DRVSEN_MAXNUM];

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

//////////////////////////////////////////////////////////////////////////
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
    if( g_pstProductCfg->m_au8NumKeyScancode[0] == 0xff )
    {
        for( i=0; i<sizeof(g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode); i++ )
        {
            if( u8KeyScanCode == g_pstProductCfg->m_stNumKeyTbl.m_au8KeyScanCode[i] )
            {
                *pu16FnKeyCode = g_pstProductCfg->m_stNumKeyTbl.m_au16Keycode[i];
                return;
            }
        }
    }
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
    if( pu8KbRep[2] == Keyboard_Spacebar )
    {
        if( g_pstProductCfg->m_u8CapPin == 0xff )
        {   // 其它键盘
//             gpio_cfg_output( 31 );  // SWDIO
//             gpio_pin_clear ( 31 );
            gpio_cfg_output( 32 );  // SWDCLK
            gpio_pin_clear ( 32 );
        }
        else
        {   // 其他键盘
            gpio_cfg_input( 31 );  // SWDIO
            gpio_cfg_input( 32 );  // SWDCLK
        }
    }

    XyGzllKbSendRep( pu8KbRep );
}

static void KeyboardMmRepSend( uint8 *pu8MmRep )
{
    XyGzllMmSendRep( pu8MmRep );
}

//////////////////////////////////////////////////////////////////////////

void SenPinInit( void )
{
    int i;

    for( i=0; i<g_pstProductCfg->m_u8SenPinNum; i++ )
    {
        gpio_cfg_input( g_pstProductCfg->m_au8SenPinTbl[i] );
    }
}

static uint32 SenPinRead( void )
{
    int i;
    uint32 u32Ret;

    u32Ret = 0xffffffff;
    for( i=0; i<g_pstProductCfg->m_u8SenPinNum; i++ )
    {
        if( !gpio_pin_read( g_pstProductCfg->m_au8SenPinTbl[i] ) )
        {
            u32Ret &= ~BIT32( i );
        }
    }

    return u32Ret;
}

void DrvPinInit( void )
{
    int i;

    for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
    {
        gpio_cfg_input( g_pstProductCfg->m_au8DrvPinTbl[i] );
    }
}

static uint32 DrvPinRead( void )
{
    int i;
    uint32 u32Ret;

    u32Ret = 0xffffffff;
    for( i=0; i<g_pstProductCfg->m_u8DrvPinNum; i++ )
    {
        if( !gpio_pin_read( g_pstProductCfg->m_au8DrvPinTbl[i] ) )
        {
            u32Ret &= ~BIT32( i );
        }
    }

    return u32Ret;
}

// 依次驱动drvpin为低，读取其它drvpin判断是否有冲突
static uint8 DrvPinScan( void )
{
static uint8  s_u8CurDrvPin = 0;
       uint32 u32CurDrvPinNum;
       uint32 u32DrvRead;

    // 将先前扫描的pin置高，等待20us，然后配成上拉输入
    u32CurDrvPinNum = g_pstProductCfg->m_au8DrvPinTbl[s_u8CurDrvPin];
    gpio_pin_set  ( u32CurDrvPinNum );
    sw_delay_us( 20 );
    gpio_cfg_input( u32CurDrvPinNum );

    // 下一驱动pin
    s_u8CurDrvPin ++;
    if( s_u8CurDrvPin >= g_pstProductCfg->m_u8DrvPinNum )
    {
        s_u8CurDrvPin = 0;
    }
    u32CurDrvPinNum = g_pstProductCfg->m_au8DrvPinTbl[s_u8CurDrvPin];

    // 当前驱动pin置低
    gpio_cfg_output( u32CurDrvPinNum );
    gpio_pin_clear ( u32CurDrvPinNum );

    // 等待10us，读取驱动pin，除当前扫描pin外其余应全部为高，否则说明有按键冲突
    sw_delay_us( 10 );
    u32DrvRead = DrvPinRead() | BIT32(u32CurDrvPinNum);
    if( u32DrvRead != 0xffffffff )
    {   // 有按键冲突，再次检测
        sw_delay_us( 10 );
        u32DrvRead = DrvPinRead() | BIT32(s_u8CurDrvPin);
        if( u32DrvRead != 0xffffffff )
        {   // 确定有按键冲突，置冲突标志位，低7位为当前扫描pin序号
            return s_u8CurDrvPin | 0x80;
        }
    }

    // 没有按键冲突，返回当前扫描pin序号
    return s_u8CurDrvPin;
}

// 扫描一遍按键，返回按键数量(包括Fn)，无效返回0xff
static uint8 KeyboardScanOnce( uint8 *pau8ScanCode, uint8 *pu8FnKey )
{
    int i, j;
    uint32 u32SenDat;
    uint8  u8KeyScanCodePtr;
    uint8  u8DrvPin;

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

    // 判断Fn键
    *pu8FnKey = 0;
    // 由配置文件Fn配置字段指定方法判断Fn
    switch( g_pstProductCfg->m_u8FnMode )
    {
    case KEYBOARD_FNMODE_NONE:
        break;

    case KEYBOARD_FNMODE_IO:
        *pu8FnKey = !gpio_pin_read( g_pstProductCfg->m_u8FnPinNumScanCode );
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
    if( g_pstProductCfg->m_u8OptByte1 & CFG_OPTBYTE_TPSWAPFNCTRL )
    {   // 交换Fn和LCTRL
        u8DrvPin  = *pu8FnKey;  // 用u8DrvPin保存原始Fn状态
        // 寻找LCTRL扫描码0x1e
        *pu8FnKey = 0;          // 预先清除Fn状态
        for( i=0; i<KEYBOARD_SCANCODE_BUFLEN; i++ )
        {
            if( pau8ScanCode[i] == 0x1e )
            {   // 找到LCTRL，将后面的数据向前移动
                memcpy( &(pau8ScanCode[i]), &(pau8ScanCode[i+1]), KEYBOARD_SCANCODE_BUFLEN-i-1 );
                pau8ScanCode[KEYBOARD_SCANCODE_BUFLEN-1] = KEYBOARD_SCANCODE_NONE;
                u8KeyScanCodePtr --;    // 提出Fn，按键数量减一
                *pu8FnKey = 1;
                break;
            }
        }
        // Fn按下则填充LCTRL扫描码0x1e
        if( u8DrvPin )
        {
            pau8ScanCode[u8KeyScanCodePtr] = 0x1e;
            u8KeyScanCodePtr ++;
        }
    }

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

    // 切换小红点状态
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8TpPwrCtrlKeyScancode, 2 ) )
    {
        // 切换小红点状态
        g_pstRunstaVarl->m_u8RunSta0 ^= CFG_RUNSTA_TpPwrOn;
        if( g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_TpPwrOn )
        {
            leds_event( LED_EVENT_TPDOWN, 0 );
            TrackPointRestart();
        }
        else
        {
            leds_event( LED_EVENT_TPDOWN, 1 );
            TrackPointPwrOff();
        }
        return true;
    }

    // Think Pad小键盘功能。可用作Fn锁定功能。
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8NumKeyScancode, 2 ) )
    {
        g_pstRunstaVarl->m_u8RunSta0 ^= CFG_RUNSTA_NumKeyEna;
        leds_event( LED_EVENT_NUM, g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_NumKeyEna );
        return true;
    }

    // win键禁止功能
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8WinkeyDisKeyScancode, 2 ) )
    {
        g_pstRunstaVarl->m_u8RunSta0 ^= CFG_RUNSTA_WinkeyDisable;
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
        led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
        return true;
    }
    // 背光变暗
    if( !memcmp( pu8ScanCode, g_pstProductCfg->m_au8BlDnKeyScancode, 2 ) )
    {
        if( g_pstRunstaVarl->m_u8BlPwmPtr > 0 )
        {
            g_pstRunstaVarl->m_u8BlPwmPtr --;
        }
        // 设置新值
        led_bl_set( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] );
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

            // 清除层切换？
            if( u16KeyCode == KEYCODE_FN_CLEAR )
            {   // 切换回默认键值表
                g_pstRunstaVarl->m_u8CurKeyCodelayer = 0x00;
                pu16KeyCodeLayerPtr = g_pstProductCfg->m_au16KeycodeTbl;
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
                    }
                    else
                    {   // 一键清除模式，或切换至新层
                        g_pstRunstaVarl->m_u8CurKeyCodelayer = u16KeyCode & 0xff;
                        pu16KeyCodeLayerPtr  = (uint16 *)FLASH_DATA_KBLAY0;                                 // 层在flash中的基地址
                        pu16KeyCodeLayerPtr += KEYCODE_LAYER_KEYCNT * (u16KeyCode - KEYCODE_FN0_LOCK);      // 计算偏移
                    }
                }
                else
                {   // 非锁定层按键
                    pu16KeyCodeLayerPtr  = (uint16 *)FLASH_DATA_KBLAY0;                                 // 层在flash中的基地址
                    pu16KeyCodeLayerPtr += KEYCODE_LAYER_KEYCNT * (u16KeyCode - KEYCODE_FN0);           // 计算偏移
                }
            }
        }
    }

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
                KeyboardToKeypad( u8ScanKeyCode, &u16KeyCode );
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

        // 发送hid报文
        KeyboardKbRepSend( au8KbRepSendBuf );
    }
    if( bMmPressed || s_bPreMmPressed )
    {
        s_bPreMmPressed = bMmPressed;
        // 发送hid报文
        KeyboardMmRepSend( au8MmRepSendBuf );
    }
}

//////////////////////////////////////////////////////////////////////////
void KeyboardTimerHandler( void )
{
    uint8 u8FnKey;
    uint8 u8KeyDownCnt;
    uint8 au8CurScanCode[KEYBOARD_SCANCODE_BUFLEN];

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
        // 只发送前8字节
        XyGzllXySendRep( au8CurScanCode, 8 );

        return;
    }

    // 按键是否有变化，有变化才处理
    if( memcmp( s_au8PreScanCode, au8CurScanCode, KEYBOARD_SCANCODE_BUFLEN ) )
    {   // 有变化，保存并处理
        memcpy( s_au8PreScanCode, au8CurScanCode, KEYBOARD_SCANCODE_BUFLEN );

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
    DrvPinInit();
    SenPinInit();
    if( g_pstProductCfg->m_u8FnMode == KEYBOARD_FNMODE_IO )
    {
        gpio_cfg_input( g_pstProductCfg->m_u8FnPinNumScanCode );
    }

    leds_event( LED_EVENT_NUM, g_pstRunstaVarl->m_u8RunSta0 & CFG_RUNSTA_NumKeyEna );

    // 初始化静态变量
    s_bSendScanKeyCode = false;
    s_u8ProgKeyPos     = 0;
    s_u8ProgKeyLen     = 0xff;  // 0xff表示不在发送状态
//     memset( s_au32PreSenPinSta, 0x00, sizeof(s_au32PreSenPinSta) );  // bss段，不需重复清零，加快启动速度
    memset( s_au8DebScanCode,   KEYBOARD_SCANCODE_NONE, sizeof(s_au8DebScanCode)   );
    memset( s_au8PreScanCode,   KEYBOARD_SCANCODE_NONE, sizeof(s_au8PreScanCode)   );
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

    return 0;
}

void KeyBoardStart( uint32 u32Interval )
{
    KeyboardTimerHandler();
    TimerTaskStart( &s_stKeyboardTimerTCB, u32Interval );
}

void KeyBoardStop( void )
{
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
    // tp键盘的小键盘功能。用作Fn锁定功能。
    // 如果没有用到Fn锁定功能，则NUM由主机控制，否则由键盘控制
    if( g_pstProductCfg->m_au8NumKeyScancode[0] == 0xff )
    {
        leds_event( LED_EVENT_NUM,  (u8CharVal&BIT8(0)) );
    }
    // 改变CapsLock和ScrollLock
    leds_event( LED_EVENT_CAPS, (u8CharVal&BIT8(1)) );
    leds_event( LED_EVENT_SCR,  (u8CharVal&BIT8(2)) );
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
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;
    uint32 u32Addr0;
    uint32 u32Addr1;

    u32Addr0 = FLASH_DATA_KBLAY0;
    u32Addr1 = FLASH_DATA_KBLAY1;

    HAL_FLASH_Unlock();

    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = u32Addr0;
    EraseInitStruct.NbPages     = 1;
    HAL_FLASHEx_Erase( &EraseInitStruct, &SectorError );

    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = u32Addr1;
    EraseInitStruct.NbPages     = 1;
    HAL_FLASHEx_Erase( &EraseInitStruct, &SectorError );

    HAL_FLASH_Lock(); 
}

int KeyboardLayerWrite( uint16 u16PkgIdx, uint8 *pu8KeyCodeData )
{
    uint32 u32Addr;
    uint32 au32DataBuf[16/4];
    int    i;

    u32Addr = FLASH_DATA_KBLAY0 + u16PkgIdx*16;         // 每包16字节
    if( u32Addr >= (FLASH_DATA_KBLAY0 + KEYCODE_LAYER_SIZE*KEYCODE_LAYER_NUMS) )
    {   // 地址超出范围
        return -1;
    }
    memcpy( au32DataBuf, pu8KeyCodeData, 16 );

    HAL_FLASH_Unlock();
    for( i=0; i<16/4; i++ )
    {
        HAL_FLASH_Program( FLASH_TYPEPROGRAM_WORD, u32Addr+i*4, au32DataBuf[i] );
    }
    HAL_FLASH_Lock(); 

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
