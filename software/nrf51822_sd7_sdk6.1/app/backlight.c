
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
#include "nrf_gpiote.h"
#include "nrf_delay.h"

// app_common
#include "app_util_platform.h"

// app
#include "main.h"

#if BOARDTYPE_MX | BOARDTYPE_MX60

//////////////////////////////////////////////////////////////////////////
extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

static const uint32                     sc_au32DrvPinBitList[] = { BIT32(BOARD_MX_DRVPIN_0), BIT32(BOARD_MX_DRVPIN_1), BIT32(BOARD_MX_DRVPIN_2), BIT32(BOARD_MX_DRVPIN_3),
                                                                   BIT32(BOARD_MX_DRVPIN_4), BIT32(BOARD_MX_DRVPIN_5), BIT32(BOARD_MX_DRVPIN_6), BIT32(BOARD_MX_DRVPIN_7),
                                                                   BIT32(BOARD_MX_DRVPIN_8), BIT32(BOARD_MX_DRVPIN_9), BIT32(BOARD_MX_DRVPIN_a), BIT32(BOARD_MX_DRVPIN_b),
                                                                   BIT32(BOARD_MX_DRVPIN_c), BIT32(BOARD_MX_DRVPIN_d),
#if BOARDTYPE_MX60
                                                                   BIT32(BOARD_MX_DRVPIN_e), BIT32(BOARD_MX_DRVPIN_f)
#endif
                                                                   };
static const uint32                     sc_au32DrvPinNumList[] = { BOARD_MX_DRVPIN_0, BOARD_MX_DRVPIN_1, BOARD_MX_DRVPIN_2, BOARD_MX_DRVPIN_3,
                                                                   BOARD_MX_DRVPIN_4, BOARD_MX_DRVPIN_5, BOARD_MX_DRVPIN_6, BOARD_MX_DRVPIN_7,
                                                                   BOARD_MX_DRVPIN_8, BOARD_MX_DRVPIN_9, BOARD_MX_DRVPIN_a, BOARD_MX_DRVPIN_b,
                                                                   BOARD_MX_DRVPIN_c, BOARD_MX_DRVPIN_d,
#if BOARDTYPE_MX60
                                                                   BOARD_MX_DRVPIN_e, BOARD_MX_DRVPIN_f
#endif
                                                                   };

static uint8                            s_au8LedBitMap    [BOARD_MX_DRVPIN_NUM];                        // led bitmap，0为熄灭，1为点亮
static uint8                            s_au8LedBitTimeCnt[BOARD_MX_DRVPIN_NUM][BOARD_MX_SENPIN_NUM];   // led timer，到时后对对应led bitmap取反

       uint8                            g_au8MxKeyScanSta [BOARD_MX_DRVPIN_NUM];    // 记录每个drv的sen状态，用于键盘模块判断按键状态

#if BOARDTYPE_MX
#define MX_BL_DRVPIN_BITMASK            BIT32(BOARD_MX_DRVPIN_0) | BIT32(BOARD_MX_DRVPIN_1) | BIT32(BOARD_MX_DRVPIN_2) | BIT32(BOARD_MX_DRVPIN_3) | \
                                        BIT32(BOARD_MX_DRVPIN_4) | BIT32(BOARD_MX_DRVPIN_5) | BIT32(BOARD_MX_DRVPIN_6) | BIT32(BOARD_MX_DRVPIN_7) | \
                                        BIT32(BOARD_MX_DRVPIN_8) | BIT32(BOARD_MX_DRVPIN_9) | BIT32(BOARD_MX_DRVPIN_a) | BIT32(BOARD_MX_DRVPIN_b) | \
                                        BIT32(BOARD_MX_DRVPIN_c) | BIT32(BOARD_MX_DRVPIN_d)
#endif
#if BOARDTYPE_MX60
#define MX_BL_DRVPIN_BITMASK            BIT32(BOARD_MX_DRVPIN_0) | BIT32(BOARD_MX_DRVPIN_1) | BIT32(BOARD_MX_DRVPIN_2) | BIT32(BOARD_MX_DRVPIN_3) | \
                                        BIT32(BOARD_MX_DRVPIN_4) | BIT32(BOARD_MX_DRVPIN_5) | BIT32(BOARD_MX_DRVPIN_6) | BIT32(BOARD_MX_DRVPIN_7) | \
                                        BIT32(BOARD_MX_DRVPIN_8) | BIT32(BOARD_MX_DRVPIN_9) | BIT32(BOARD_MX_DRVPIN_a) | BIT32(BOARD_MX_DRVPIN_b) | \
                                        BIT32(BOARD_MX_DRVPIN_c) | BIT32(BOARD_MX_DRVPIN_d) | BIT32(BOARD_MX_DRVPIN_e) | BIT32(BOARD_MX_DRVPIN_f)
#endif

// 扫描LED时pin配置
// 驱动pin输出高：用于扫描LED时驱动行，强输出
#define MX_BL_DRVPIN_CFG_HI             (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0H1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Disabled     << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Disconnect  << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Output        << GPIO_PIN_CNF_DIR_Pos)
// 驱动pin输出高时其它pin：设为输入无上下拉，若输出为低则会通过开关与感知pin输出高相连
#define MX_BL_DRVPIN_CFG_HI_OTHER       (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0S1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Disabled     << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Disconnect  << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Input         << GPIO_PIN_CNF_DIR_Pos)
// 感知pin输出高：用于扫描LED时不点亮，设为输入无上下拉，若正常输出高则会通过开关引致驱动pin上
#define MX_BL_SENPIN_CFG_OUT_HI         (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0S1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Disabled     << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Disconnect  << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Input         << GPIO_PIN_CNF_DIR_Pos)
// 感知pin输出低：用于扫描LED时点亮，正常输出低
#define MX_BL_SENPIN_CFG_OUT_LO         (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0S1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Disabled     << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Disconnect  << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Output        << GPIO_PIN_CNF_DIR_Pos)

// 扫描按键时pin配置
// 驱动pin输出低：用于扫描键盘，正常输出低
#define MX_BL_DRVPIN_CFG_LO             (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0S1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Disabled     << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Disconnect  << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Output        << GPIO_PIN_CNF_DIR_Pos)
// 驱动pin输出低时其它pin：设为输入上拉，当按键按下后对应感知pin为低，此时此感知pin上的其它LED会被点亮，设为上拉输入比正常输出高可较小亮度
#define MX_BL_DRVPIN_CFG_LO_OTHER       (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0S1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Pullup       << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Disconnect  << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Input         << GPIO_PIN_CNF_DIR_Pos)
// 感知Pin输入：用于扫描键盘，设为输入上拉
#define MX_BL_SENPIN_CFG_IN             (GPIO_PIN_CNF_SENSE_Disabled    << GPIO_PIN_CNF_SENSE_Pos)  \
                                      | (GPIO_PIN_CNF_DRIVE_S0S1        << GPIO_PIN_CNF_DRIVE_Pos)  \
                                      | (GPIO_PIN_CNF_PULL_Pullup       << GPIO_PIN_CNF_PULL_Pos)   \
                                      | (GPIO_PIN_CNF_INPUT_Connect     << GPIO_PIN_CNF_INPUT_Pos)  \
                                      | (GPIO_PIN_CNF_DIR_Input         << GPIO_PIN_CNF_DIR_Pos)

//////////////////////////////////////////////////////////////////////////
// 设置drv和sen全部输出高，为扫描键盘线路充电
static void mx_bl_drvsenpin_setall( void )
{
    // 为防止与之前为低的drv冲突，不可先设置sen。
    // 为防止设置所有drv为高时点亮sen为低的led，所以先设置所有sen为输入。
    NRF_GPIO->DIRCLR = SBM32( BOARD_MX_SENPIN_NUM, BOARD_MX_SENPIN_BASE );

    // 设置所有drv pin为高
    NRF_GPIO->OUTSET = MX_BL_DRVPIN_BITMASK;
    NRF_GPIO->DIRSET = MX_BL_DRVPIN_BITMASK;

    // 所有drv为高后再设置所有sen为高
    NRF_GPIO->OUTSET = SBM32( BOARD_MX_SENPIN_NUM, BOARD_MX_SENPIN_BASE );
    NRF_GPIO->DIRSET = SBM32( BOARD_MX_SENPIN_NUM, BOARD_MX_SENPIN_BASE );
}

// 扫描led时sen输出
static void mx_bl_senpin_write( uint8 u8Val )
{
    int i;

    // 先置所有sen输出寄存器为低
    NRF_GPIO->OUTCLR = SBM32( BOARD_MX_SENPIN_NUM, BOARD_MX_SENPIN_BASE );
    // 根据输出高低采用不同配置
    for( i=0; i<8; i++ )
    {
        if( u8Val & BIT8(i) )
        {   // 此位led不点亮，设为输入无上下拉
            NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+i] = MX_BL_SENPIN_CFG_OUT_HI;
        }
        else
        {   // 此位led点亮，输出低
            NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+i] = MX_BL_SENPIN_CFG_OUT_LO;
        }
    }
}
// 配置感知pin为输入，用于扫描键盘
static void mx_bl_senpin_cfg_in( void )
{   // 所有sen为输入上拉
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+0] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+1] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+2] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+3] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+4] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+5] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+6] = MX_BL_SENPIN_CFG_IN;
    NRF_GPIO->PIN_CNF[BOARD_MX_SENPIN_BASE+7] = MX_BL_SENPIN_CFG_IN;
}
// 读取感知pin，用于扫描键盘
static uint8 mx_bl_senpin_read( void )
{
    return (NRF_GPIO->IN >> BOARD_MX_SENPIN_BASE) & 0xff;
}

// 设置某个驱动pin输出高，用于扫描LED，目标pin配置为高强度输出1，其它drv设为输入无上下拉
static void mx_bl_drvpin_set( uint8 u8PinDrvNum )
{
    // 设置目标pin为高，其它pin会被设为输入，所以不用置低
    NRF_GPIO->OUTSET = sc_au32DrvPinBitList[u8PinDrvNum];
    // 配置为输入无上下拉
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_0] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_1] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_2] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_3] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_4] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_5] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_6] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_7] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_8] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_9] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_a] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_b] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_c] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_d] = MX_BL_DRVPIN_CFG_HI_OTHER;
#if BOARDTYPE_MX60
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_e] = MX_BL_DRVPIN_CFG_HI_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_f] = MX_BL_DRVPIN_CFG_HI_OTHER;
#endif
    // 目标引脚配置为强力输出
    NRF_GPIO->PIN_CNF[ sc_au32DrvPinNumList[u8PinDrvNum] ]  = MX_BL_DRVPIN_CFG_HI;
}
// 设置某个驱动pin为低，用于扫描键盘，其它drv设为输入上拉
static void mx_bl_drvpin_clr( uint8 u8PinDrvNum )
{
    // 目标pin设置为低，其它pin会被设为输入，所以不用置高
    NRF_GPIO->OUTCLR = sc_au32DrvPinBitList[u8PinDrvNum];
    // 配置为输入上拉
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_0] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_1] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_2] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_3] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_4] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_5] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_6] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_7] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_8] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_9] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_a] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_b] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_c] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_d] = MX_BL_DRVPIN_CFG_LO_OTHER;
#if BOARDTYPE_MX60
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_e] = MX_BL_DRVPIN_CFG_LO_OTHER;
    NRF_GPIO->PIN_CNF[BOARD_MX_DRVPIN_f] = MX_BL_DRVPIN_CFG_LO_OTHER;
#endif
    // 目标引脚配置为标准输出
    NRF_GPIO->PIN_CNF[ sc_au32DrvPinNumList[u8PinDrvNum] ]  = MX_BL_DRVPIN_CFG_LO;
}

//////////////////////////////////////////////////////////////////////////
// 置高一位led bitmap(点亮)，并设置该位timer
static void mx_bl_ledbit_set( uint8 u8Pos, uint8 u8Time10ms )
{   // pos高4位为sen号，低4位为drv号
    s_au8LedBitMap[u8Pos&0x0f] |= BIT8( u8Pos >> 4 );
    s_au8LedBitTimeCnt[u8Pos&0x0f][u8Pos >> 4] = u8Time10ms;
}
// 置低一位led bitmap(熄灭)，并设置该位timer
static void mx_bl_ledbit_clr( uint8 u8Pos, uint8 u8Time10ms )
{   // pos高4位为sen号，低4位为drv号
    s_au8LedBitMap[u8Pos&0x0f] &= ~BIT8( u8Pos >> 4 );
    s_au8LedBitTimeCnt[u8Pos&0x0f][u8Pos >> 4] = u8Time10ms;
}

//////////////////////////////////////////////////////////////////////////
void TIMER2_IRQHandler( void )
{
static uint32 s_u32IntCnt = 0;

    NRF_TIMER2->EVENTS_COMPARE[0] = 0;

    // 扫描按键。
    mx_bl_drvsenpin_setall();                               // 所有pin输出高
    nrf_delay_us(5);                                        // 充电
    mx_bl_senpin_cfg_in();                                  // sen设为输入
    mx_bl_drvpin_clr( s_u32IntCnt );                        // 拉低一个drv
    nrf_delay_us(5);                                        // for stable
    g_au8MxKeyScanSta[s_u32IntCnt] = mx_bl_senpin_read();   // 读取本次扫描结果

    // 输出LED。
    mx_bl_drvpin_set( s_u32IntCnt );                        // 置高一个drv
    mx_bl_senpin_write( ~s_au8LedBitMap[s_u32IntCnt] );     // sen输出本次led状态，sen为低点亮，所以取反

    // next drv pin
    s_u32IntCnt ++;
    s_u32IntCnt %= BOARD_MX_DRVPIN_NUM;
}

//////////////////////////////////////////////////////////////////////////
void mx_bl_init( void )
{
    // 初始化扫描状态
    memset( g_au8MxKeyScanSta, 0xff, sizeof(g_au8MxKeyScanSta) );

    // 默认全部熄灭
//     memset( s_au8LedBitMap,     0x00, sizeof(s_au8LedBitMap)     );
//     memset( s_au8LedBitTimeCnt, 0x00, sizeof(s_au8LedBitTimeCnt) );

    // 配置TIMER2，定时产生中断扫描键盘
    NRF_TIMER2->MODE        = TIMER_MODE_MODE_Timer;
    NRF_TIMER2->BITMODE     = TIMER_BITMODE_BITMODE_08Bit << TIMER_BITMODE_BITMODE_Pos;
    NRF_TIMER2->SHORTS      = TIMER_SHORTS_COMPARE0_CLEAR_Enabled << TIMER_SHORTS_COMPARE0_CLEAR_Pos;   // 比较器0清零
    NRF_TIMER2->PRESCALER   = 10;           // 8bit模式，1024分频，16MHz/1024 = 15,625Hz
    // Clears the timer, sets it to 0.
    NRF_TIMER2->TASKS_CLEAR = 1;
    // Load the initial values to TIMER2 CC registers.
    NRF_TIMER2->CC[0] = 15625 / (BOARD_MX_DRVPIN_NUM*40);   // 完整扫描一遍键盘频率40Hz
    // Start the timer.
    NRF_TIMER2->TASKS_START = 1;

    // 允许比较器0中断
    NRF_TIMER2->INTENSET = (TIMER_INTENSET_COMPARE0_Enabled << TIMER_INTENSET_COMPARE0_Pos);

    // 打开NVIC中的timer2中断
    NVIC_SetPriority(TIMER2_IRQn, APP_IRQ_PRIORITY_HIGH);
    NVIC_EnableIRQ  (TIMER2_IRQn);
}

void mx_bl_deinit( void )
{   // 关闭timer即可
    NRF_TIMER2->TASKS_STOP = 1;
    NVIC_DisableIRQ(TIMER2_IRQn);
    // 全部输出高，防止LED点亮。唤醒配置在电源模块中配置。
    mx_bl_drvsenpin_setall();
}

void mx_bl_set( uint8 u8Light )
{
    if( u8Light == 0 )
    {   // LED全关
        memset( s_au8LedBitMap, 0x00, sizeof(s_au8LedBitMap) );
    }
    else
    {   // LED全开
        memset( s_au8LedBitMap, 0xff, sizeof(s_au8LedBitMap) );
    }

    // 清除所有led timer，防止正在计时的timer到时后取反
    memset( s_au8LedBitTimeCnt, 0x00, sizeof(s_au8LedBitTimeCnt) );
}

// 处理键盘模块发来的扫描码，目前的功能是点亮或熄灭该按键的led 100个键盘tick
void mx_bl_proc_keyscancode( uint8 u8Keyscancode )
{
    if( g_pstProductCfg->m_au8BlPwmTbl[g_pstRunstaVarl->m_u8BlPwmPtr] == 0 )
    {   // 当前背光灭，点亮该led 100个tick
        mx_bl_ledbit_set( u8Keyscancode, 100 );
    }
    else
    {   // 当前背光亮，熄灭该led 100个tick
        mx_bl_ledbit_clr( u8Keyscancode, 100 );
    }
}

void mx_bl_led_timer( void )
{
    int iDrv, iSen;

    // 对每个不为0的led timer减一，减到0后对该led状态取反。
    for( iDrv=0; iDrv<BOARD_MX_DRVPIN_NUM; iDrv++ )
    {
        for( iSen=0; iSen<BOARD_MX_SENPIN_NUM; iSen++ )
        {
            if( s_au8LedBitTimeCnt[iDrv][iSen] != 0 )
            {
                s_au8LedBitTimeCnt[iDrv][iSen] --;
                if( s_au8LedBitTimeCnt[iDrv][iSen] == 0 )
                {
                    s_au8LedBitMap[iDrv] ^= BIT8( iSen );
                }
            }
        }
    }
}

#endif
