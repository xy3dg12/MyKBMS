
#ifndef MAIN_H
#define MAIN_H

//////////////////////////////////// 定义板子类型 //////////////////////////////////////
#if (BOARDTYPE_NONE + BOARDTYPE_TP + BOARDTYPE_TP2 + BOARDTYPE_MX + BOARDTYPE_MX60 + BOARDTYPE_MX602 + BOARDTYPE_TP3) ==0
//#define BOARDTYPE_TP        1
//#define BOARDTYPE_NONE      1
//#define BOARDTYPE_MX        1
//#define BOARDTYPE_MX60      1
//#define BOARDTYPE_TP2       1
//#define BOARDTYPE_MX602     1
#define BOARDTYPE_TP3       1
#endif

#ifndef BOARDTYPE_TP
#ifndef BOARDTYPE_NONE
#ifndef BOARDTYPE_MX
#ifndef BOARDTYPE_MX60
#ifndef BOARDTYPE_TP2
#ifndef BOARDTYPE_MX602
#ifndef BOARDTYPE_TP3
#error "BOARDTYPE not define !!!"
#endif
#endif
#endif
#endif
#endif
#endif
#endif

#if (BOARDTYPE_NONE + BOARDTYPE_TP + BOARDTYPE_TP2 + BOARDTYPE_MX + BOARDTYPE_MX60 + BOARDTYPE_MX602 + BOARDTYPE_TP3) > 1
#error "BOARDTYPE redefinition."
#endif

//////////////////////////////////// 根据板子类型定义引脚 //////////////////////////////////////

// 9 linkinfo mx;    20 tp;     12 numpad

// tp板子
#if BOARDTYPE_TP
#define UART_TX_PIN_NUMBER              20
#define UART_RX_PIN_NUMBER              0xff

#define LED_NUMCAP_PIN                  22
#define LED_CAP_PIN                     0xff
#define LED_SCR_PIN                     0xff
#define LED_STATE_PIN                   21

#define CHG_STATE_PIN                   21

#define POWER_CONTROL_PIN               19

#define TP_CLK_PIN_NUM                  24
#define TP_DAT_PIN_NUM                  23
#define TP_PW_PIN_NUM                   20
#define ST_RX_PIN_NUM                   24
#define ST_TX_PIN_NUM                   23
#endif

// 二代tp板子
#if BOARDTYPE_TP2
#define UART_TX_PIN_NUMBER              20
#define UART_RX_PIN_NUMBER              0xff

#define LED_NUMCAP_PIN                  22
#define LED_CAP_PIN                     0xff
#define LED_SCR_PIN                     0xff
#define LED_STATE_PIN                   21

#define CHG_STATE_PIN                   21

#define TP_CLK_PIN_NUM                  24
#define TP_DAT_PIN_NUM                  23
#define TP_PW_PIN_NUM                   20
#endif

// 三代tp板子
#if BOARDTYPE_TP3
#define UART_TX_PIN_NUMBER              19
#define UART_RX_PIN_NUMBER              19
#define UART_TRX_PIN_NUMBER             19

#define LED_NUMCAP_PIN                  22
#define LED_CAP_PIN                     0xff
#define LED_SCR_PIN                     0xff
#define LED_STATE_PIN                   21

#define CHG_STATE_PIN                   21

#define TP_CLK_PIN_NUM                  24
#define TP_DAT_PIN_NUM                  23
#define TP_PW_PIN_NUM                   20
#endif

// none板子
#if BOARDTYPE_NONE
#define UART_TX_PIN_NUMBER              9 //12
#define UART_RX_PIN_NUMBER              11
#define UART_BAUDRATE_BAUDRATE_DEBUG    UART_BAUDRATE_BAUDRATE_Baud115200

#define LED_NUMCAP_PIN                  22
#define LED_CAP_PIN                     21
#define LED_SCR_PIN                     0xff

#define CHG_STATE_PIN                   0xff
#endif

// mx板子
#if BOARDTYPE_MX
#define UART_TX_PIN_NUMBER              9
#define UART_RX_PIN_NUMBER              0xff

#define LED_NUMCAP_PIN                  1
#define LED_CAP_PIN                     0
#define LED_SCR_PIN                     30

#define CHG_STATE_PIN                   11

#define TP_CLK_PIN_NUM                  8
#define TP_DAT_PIN_NUM                  7
#define TP_PW_PIN_NUM                   6

#define BOARD_MX_DRVPIN_NUM             14
#define BOARD_MX_SENPIN_NUM             8

#define BOARD_MX_SENPIN_BASE            13

#define BOARD_MX_DRVPIN_0               12
#define BOARD_MX_DRVPIN_1               21
#define BOARD_MX_DRVPIN_2               22
#define BOARD_MX_DRVPIN_3               23
#define BOARD_MX_DRVPIN_4               24
#define BOARD_MX_DRVPIN_5               25
#define BOARD_MX_DRVPIN_6               26
#define BOARD_MX_DRVPIN_7               27
#define BOARD_MX_DRVPIN_8               28
#define BOARD_MX_DRVPIN_9               29
#define BOARD_MX_DRVPIN_a               2
#define BOARD_MX_DRVPIN_b               3
#define BOARD_MX_DRVPIN_c               4
#define BOARD_MX_DRVPIN_d               5
#endif

// mx60板子
#if BOARDTYPE_MX60 | BOARDTYPE_MX602
#define UART_TX_PIN_NUMBER              0xff
#define UART_RX_PIN_NUMBER              0xff

#define LED_NUMCAP_PIN                  15
#define LED_CAP_PIN                     14
#define LED_SCR_PIN                     0xff

#define CHG_STATE_PIN                   20

#define TP_CLK_PIN_NUM                  7
#define TP_DAT_PIN_NUM                  6
#define TP_PW_PIN_NUM                   5

#define BOARD_MX_DRVPIN_NUM             16
#define BOARD_MX_SENPIN_NUM             8

#define BOARD_MX_SENPIN_BASE            22

#define BOARD_MX_DRVPIN_0               17
#define BOARD_MX_DRVPIN_1               16
#define BOARD_MX_DRVPIN_2               21
#define BOARD_MX_DRVPIN_3               30
#define BOARD_MX_DRVPIN_4               0
#define BOARD_MX_DRVPIN_5               1
#define BOARD_MX_DRVPIN_6               2
#define BOARD_MX_DRVPIN_7               3
#define BOARD_MX_DRVPIN_8               4
#define BOARD_MX_DRVPIN_9               9
#define BOARD_MX_DRVPIN_a               10
#define BOARD_MX_DRVPIN_b               11
#define BOARD_MX_DRVPIN_c               12
#define BOARD_MX_DRVPIN_d               13
#define BOARD_MX_DRVPIN_e               18
#define BOARD_MX_DRVPIN_f               19
#endif

// 共用
// 不打印trace，则定义uart tx为空脚
#if !DBGTL_LOG_FILE_ENABLE

#undef  UART_TX_PIN_NUMBER
#define UART_TX_PIN_NUMBER              0xff

#undef  UART_RX_PIN_NUMBER
#define UART_RX_PIN_NUMBER              0xff

#endif

// 用于重启引脚，芯片没有引出
#define SYSOFF_RESTART_PIN_NUM          31


#if 0
#include "nrf_gpio.h"
#define DBGPIN_NUM                      19
#define DBGPIN_INIT()                   nrf_gpio_cfg_output( DBGPIN_NUM )
#define DBGPIN_SET()                    nrf_gpio_pin_set( DBGPIN_NUM )
#define DBGPIN_CLEAR()                  nrf_gpio_pin_clear( DBGPIN_NUM )
#define DBGPIN_TOGGLE()                 nrf_gpio_pin_toggle( DBGPIN_NUM )
#define DBGPIN_PULSE( us )              do { nrf_gpio_pin_toggle( DBGPIN_NUM );     \
                                             nrf_delay_us( us );                    \
                                             nrf_gpio_pin_toggle( DBGPIN_NUM );     \
                                             nrf_delay_us( 100 );                   \
                                            } while(0)
#else
#define DBGPIN_INIT()
#define DBGPIN_SET()
#define DBGPIN_CLEAR()
#define DBGPIN_TOGGLE()
#define DBGPIN_PULSE( us )
#endif

//////////////////////////////////// 其它宏定义和配置结构体 //////////////////////////////////////
#define SCHED_MAX_EVENT_DATA_SIZE       20                                          /**< Maximum size of scheduler events. */
#define SCHED_QUEUE_SIZE                32                                          /**< Maximum number of events in the scheduler queue. */

#define IMG_IMT_ADDR                    0x1c        // image type
#define IMG_BVR_ADDR                    0x1c        // boot version
#define IMG_BDT_ADDR                    0x20        // board type
#define IMG_CRC_ADDR                    0x24        // image crc
#define IMG_LEN_ADDR                    0x28        // image len

#define IMG_TYPE_APP                    0x12345678
#define IMG_TYPE_BOOTUPDATE             0x87654321

#define FLASH_APP_START                 0x00016000
#define FLASH_DATA_START                0x00036000
#define FLASH_BOOT_START                0x00038000

#define FLASH_APP_LEN_MAX               (FLASH_DATA_START - FLASH_APP_START)
#define FLASH_PAGE_SIZE                 1024

#define FLASH_DATA_SYSCFG               (FLASH_DATA_START + 1024 * 0)
#define FLASH_DATA_KBLAY0               (FLASH_DATA_START + 1024 * 1)
#define FLASH_DATA_KBLAY1               (FLASH_DATA_START + 1024 * 2)
#define FLASH_DATA_BTPAIR               (FLASH_DATA_START + 1024 * 3)

#define XYGAZELL_AES_KEY                "xy3dg12xy3dg12xy"

#define RADIO_RFCH_CLEAR_NONE           0
#define RADIO_RFCH_CLEAR_CRU            1
#define RADIO_RFCH_CLEAR_ALL            2

#define RFPAIRSTA_PAIRED                0x80
#define RFPAIRSTA_UNPAIRED              0x00

// 配置结构体。保存在flash中，上电重启读取保存在高端ram。软件重启则直接使用高端ram中的。
typedef struct
{
//////////////////////////////////////////////////////////////////////////
// 初始版本
// #define CFG_VERSION     0x01
// 增加选项：禁止STA闪烁，交换Fn和LCTRL
// 电池检测引脚改为检测电压，键码标由196个改为192个
// #define CFG_VERSION     0x02
// 增加MX60板子，增加红点开关特殊功能扫描码
// #define CFG_VERSION     0x03
// 配置版本和硬件板子型号前移，增加引脚配置文件版本
// 增加选项蓝牙配对码和特定按键开机
// 增加特定按键关机特殊功能扫描码
#define CFG_VERSION     0x04
    uint8           m_u8CfgVer;                     // 配置结构体版本
#define BOARDTYPECODE_NODEF     0
#define BOARDTYPECODE_TP        1
#define BOARDTYPECODE_NONE      2
#define BOARDTYPECODE_MX        3
#define BOARDTYPECODE_MX60      4
#define BOARDTYPECODE_TP2       5
#define BOARDTYPECODE_MX602     6
#define BOARDTYPECODE_TP3       7
    uint8           m_u8BoardTypeCode;              // 硬件板子型号

    // 功能参数配置，由配置软件获得
    uint16          m_u16PwrOffTicks;               // 自动关机时间
    uint16          m_u16TpPwrOffTicks;             // TP自动关机时间

    uint16          m_u16TpBaudrate;                // trackpoint 波特率

     int8           m_i8WheelSpeed;                 // 滚轮速度
    uint8           m_u8TpMoveSpeed;                // trackpoint移动速度

#define CFG_OPTBYTE_TpWheelEnable       BIT8(0)     // tp中键模拟滚轮
#define CFG_OPTBYTE_TpMkBackspace       BIT8(1)     // tp中键双击模拟Backspace
#define CFG_OPTBYTE_MsMkBackspace       BIT8(2)     // 鼠标中键模拟backspace
#define CFG_OPTBYTE_KeepLedOnSysoff     BIT8(3)     // 进入SYSOFF待机后是否保留LED状态
#define CFG_OPTBYTE_WinkeyDisable       BIT8(4)     // win键禁止
#define CFG_OPTBYTE_TpPwrOnPwrUp        BIT8(5)     // 上电时默认的tp电源状态
#define CFG_OPTBYTE_TpInvXY             BIT8(6)     // MX键盘小红点可能倒置，需要对XY取反
#define CFG_OPTBYTE_USBLOWPOWER         BIT8(7)     // USB接收器模式下无按键是否进入低功耗状态
    uint8           m_u8OptByte0;
#define CFG_OPTBYTE_STALEDNOFLASH       BIT8(0)     // 禁止正常模式下STA闪烁
#define CFG_OPTBYTE_STALEDOFF           BIT8(1)     // STA不闪烁时长灭
#define CFG_OPTBYTE_TPSWAPFNCTRL        BIT8(2)     // THINKPAD键盘交换Fn和LCTRL
#define CFG_OPTBYTE_BlePairCode         BIT8(3)     // 蓝牙配对码(Win7下CSR协议栈需要)
#define CFG_OPTBYTE_SPECKEYONONLY       BIT8(4)     // 只能由特定按键唤醒
    uint8           m_u8OptByte1;

    char            m_acBleName[16];                // 蓝牙名称

#define RADIO_MODE_BLE      1
#define RADIO_MODE_GZL      2
#if BOARDTYPE_TP3
#define RADIO_MODE_URT      3
#endif
    uint8           m_u8RadioMode;                  // 无线模式, 蓝牙或Gazell
#define RADIO_RFCH_NUM      4
#define RADIO_BTCFGCH_NUM   4                       // 蓝牙配置模式信道号
#define RADIO_BTBOOTCH_NUM  5                       // 蓝牙BOOT模式信道号
#define GZLL_ADDR_LEN       5
    uint8           m_u8RadioCentralNum;            // 上电默认链接哪台主机
    uint8           m_au8DongleAddrList[RADIO_RFCH_NUM][GZLL_ADDR_LEN];      // 4个dongle，每个地址5字节

    uint8           m_au8Pad0[2];                   // 填充，使结构体保持1024字节和对齐

//////////////////////////////////////////////////////////////////////////
    // 板子参数配置，由配置文件获得

    // 引脚配置
    uint8           m_u8NumCapPin;                  // Num和Cap驱动引脚
    uint8           m_u8CapPin;                     // Cap驱动引脚，0xff表示无此功能
    uint8           m_u8ScrPin;                     // Scr驱动引脚，0xff表示无此功能

    uint8           m_u8BatLowVolt;                 // 原电池电量低检测引脚，现作为电池电压低阈值 = (m_u8BatLowVolt * 20) mv
    uint8           m_u8BatChgPin;                  // 电池充电检测，0xff表示无此功能
    uint8           m_u8BlPwmPin;                   // 背光控制引脚，0xff表示无此功能

#define KEYBOARD_DRVSEN_MAXNUM          20
#define KEYBOARD_KEY_MAXNUM             192
    uint8           m_u8DrvPinNum;                                      // 驱动pin数量
    uint8           m_au8DrvPinTbl[KEYBOARD_DRVSEN_MAXNUM];             // 驱动pin列表
    uint8           m_u8SenPinNum;                                      // 感知pin数量
    uint8           m_au8SenPinTbl[KEYBOARD_DRVSEN_MAXNUM];             // 感知pin列表
    uint16          m_au16KeycodeTbl[KEYBOARD_KEY_MAXNUM];              // 键码表,最多192个按键节点。 高2bit 00为普通按键，01为控制按键，10为多媒体按键，11为保留

#define KEYBOARD_FNMODE_NONE    0xff
#define KEYBOARD_FNMODE_IO      0x00
#define KEYBOARD_FNMODE_ARRAY   0x01
    uint8           m_u8FnMode;                     // Fn按键模式
    uint8           m_u8FnPinNumScanCode;           // Fn键引脚或扫描码

    // Fn映射表
    struct
    {
        uint8  m_au8KeyScanCode[18];
        uint16 m_au16FnKeycode[18];
    }m_stFnKeyTbl;

    // 快捷配置
    uint8           m_u8CfgKeycode;                 // 功能配置键码
    uint8           m_u8RfsKeycode;                 // rf信道快速选择方式一：键码
#define RFCHSEL_MODE_FN                 0
#define RFCHSEL_MODE_CTRL               1
#define RFCHSEL_MODE_FNCTRL             2
    uint8           m_au8RfChSelMode;               // RF信道快速选择方式二：键模式，0:只用Fn，1:只用控制按键，2:Fn加控制按键
    uint8           m_au8RfChSelCtrlKeycode;        // RF信道快速选择方式二：键控制按键键码

    // 特殊功能配置
    uint8           m_au8NumKeyScancode[2];         // ThinkPad Num键扫描码，其它键盘作为Fn锁定功能
                                                    // 第二个字节为0xfe表示Fn+第一个字节，第一字节0xff表示无此功能，num led由主机控制
    struct                                          // ThinkPad 小键盘映射表
    {
        uint8  m_au8KeyScanCode[18];
        uint16 m_au16Keycode[18];
    }m_stNumKeyTbl;

    uint8           m_au8WinkeyDisKeyScancode[2];   // win键禁止，第二个字节为0xfe表示Fn+第一个字节
    uint8           m_au8TpPwrCtrlKeyScancode[2];   // 开关小红点，第二个字节为0xfe表示Fn+第一个字节
    uint8           m_au8PwrOffKeyScancode[2];      // 键盘关机，第二个字节为0xfe表示Fn+第一个字节

#define BL_LEVEL_NUM    6
    uint8           m_au8BlUpKeyScancode[2];        // 背光变亮，第二个字节为0xfe表示Fn+第一个字节
    uint8           m_au8BlDnKeyScancode[2];        // 背光变暗，第二个字节为0xfe表示Fn+第一个字节
    uint8           m_au8BlPwmTbl[BL_LEVEL_NUM];    // 背光PWM占空比列表，第一个字节为0，表示关闭，否则无法关闭背光。

#define BACKKEY_TYPE_KB     0x00
#define BACKKEY_TYPE_MM     0x01
    uint8           m_u8BackkeyType;                // 返回按键类型
    uint8           m_au8BackeyCode[2];             // 返回按键键值。KB:第一字节为控制按键，第二字节为键值。MM：两字节均为键值

#define PROGKEY_NUM     5
    struct
    {
        uint8 m_au8ProgKeyScancode[2];              // 可编程按键，第二个字节为0xfe表示Fn+第一个字节
        uint8 m_u8ProgKeyPos;                       // 此可编程按键在发送列表中的位置
        uint8 m_u8ProgKeyLen;                       // 此可编程按键的长度
    }m_stProgKeyCfgTbl[PROGKEY_NUM];
#define PROGKEY_BUF_LEN 40
    struct
    {
        uint8 m_au8ProgKeyCode[8];                  // 按键report内容
        uint8 m_u8Delay10ms;                        // 按键间延时
    }m_stProgKeyCodeTbl[PROGKEY_BUF_LEN];

    uint8           m_au8Pad1[20];                  // 填充，使结构体保持1024字节和对齐
    uint8           m_u8CfgPinVer;                  // 引脚配置文件结构体版本

//////////////////////////////////////////////////////////////////////////
#define CFGCRC_LENGTH   128
    uint32          m_u32CfgCrc;
}PRODUCT_CONFIG_T;

// 运行时变量，POR时需初始化，软件重启时不要初始化，保存在配置结构体下面
typedef struct
{
#define CFG_RUNSTA_NumKeyEna        BIT8(0)         // ThinkPad 小键盘使能
#define CFG_RUNSTA_TpPwrOn          BIT8(1)         // 用于保存小红点电源状态
#define CFG_RUNSTA_TPPRESENT        BIT8(2)         // TP和MX板子是否有小红点
#define CFG_RUNSTA_BTCFG            BIT8(3)         // 进入蓝牙配置模式
#define CFG_RUNSTA_WinkeyDisable    BIT8(4)         // 禁止win键
    uint8           m_u8RunSta0;

    uint8           m_u8LedNumCapScr;               // 低4为用于保存led状态，高4位备份，用于防止重复更新造成闪烁

#define CFGPROC_STA_IDLE    0
#define CFGPROC_STA_FUN     1
#define CFGPROC_STA_PARA    2
#define CFGPROC_STA_RFCH    3
    uint8           m_u8CfgProcSta;
    uint8           m_u8CfgProcKeyCnt;
    uint8           m_u8RfChSelKeyCnt;
    uint8           m_u8CfgFunKey;

    uint8           m_u8BlPwmPtr;                   // 当前PWM占空比指针
    uint8           m_u8BlMode;                     // 当前背光模式
    uint16          m_u16BootResRtcCnt;             // RTC唤醒计数器，用于自动关闭led和背光

    uint8           m_u8CurKeyCodelayer;            // 当前使用的按键配置层

    // 启动标志
#define BOOTKEY_RES_POR     0x0000
#define BOOTKEY_RES_RTC     0x1122
#define BOOTKEY_RES_KEY     0x3344
#define BOOTKEY_RES_SPECKEY 0x4433
#define BOOTKEY_RES_SW      0x6655
#define BOOTKEY_WRFLASH     0x5566
#define BOOTKEY_ENBOOTGZL   0x7788
#define BOOTKEY_ENBOOTBLE   0x8877
#define BOOTKEY_CLRA        0x99aa
#define BOOTKEY_CLRS        0xbbcc
#define BOOTKEY_BTCFG       0xddee
    uint16          m_u16BootKey;

    uint8           m_u8CurRadioMode;               // 当前无线模式
    uint8           m_u8CurRadioCentralNum;         // 当前无线信道
    uint8           m_au8CurGzlAddr[GZLL_ADDR_LEN]; // 当前GZL地址

    uint8           m_au8Pad0[11];                  // 填充，使结构体保持32字节和对齐

}RUNSTA_VAR_T;

//////////////////////////////////// 函数声明 //////////////////////////////////////
// led.c
/*
NUM 和 CAPS
模式         优先级     状态说明
配置         1          num快闪等待选择功能，cap快闪等待选择参数
无连接       2          num慢闪为蓝牙模式，cap慢闪为dongle模式，闪烁次数代表选择的信道
正常         3          num和cap用于正常键盘功能

STA
充电         1          常亮
电量低       2          快闪
正常         3          慢闪2下小红点打开，慢闪1下小红点关闭
*/
void leds_init( void );
void leds_deinit( void );
void led_start( void );
void led_stop( void );
#define LED_EVENT_PWR           0xc0   // val 0:正常模式   1:led全灭       2:led全亮
#define LED_EVENT_CFG           0xa0   // val 0:非配置模式 1:选择功能      2:选择参数
#define LED_EVENT_CON           0x80   // val 0:已连接     非0:第7位配对状态 第654位表示无线模式  第3210位表示CH
#define LED_EVENT_BAT_CHARGE    0x60   // val 0:非充电中 1:充电中
#define LED_EVENT_BAT_LOW       0x40   // val 0:电量正常 1:电量低
#if BOARDTYPE_TP | BOARDTYPE_MX | BOARDTYPE_MX60 | BOARDTYPE_TP2 | BOARDTYPE_MX602 | BOARDTYPE_TP3
#define LED_EVENT_TPDOWN        0x20   // val 0:小红点打开 1:小红点关闭
#endif
#define LED_EVENT_NUM           0x02   // val 0:灭         1:亮
#define LED_EVENT_CAPS          0x01   // val 0:灭         1:亮
#define LED_EVENT_SCR           0x00   // val 0:灭         1:亮
void leds_event( uint32 u32Event, uint32 u32Val );
void leds_all_set( uint32_t u32Sta );
void led_bl_set( uint8 u8Pwm );
void led_sta_set( uint32 u32Sta );

// s110.c
void ble_stack_init( void );
void device_manager_init( uint8_t bonds_delete );
void conn_params_init( void );
void advertising_start( uint32_t u32TimeOut );
void gap_params_init( void );
void advertising_init( uint8_t adv_flags );
void dis_init( void );
bool BleGapAuthKeyInput( uint8_t u8Key );
uint8 BleChkPaired( void );

// trackpoint.c
int TrackpointInit( void );
int TrackPointPwrOff( void );
int TrackPointPwrOn( void );
int TrackPointRestart( void );
void TrackPointStart( void );
void TrackPointStop( void );
void PointDevInit( void );
void PoinitDevProc( void *p_event_data, uint16_t event_size );
#define PNTDEV_EVENTSIZE_TP             3   // BTN, X, Y
#define PNTDEV_EVENTSIZE_KB             4   // BTN, X, Y, Z
#define PNTDEV_EVENTSIZE_ST             5   // TYPE, BTN, X, Y, Z
void TrackPointOpenUart( void );

// power.c
void    bas_init( void );
void    battery_init( void );
void    battery_start( void );
void    battery_stop( void );
uint32  bat_vol_read( void );
uint8_t battery_check( void );
void    PowerOffTickCntClear( void );
void    PowerTpOffTickCntClear( void );
void    PowerOff( uint32 u32PwrOffMode );
#define PWROFF_MODE_RTC         BIT32( 1 )
#define PWROFF_MODE_GPIO        BIT32( 2 )
#define PWROFF_MODE_SPECWAKE    BIT32( 3 )
#define PWROFF_MODE_WAITKEYUP   BIT32( 9 )
#define PWROFF_MODE_CLOSELEDBL  BIT32( 16 )
#define PWROFF_MODE_LEDDELAY    BIT32( 17 )
void    TpPowerOn( void );
bool    chg_check( void );
uint8   TpGetFnSta( void );
void    GPIOTE_Reset( void );

// keyboard.c
void  SenPinInit( void );
void  DrvPinInit( void );
int   KeyBoardInit( void );
void  KeyboardTimerHandler( void );
void  KeyBoardStart( uint32 u32Interval );
void  KeyBoardStop( void );
void  KeyBoardSendBackkey( void );
void  KeyboardSendKey( uint8 u8CtrlKey, uint8 u8KeyCode );
void  KeyBoardCharWrite( uint8 u8CharVal );
void  KeyBoardWaitAllKeyUp( void );
void  KeyBoardSendScanKeyCodeStart( void );
void  KeyBoardSendScanKeyCodeStop( void );
void  KeyboardLayerClear( void );
int   KeyboardLayerWrite( uint16 u16PkgIdx, uint8 *pu8KeyCodeData );
uint8_t KeyboardProcTpBtn( uint8_t *pu8TpData );

// config.c
int  CfgInit( void );
int  CfgProc( uint8 *pu8Keys, uint8 u8FnKey );
void CfgWrite(void * p_event_data, uint16_t event_size);
void CfgWriteFlash( void );
void CfgUpdateCrc( void );
bool CfgChkKbPinWritten( void );

// main.c
void sd_flash_event_handler(uint32_t sys_evt);
void sd_flash_erase_wait( uint32 u32Addr );
void sd_flash_write_wait( uint32 u32Addr, uint32 *pu32Src, uint32 u32Len8 );
void UartOpen( uint8 u8TxPin, uint8 u8RxPin, bool bParity, uint32 u32Baudrate, void *pvUartEvtHandler );
void SystemOff( void );
void SystemOffRestart( void );
void SystemOffRestartLedFlash( void );
void XyRepSend( uint8 *pu8KbRep, uint32 u32Len );
void radio_recv_pack(void * p_event_data, uint16_t event_size);
uint8 RfPairedChk( void );
uint8 GetBoardTypeCode( void );
void Crc32TableGen (void );
unsigned long Crc32( unsigned long ui32Crc32Ori, const unsigned char * paui8Src, unsigned long ui32Len );
int  memchk( uint8 *pu8Src, uint8 u8Des, uint32 u32Len );
int  XyUartKbSendRep( uint8_t *pu8Rep );
int  XyUartTpSendRep( uint8_t *pu8Rep );
int  XyUartMmSendRep( uint8_t *pu8Rep );
int  XyUartXySendRep( uint8_t *pu8Rep, uint32 u32RepLen );
int  XyUartCtSendRep( uint8_t *pu8Rep, uint32 u32RepLen );

// xy_gazell.c
void XyGzllInit( uint8_t bGzllDongleDel );
void XyGzllDeinit( void );
void XyGzllStart( uint32 u32Interval, uint8 u8TimeOut );
void XyGzllStop( void );
uint8 XyGzllChkPaired( void );
int  XyGzllGettxFifoPacketCount( void );
int  XyGzllKbSendRep( uint8_t *pu8Rep );
int  XyGzllTpSendRep( uint8_t *pu8Rep );
int  XyGzllMmSendRep( uint8_t *pu8Rep );
int  XyGzllXySendRep( uint8_t *pu8Rep, uint32 u32RepLen );

// backlight.c
void mx_bl_init( void );
void mx_bl_deinit( void );
void mx_bl_set( uint8 u8Light );
void mx_bl_led_timer( void );
void mx_bl_proc_keyscancode( uint8 u8Keyscancode );

// timer_task.c
typedef struct _TIMER_TASK_TCB
{
    struct _TIMER_TASK_TCB  *m_pstNextTCB;

    void                   (*m_pfnCallback)( void );
    uint32_t                 m_u32Period;
    uint32_t                 m_u32TickCnt;
}TIMER_TASK_TCB;

#define TIMERTASK_PERIOD_STOP       0xffffffff
void TimerTaskInit( void );
void TimerTaskDeinit( void );
void TimerTaskRegister( TIMER_TASK_TCB *pstTimerTaskTCB, void (*pfnCallback)( void ) );
void TimerTaskStart   ( TIMER_TASK_TCB *pstTimerTaskTCB, uint32_t u32PeriodMs );
void TimerTaskStop    ( TIMER_TASK_TCB *pstTimerTaskTCB );

#endif // MAIN_H
