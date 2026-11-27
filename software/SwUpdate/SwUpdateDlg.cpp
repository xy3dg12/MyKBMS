// SwUpdateDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SwUpdate.h"
#include "SwUpdateDlg.h"

#include "MyKBMS_Help.h"

#include <setupapi.h>
#include <initguid.h>
#include <winioctl.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


//////////////////////////////////////////////////////////////////////////
//////////////////////    头文件及声明    ////////////////////////////////
//////////////////////////////////////////////////////////////////////////

#define COMM_RETRY_CNT_MAX      6
#define COMM_RETRY_WAIT_MS      2000

typedef struct
{
    void          *pvThis;
    unsigned short u16PkgIdxStart;
    char acFileName[64];
    CProgressCtrl *pProgCtrl;
    CButton       *pCButton;
    CEdit         *pCEdit;
}ST_ThreadXYKBMS_PARA , *PST_ThreadXYKBMS_PARA;


typedef signed   char           int8;           /* 1 byte  :           -128 <-> 127           */
typedef unsigned char           uint8;          /* 1 byte  :              0 <-> 255           */
typedef signed   short          int16;          /* 2 bytes :              0 <-> 65,536        */
typedef unsigned short          uint16;         /* 2 bytes :        -32,768 <-> 32,767        */
typedef signed   int            int32;          /* 4 bytes : -2,147,483,648 <-> 2,147,483,647 */
typedef unsigned int            uint32;         /* 4 bytes :              0 <-> 4,294,967,295 */
// typedef          int            bool;           /* 4 bytes :              0 <-> 1             */
typedef unsigned short          result;         /* 4 bytes :              0 <-> 65,536        */

#define BIT8(x)                 ( (uint8 )1 << (x) )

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
#define BOARDTYPECODE_USB       10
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
#define RADIO_MODE_GAZELL   2
#define RADIO_MODE_URT      3
    uint8           m_u8RadioMode;                  // 无线模式, 蓝牙或Gazell
#define RADIO_RFCH_NUM      4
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

static PRODUCT_CONFIG_T s_stProductCfg;
static uint8            s_au8KeyCodeLayerData[2048+4];  // 每层256字节, 共8层, 4字节文件校验
static int              s_iReadCfgDone = 0;
static int              s_iReadingScancode  = 0;
static int              s_iBreakRdScanCode  = 0;
static char             s_acDefaultDir[MAX_PATH];
static int              s_iStm32ToBoot = 0;

void DispConfig( void *pvThis, PRODUCT_CONFIG_T *pstProductCfg );
void UpdateDispOptForBoardType( void *pvThis );

#if 1   // 表在flash, 节省ram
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
#else   // 表在ram, 节省flash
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

// 分段计算CRC32, 第一段ui32Crc32Ori应为0xffffffff, 最后一段返回结果应取反(^0xffffffff)
unsigned long Crc32( unsigned long ui32Crc32Ori, const unsigned char * paui8Src, unsigned long ui32Len )
{ 
    while(0 != (ui32Len--))
    {
        ui32Crc32Ori = (ui32Crc32Ori >> 8) ^ s_au32Crc32ValTbl[(ui32Crc32Ori & 0xFF) ^ *paui8Src++];
    }

    return ui32Crc32Ori;
}

/////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSwUpdateDlg dialog

CSwUpdateDlg::CSwUpdateDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CSwUpdateDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSwUpdateDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CSwUpdateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSwUpdateDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CSwUpdateDlg, CDialog)
	//{{AFX_MSG_MAP(CSwUpdateDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON1, OnUpdateApp)
	ON_BN_CLICKED(IDC_BUTTON3, OnWriteCfg)
	ON_BN_CLICKED(IDC_BUTTON6, OnReadCfg)
	ON_BN_CLICKED(IDC_BUTTON4, OnGetKeycode)
	ON_BN_CLICKED(IDC_BUTTON5, OnUpdateUsb)
	ON_BN_CLICKED(IDC_BUTTON7, OnGotoBoot)
	ON_BN_CLICKED(IDC_BUTTON8, OnRestoreCfg)
	ON_BN_CLICKED(IDC_BUTTON9, OnSaveCfg)
	ON_BN_CLICKED(IDC_BUTTON2, OnUpdateBoot)
	ON_BN_CLICKED(IDC_BUTTON10, OnHelp)
	ON_BN_CLICKED(IDC_CHECK5, OnCheck5)
	ON_BN_CLICKED(IDC_CHECK1, OnCheck1)
	ON_BN_CLICKED(IDC_CHECK8, OnCheck8)
	ON_NOTIFY(NM_RELEASEDCAPTURE, IDC_SLIDER3, OnReleasedcaptureSlider3)
	ON_BN_CLICKED(IDC_BUTTON11, OnGetVersion)
	ON_BN_CLICKED(IDC_BUTTON12, OnGetBatVol)
	ON_BN_CLICKED(IDC_CHECK11, OnDisStaFlash)
	ON_BN_CLICKED(IDC_BUTTON13, OnWriteKeyCodeLayer)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSwUpdateDlg message handlers

BOOL CSwUpdateDlg::OnInitDialog()
{
    FILE *pFile = NULL;
    DWORD  dwFileLen;
    char   acFilePath[MAX_PATH];   
    unsigned long u32CfgCrcCal;
    PRODUCT_CONFIG_T stProductCfg;
    CString path;
    int     pos;

    CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	
	// TODO: Add extra initialization here

#if LANGUAGE_ENGLISH
    GetDlgItem(IDC_BUTTON1  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON2  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON3  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON4  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON5  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON6  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON7  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON8  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON9  )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON10 )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON11 )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON12 )->ModifyStyle( 0, BS_MULTILINE, 0 );
    GetDlgItem(IDC_BUTTON13 )->ModifyStyle( 0, BS_MULTILINE, 0 );

    GetDlgItem(IDC_STATIC0  )->SetWindowText( "BOOT MODE ONLY" );
    GetDlgItem(IDC_STATIC16 )->SetWindowText( "Download Option" );
    GetDlgItem(IDC_STATIC17 )->SetWindowText( "Option" );
    GetDlgItem(IDC_STATIC1  )->SetWindowText( "Bluetooth name" );
    GetDlgItem(IDC_STATIC2  )->SetWindowText( "Automatic shutdown time" );
    GetDlgItem(IDC_STATIC3  )->SetWindowText( "TP Automatic shutdown time" );
    GetDlgItem(IDC_STATIC4  )->SetWindowText( "Default RF channel" );
    GetDlgItem(IDC_STATIC5  )->SetWindowText( "TP Speed" );
    GetDlgItem(IDC_STATIC6  )->SetWindowText( "Wheel Speed" );
    GetDlgItem(IDC_STATIC7  )->SetWindowText( "Backlight" );
    GetDlgItem(IDC_BUTTON1  )->SetWindowText( "Upgrade APP" );
    GetDlgItem(IDC_BUTTON3  )->SetWindowText( "Write Configuration" );
    GetDlgItem(IDC_BUTTON4  )->SetWindowText( "Read Scancode" );
    GetDlgItem(IDC_BUTTON5  )->SetWindowText( "Upgrade USB" );
    GetDlgItem(IDC_BUTTON6  )->SetWindowText( "Read Configuration" );
    GetDlgItem(IDC_BUTTON9  )->SetWindowText( "Save Configuration" );
    GetDlgItem(IDC_CHECK1   )->SetWindowText( "Mouse MidBtn Backspace" );
    GetDlgItem(IDC_CHECK2   )->SetWindowText( "TP MidBtn Wheel" );
    GetDlgItem(IDC_CHECK4   )->SetWindowText( "Update PIN configuration" );
    GetDlgItem(IDC_BUTTON7  )->SetWindowText( "Start Boot " );
    GetDlgItem(IDC_BUTTON8  )->SetWindowText( "Reset Configuration" );
    GetDlgItem(IDC_CHECK5   )->SetWindowText( "KeepLEDinLowPower" );
    GetDlgItem(IDC_CHECK6   )->SetWindowText( "DC TP MidBtn Backspace" );
    GetDlgItem(IDC_CHECK7   )->SetWindowText( "Disable WIN key" );
    GetDlgItem(IDC_CHECK8   )->SetWindowText( "Default TP power on" );
    GetDlgItem(IDC_CHECK9   )->SetWindowText( "TP XY reversed" );
    GetDlgItem(IDC_BUTTON2  )->SetWindowText( "Upgrade BOOT" );
    GetDlgItem(IDC_BUTTON10 )->SetWindowText( "Help" );
    GetDlgItem(IDC_CHECK10  )->SetWindowText( "EnaLowPowerInUsbMode" );
    GetDlgItem(IDC_CHECK11  )->SetWindowText( "Disable STA flash" );
    GetDlgItem(IDC_BUTTON11 )->SetWindowText( "Get Version" );
    GetDlgItem(IDC_CHECK13  )->SetWindowText( "Swap Fn and LCTRL" );
    GetDlgItem(IDC_CHECK14  )->SetWindowText( "BLE pair code" );
    GetDlgItem(IDC_CHECK15  )->SetWindowText( "SPECKEY Wakeup" );
    GetDlgItem(IDC_BUTTON12 )->SetWindowText( "Battery Voltage" );
    GetDlgItem(IDC_CHECK12  )->SetWindowText( "STA always off" );
    GetDlgItem(IDC_BUTTON13 )->SetWindowText( "Write Layer Data" );
#endif

    // 检查配置结构体
    if( sizeof(PRODUCT_CONFIG_T) != 1024 )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Configuration structure length wrong" );
#else
        AfxMessageBox( "配置结构体长度不对" );
#endif
    }
    if( ((uint32)(&(s_stProductCfg.m_u8NumCapPin)) % 4) != 0 )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Configuration structure alignment is wrong: m_u8NumCapPin" );
#else
        AfxMessageBox( "配置结构体对齐有错: m_u8NumCapPin" );
#endif
    }

    // 检查是否有usb升级包
    pFile = fopen( "xykbms_usb_release.bin", "rb" );
    if( pFile != NULL )
    {
        GetDlgItem(IDC_BUTTON5)->EnableWindow( TRUE );
        fclose( pFile );
    }

    // 保存当前程序路径
    GetModuleFileName( NULL, path.GetBufferSetLength(MAX_PATH+1), MAX_PATH );
    path.ReleaseBuffer();
    pos = path.ReverseFind('\\');
    path = path.Left(pos);
    strcpy( s_acDefaultDir, path );
    strcat( s_acDefaultDir, "\\" );
//    AfxMessageBox( s_acDefaultDir );

    // 默认功能参数
    memset( &s_stProductCfg, 0x00, sizeof(s_stProductCfg) );
    // 初始化功能参数
    s_stProductCfg.m_u16PwrOffTicks       = 60;                                 // 自动关机时间
    s_stProductCfg.m_u16TpPwrOffTicks     = 0xffff;                             // 不自动关闭小红点
    s_stProductCfg.m_u16TpBaudrate        = 14400;                              // 小红点波特率
    s_stProductCfg.m_u8CfgVer             = CFG_VERSION;                        // 配置结构体版本
    s_stProductCfg.m_u8BoardTypeCode      = BOARDTYPECODE_NODEF;                // 硬件板子型号
    s_stProductCfg.m_i8WheelSpeed         = 7;                                  // 滚动速度
    s_stProductCfg.m_u8TpMoveSpeed        = 155;                                // 小红点移动速度
    s_stProductCfg.m_u8OptByte0          |= CFG_OPTBYTE_TpWheelEnable;          // 使能中键滚轮
    s_stProductCfg.m_u8OptByte0          |= CFG_OPTBYTE_TpMkBackspace;          // 使能tp中键双击模拟backspace
    s_stProductCfg.m_u8OptByte0          |= CFG_OPTBYTE_MsMkBackspace;          // 使能鼠标中键模拟backspace
    s_stProductCfg.m_u8OptByte0          &= ~CFG_OPTBYTE_KeepLedOnSysoff;       // SYSOFF后不点亮LED
    s_stProductCfg.m_u8OptByte0          &= ~CFG_OPTBYTE_WinkeyDisable;         // 使能win键
    s_stProductCfg.m_u8OptByte0          |= CFG_OPTBYTE_TpPwrOnPwrUp;           // 键盘上电时打开小红点
    s_stProductCfg.m_u8OptByte0          &= ~CFG_OPTBYTE_TpInvXY;               // MX键盘小红点可能倒置, 需要对XY取反
    s_stProductCfg.m_u8OptByte0          &= ~CFG_OPTBYTE_USBLOWPOWER;           // USB接收器模式下无按键是否进入低功耗状态
    s_stProductCfg.m_u8OptByte1          &= ~CFG_OPTBYTE_STALEDNOFLASH;         // 禁止正常模式下STA闪烁
    s_stProductCfg.m_u8OptByte1          &= ~CFG_OPTBYTE_STALEDOFF;             // STA不闪烁时长灭
    s_stProductCfg.m_u8OptByte1          &= ~CFG_OPTBYTE_TPSWAPFNCTRL;          // THINKPAD键盘交换Fn和LCTRL
    s_stProductCfg.m_u8OptByte1          &= ~CFG_OPTBYTE_BlePairCode;           // 蓝牙配对码(Win7下CSR协议栈需要)
    s_stProductCfg.m_u8OptByte1          &= ~CFG_OPTBYTE_SPECKEYONONLY;         // 只能由特定按键唤醒

    strcpy( s_stProductCfg.m_acBleName, "XY Keyboard" );                        // 蓝牙设备名称   
    s_stProductCfg.m_u8RadioMode          = RADIO_MODE_GAZELL;                  // 默认usb接收器模式
    s_stProductCfg.m_u8RadioCentralNum    = 0;                                  // 信道0
    // 全部为广播地址
    memset( s_stProductCfg.m_au8DongleAddrList, 0xff, sizeof(s_stProductCfg.m_au8DongleAddrList) );
    // 计算CRC
    s_stProductCfg.m_u32CfgCrc = Crc32( 0xffffffff, (const unsigned char *)&s_stProductCfg, CFGCRC_LENGTH );
    s_stProductCfg.m_u32CfgCrc ^= 0xffffffff;

    // 打开文件
    strcpy( acFilePath, s_acDefaultDir );
    strcat( acFilePath, "xykbms_config.bin" );
    pFile = fopen( acFilePath, "rb" );
    if( pFile != NULL )
    {
        // 读取文件, 判断长度
        dwFileLen = fread( &stProductCfg, 1, sizeof(stProductCfg), pFile );
        fclose( pFile );
        if( dwFileLen == sizeof(s_stProductCfg) )
        {
            // 判断crc值
            u32CfgCrcCal = Crc32( 0xffffffff, (const unsigned char *)&stProductCfg, CFGCRC_LENGTH );
            u32CfgCrcCal ^= 0xffffffff;
            if( stProductCfg.m_u32CfgCrc == u32CfgCrcCal )
            {   // 读取本地配置文件成功, 考入静态变量
                // 检查配置结构体版本
                if( stProductCfg.m_u8CfgVer == CFG_VERSION )
                {
                    memcpy( &s_stProductCfg, &stProductCfg, sizeof(s_stProductCfg) );
                    s_iReadCfgDone = 1;
#if LANGUAGE_ENGLISH
                    AfxMessageBox( "Local configuration file has been read" );
#else
                    AfxMessageBox( "已读取本地配置文件" );
#endif

                    UpdateDispOptForBoardType( this );

                    goto OnInitDialog_end;
                }
                else
                {
#if LANGUAGE_ENGLISH
                    AfxMessageBox( "The local configuration file version is wrong" );
#else
                    AfxMessageBox( "本地配置文件版本不对" );
#endif
                }
            }
            else
            {
#if LANGUAGE_ENGLISH
                AfxMessageBox( "Local configuration file verification is wrong" );
#else
                AfxMessageBox( "本地配置文件校验不对" );
#endif
            }
        }
        else
        {
#if LANGUAGE_ENGLISH
            AfxMessageBox( "The length of the local configuration file is incorrect" );
#else
            AfxMessageBox( "本地配置文件长度不对" );
#endif
        }
    }

#if LANGUAGE_ENGLISH
    AfxMessageBox( "Please read the configuration, modify and then download the configuration" );
#else
    AfxMessageBox( "请先读取配置, 修改后再下载配置" );
#endif
    GetDlgItem(IDC_BUTTON3)->EnableWindow( FALSE );

OnInitDialog_end:
    DispConfig( this, &s_stProductCfg );

    return TRUE;  // return TRUE  unless you set the focus to a control
}

void CSwUpdateDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CSwUpdateDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CSwUpdateDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////    设备查找及打开    //////////////////////////////
//////////////////////////////////////////////////////////////////////////
DEFINE_GUID(GUID_CLASS_XY3DG12, 0x4d1e55b2, 0xf16f, 0x11cf, 0x88, 0xcb, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30);    //4d1e55b2-f16f-11cf-88cb-001111000030

typedef struct {
   char acDevName[256];
}FILTERINFO;

FILTERINFO g_FilterPath[8];

BOOL IsValidPath(char *pDevName)
{
 	int i = 0;

	while( strcmp( g_FilterPath[i].acDevName, "" ) )
	{
       if(strstr(pDevName,g_FilterPath[i].acDevName) != NULL)
       {
            return TRUE;
       }

       i ++;
	}

	return FALSE;
} 

BOOL RefreshDrives(char pDevName[][MAX_PATH],int *piCont,BOOL bSaveDevList=0)
{
	int i = 0;
	BOOL bRet = 0;
	HDEVINFO hDeviceInfo;
	SP_DEVICE_INTERFACE_DATA DeviceInterfaceData;
	DeviceInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
	DWORD dwRequiredSize = 0;
	PSP_INTERFACE_DEVICE_DETAIL_DATA pDeviceDetailData = NULL;
	GUID InterfaceGUID = GUID_CLASS_XY3DG12;
    FILE *pFile;
    char acFilePathName[MAX_PATH];

    // 打开文件
    strcpy( acFilePathName, s_acDefaultDir );
    strcat( acFilePathName, "devicename.txt" );
    pFile = fopen( acFilePathName, "r" );
    if( pFile != NULL )
    {
        i = 0;
        while( fgets( g_FilterPath[i].acDevName, sizeof(g_FilterPath[i].acDevName), pFile ) )
        {
            g_FilterPath[i].acDevName[strlen(g_FilterPath[i].acDevName) - 1] = 0;
            
            i++;
            if( i == 7 )
            {
                break;
            }
        }
        strcpy( g_FilterPath[i].acDevName, "" );
        
        fclose( pFile);
    }
    else
    {
        i = 0;
        strcpy( g_FilterPath[i++].acDevName, "hid#vid_5859&pid_0001&mi_02&col02" );
        strcpy( g_FilterPath[i  ].acDevName, "" );
    }

    if( bSaveDevList )
    {
        strcpy( acFilePathName, s_acDefaultDir );
        strcat( acFilePathName, "devicelist.txt" );
        pFile = fopen( acFilePathName, "w" );
    }

	*piCont = 0;

	//调用SetupDiGetClassDevs得到设备信息集合
	hDeviceInfo = SetupDiGetClassDevs(&InterfaceGUID, 
		                              NULL,
									  NULL,
									  DIGCF_DEVICEINTERFACE|DIGCF_PRESENT
									  );

	//如果没有得到说明硬件没有连接好, 退出程序
	if(hDeviceInfo == INVALID_HANDLE_VALUE)
		return FALSE;

    i = 0;
    while(1)
	{
		bRet = SetupDiEnumDeviceInterfaces(hDeviceInfo,
			                               NULL,
										   &InterfaceGUID,
										   i,
										   &DeviceInterfaceData
										   );
		i++;
		if(FALSE==bRet)
            break;
		if(pDeviceDetailData)
            free(pDeviceDetailData);
		
		bRet = SetupDiGetDeviceInterfaceDetail(hDeviceInfo,
			                                   &DeviceInterfaceData,
											   NULL,
											   0,
											   &dwRequiredSize,
											   NULL
											   );
		if(bRet)
            break;

		pDeviceDetailData = (PSP_INTERFACE_DEVICE_DETAIL_DATA)malloc(dwRequiredSize);
		if(pDeviceDetailData == NULL)
            break;
		pDeviceDetailData->cbSize = sizeof(SP_INTERFACE_DEVICE_DETAIL_DATA);
		bRet = SetupDiGetDeviceInterfaceDetail(hDeviceInfo,
			                                   &DeviceInterfaceData,
											   pDeviceDetailData,
											   dwRequiredSize,
											   &dwRequiredSize,
											   NULL);
		if(!bRet)
            break;

        if( bSaveDevList )
        {
//            AfxMessageBox( pDeviceDetailData->DevicePath );
            fputs( pDeviceDetailData->DevicePath, pFile );
            fputs( "\r\n", pFile );
        }

		if(!IsValidPath(pDeviceDetailData->DevicePath)) 
			continue;

		strcpy(&pDevName[*piCont][0],pDeviceDetailData->DevicePath);
		*piCont += 1;
	}

	if(pDeviceDetailData)
        free(pDeviceDetailData);

	SetupDiDestroyDeviceInfoList(hDeviceInfo);

    if( bSaveDevList )
    {
        fclose( pFile );
    }

    return TRUE;
}

//////////////////////////////////////////////////////////////////////////
OVERLAPPED HIDOverlapped;
HANDLE m_usb_handle_wr = INVALID_HANDLE_VALUE; 
HANDLE m_usb_handle_rd = INVALID_HANDLE_VALUE; 

static void CloseDevice( void )
{
    if( m_usb_handle_wr != INVALID_HANDLE_VALUE )
    {
        CloseHandle( m_usb_handle_wr );
        m_usb_handle_wr = INVALID_HANDLE_VALUE;
    }

    if( m_usb_handle_rd != INVALID_HANDLE_VALUE )
    {
        CloseHandle( m_usb_handle_rd );
        m_usb_handle_rd = INVALID_HANDLE_VALUE;
    }
}

static int OpenDevice( void )
{
    CString cMyString;
    char acTempBuf[40][MAX_PATH] = {0};
    int   i;

    // 刷新设备列表
    RefreshDrives(acTempBuf,&i);
    if( i == 0 )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Execution failed, no device detected");
#else
        AfxMessageBox("执行失败, 没有检测到设备");
#endif

        return -1;
    }
    if( i > 1 )
    {
#if LANGUAGE_ENGLISH
        cMyString.Format("Execution failed, too much devices : %d", i);
#else
        cMyString.Format("执行失败, 过多设备 : %d", i);
#endif
        AfxMessageBox(cMyString);
        
        return -1;
    }

    // 打开设备
    m_usb_handle_wr = CreateFile(acTempBuf[0],  
                                 GENERIC_WRITE,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 NULL,
                                 OPEN_EXISTING,
                                 FILE_FLAG_WRITE_THROUGH | FILE_FLAG_NO_BUFFERING,
                                 NULL);
    if(m_usb_handle_wr == INVALID_HANDLE_VALUE)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Execution failed, failed to open the write device");
#else
        AfxMessageBox("执行失败, 打开写设备失败");
#endif

        return -1;
    }

    m_usb_handle_rd = CreateFile(acTempBuf[0],  
                                 GENERIC_READ,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 NULL,
                                 OPEN_EXISTING,
                                 FILE_FLAG_OVERLAPPED | FILE_FLAG_WRITE_THROUGH | FILE_FLAG_NO_BUFFERING,
                                 NULL);
    if(m_usb_handle_rd == INVALID_HANDLE_VALUE)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Execution failed, failed to open the read device");
#else
        AfxMessageBox("执行失败, 打开读设备失败");
#endif

        return -1;
    }

    return 0;
}

int DeviceWriteFile( uint8 *pu8SrcBuf, uint32 u32Len, DWORD *pu32WrLen )
{
    CString cMyString;
    BOOL   b;
    DWORD errCode;

    b = WriteFile( m_usb_handle_wr, 
                   pu8SrcBuf,
                   u32Len,
                   pu32WrLen,
                   NULL );
    if( !b )
    {
        errCode = GetLastError();
        SetLastError( 0 );

#if LANGUAGE_ENGLISH
        cMyString.Format("Execution failed, error code : %d", errCode);
#else
        cMyString.Format("执行失败, 错误码 : %d", errCode);
#endif
        AfxMessageBox(cMyString);

        return -1;
    }

    return 0;
}

int DeviceReadFile( uint8 *pu8DesBuf, uint32 u32Len, DWORD *pu32RdLen, DWORD dwRetryCnt, DWORD dwWaitMs )
{
    CString cMyString;
    BOOL   b;
    DWORD errCode;

    memset(&HIDOverlapped, 0, sizeof(HIDOverlapped));
    b = ReadFile(  m_usb_handle_rd, 
                   pu8DesBuf,
                   u32Len,
                   pu32RdLen,
                   (LPOVERLAPPED)&HIDOverlapped );
    if( !b )
    {
        if( GetLastError() == ERROR_IO_PENDING )
        {
            WaitForSingleObject( m_usb_handle_rd, dwWaitMs );
            b = GetOverlappedResult( m_usb_handle_rd, &HIDOverlapped, pu32RdLen, FALSE );
            if( !b )
            {
                errCode = GetLastError();
                SetLastError( 0 );
                if( dwRetryCnt == 0 )
                {

#if LANGUAGE_ENGLISH
                    cMyString.Format("Execution failed, error code : %d", errCode);
#else
                    cMyString.Format("执行失败, 错误码 : %d", errCode);
#endif
                    AfxMessageBox(cMyString);
                }

                // 读取失败后再次读取会读到错误数据，所以重新打开一次设备
                CloseDevice();
                OpenDevice();
                return -1;
            }
        }
        else
        {
            SetLastError( 0 );
            if( dwRetryCnt == 0 )
            {
#if LANGUAGE_ENGLISH
                cMyString.Format("Execution failed, error code : %d", GetLastError());
#else
                cMyString.Format("执行失败, 错误码 : %d", GetLastError());
#endif
                AfxMessageBox(cMyString);
            }

            // 读取失败后再次读取会读到错误数据，所以重新打开一次设备
            CloseDevice();
            OpenDevice();
            return -1;
        }
    }

    return 0;
}

int RfChgSta( uint8 u8StaCode )
{
    CString cMyString;
    BYTE au8SendBuf[19];
    BYTE au8RecvBuf[19];
    DWORD  dwLen;
    DWORD  dwCommRetryCnt = COMM_RETRY_CNT_MAX / 2;
    
    while( 1 )
    {
RfChgSta_Retry:
        // 发送命令
        memcpy( au8SendBuf, "\x02\x3f\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00", sizeof(au8SendBuf) );
        au8SendBuf[2] = u8StaCode;
        // 写入接收器
        if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) )
        {
            return -1;
        }

        // 读取命令执行结果
        dwCommRetryCnt --;
        memset( au8RecvBuf, 0xfd, sizeof(au8RecvBuf) );
        if( DeviceReadFile( au8RecvBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) )
        {
            if( dwCommRetryCnt )
            {
                goto RfChgSta_Retry;
            }
            else
            {   // 通讯失败
                return -1;
            }
        }

        // 判断命令执行结果
        if( (au8RecvBuf[1] != 0x3f) || (au8RecvBuf[2] != u8StaCode) )
        {
            if( (au8RecvBuf[2] == 0xfd) || (au8RecvBuf[1] == 0xfd) )
            {   // 是键盘扫描码, 重新读取
                if( dwCommRetryCnt )
                {
                    goto RfChgSta_Retry;
                }
            }

#if LANGUAGE_ENGLISH
            AfxMessageBox("Keyboard state is wrong, after plugging in the receiver retry");
#else
            AfxMessageBox("键盘状态不对, 拔插接收器后重试");
#endif
        
            return 1;
        }

        return 0;
    }
}

int RfCmdPara( uint8 u8CmdCode, uint8 *pu8Para, uint32 u32ParaLen, void *pvRet, uint32 u32RetLen )
{
    CString cMyString;
    BYTE au8SendBuf[19];
    BYTE au8RecvBuf[19];
    DWORD  dwLen;
    DWORD  dwCommRetryCnt = COMM_RETRY_CNT_MAX / 2;

    // rep id, 命令类型, 命令码
    if( u32ParaLen > sizeof(au8SendBuf)-3 )
    {
        return -1;
    }

    while( 1 )
    {
RfCmdPara_Retry:
        // 发送命令
        memcpy( au8SendBuf, "\x02\x3e\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00", sizeof(au8SendBuf) );
        au8SendBuf[2] = u8CmdCode;
        if( pu8Para != NULL )
        {
            memcpy( &au8SendBuf[3], pu8Para, u32ParaLen );
        }
        // 写入接收器
        if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) )
        {
            return -1;
        }

        // 读取命令执行结果
        dwCommRetryCnt --;
        memset( au8RecvBuf, 0xfd, sizeof(au8RecvBuf) );
        if( DeviceReadFile( au8RecvBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) )
        {
            if( dwCommRetryCnt )
            {
                goto RfCmdPara_Retry;
            }
            else
            {   // 通讯失败
                return -1;
            }
        }

        // 判断命令执行结果
        if( pvRet == NULL )
        {
            // 判断命令执行结果
            if( au8RecvBuf[1] != u8CmdCode )
            {
                if( (au8RecvBuf[2] == 0xfd) && (au8RecvBuf[1] == 0xfd) )
                {   // 是键盘扫描码, 重新读取
                    if( dwCommRetryCnt )
                    {
                        goto RfCmdPara_Retry;
                    }
                }

#if LANGUAGE_ENGLISH
            AfxMessageBox("Keyboard state is wrong, after plugging in the receiver retry");
#else
            AfxMessageBox("键盘状态不对, 拔插接收器后重试");
#endif
        
                return 1;
            }
        }
        else
        {   // 填充返回值, 最大18字节
            memcpy( pvRet, &au8RecvBuf[1], min(u32RetLen, 18) );
        }

        return 0;
    }
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
// 分析引脚配置文件
DWORD CHexToBin( BYTE *bin, BYTE *asc, DWORD len )
{
	BYTE *npDest;
    BYTE temp;
    DWORD nByteCnv = 0;
    int  hiHlfByte = 1;

	npDest = bin;
	while( len-- )
	{
        if( isxdigit( *asc ) )
        {
            temp = (BYTE)towlower( *asc );
            temp = ((temp<='9')&&(temp>='0')) ? (temp-'0') : (temp-'a'+10);

            if( hiHlfByte )
            {
                *bin = temp << 4;
                hiHlfByte = 0;
            }
            else
            {
                *bin |= temp;
                hiHlfByte = 1;

                bin++;
                nByteCnv ++;
            }
        }

        asc++;
	}

	return nByteCnv;
}

int ParseConfigFile( unsigned char *pu8DesPtr, char *pcExtName )
{
    FILE *pFile;
    char acFileBuf[512];
    char *pcBuf;
    CString cMyString;

    cMyString  = s_acDefaultDir;
    cMyString += "*.cfg";

    CFileDialog dlg(TRUE,                          // 为TRUE则显示打开文件对话框, 为FALSE则显示保存文件对话框
		            "*.cfg",                       // 指定默认的文件扩展名
					cMyString,                     // 指定默认的文件名
					OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_FILEMUSTEXIST,
					pcExtName,                     // 是最重要的一个参数, 它指明可供选择的文件类型和相应的扩展名
					NULL                            // 为父窗口指针
					);
	if(dlg.DoModal() != IDOK)
	{
		return -1;
	}

    strcpy( acFileBuf, dlg.GetPathName() );
    pFile = fopen( acFileBuf, "r" );
    if( pFile == NULL )
    {
        return -1;
    }

    while( fgets( acFileBuf, sizeof(acFileBuf), pFile ) )
    {
        // 跳过注释
        pcBuf = strstr( acFileBuf, ";" );
        if( pcBuf != NULL )
        {   // 找到注释符, 将其替换为结束符
            *pcBuf = 0x00;
        }

        pcBuf = acFileBuf;
        while( 1 )
        {
            pcBuf = strstr( pcBuf, "0x" );
            if( pcBuf == NULL )
            {
                break;
            }

            pcBuf += 2;
            CHexToBin( pu8DesPtr, (BYTE *)pcBuf, 2 );
            pu8DesPtr ++;

            // 是否是双字节
            pcBuf += 2;
            if( isxdigit( *pcBuf ) )
            {
                *pu8DesPtr = *(pu8DesPtr-1);
                CHexToBin( pu8DesPtr-1, (BYTE *)pcBuf, 2 );
                pu8DesPtr ++;
                pcBuf += 2;
            }
        }
    }

    fclose( pFile );

    return 0;
}

//////////////////////////////////////////////////////////////////////////
////////////////////    按钮禁止及使能    ////////////////////////////////
//////////////////////////////////////////////////////////////////////////

static void DisableAllButton( CButton* pCButton )
{
    (pCButton->GetDlgItem(IDC_BUTTON1)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON2)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON3)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON4)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON5)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON6)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON7)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON8)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON9)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON11)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON12)) ->EnableWindow( FALSE );
    (pCButton->GetDlgItem(IDC_BUTTON13)) ->EnableWindow( FALSE );
}
static void EnableAllButton( CButton* pCButton )
{
    (pCButton->GetDlgItem(IDC_BUTTON1)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON2)) ->EnableWindow( TRUE );
    if( s_iReadCfgDone )
    {
        (pCButton->GetDlgItem(IDC_BUTTON3)) ->EnableWindow( TRUE );
    }
    (pCButton->GetDlgItem(IDC_BUTTON4)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON5)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON6)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON7)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON8)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON9)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON11)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON12)) ->EnableWindow( TRUE );
    (pCButton->GetDlgItem(IDC_BUTTON13)) ->EnableWindow( TRUE );
}

void UpdateDispOptForBoardType( void *pvThis )
{
    switch( s_stProductCfg.m_u8BoardTypeCode )
    {
    case BOARDTYPECODE_NODEF:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( TRUE  );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE  );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( TRUE  );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( TRUE  );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( TRUE  );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( TRUE  );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( TRUE  );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Debug Board!!!" );
#else
        AfxMessageBox( "调试主板!!!" );
#endif
        break;

    case BOARDTYPECODE_TP:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( TRUE  );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( FALSE );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( TRUE  );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( TRUE  );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( TRUE  );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( TRUE  );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( FALSE );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( FALSE );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "THINKPAD Board" );
#else
        AfxMessageBox( "THINKPAD改无线主板" );
#endif
        break;

    case BOARDTYPECODE_NONE:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( FALSE );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( FALSE );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( FALSE );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( FALSE );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( FALSE );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( FALSE );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( FALSE );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( FALSE );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( FALSE );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( FALSE );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( FALSE );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( TRUE  );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Mechanical keyboard" );
#else
        AfxMessageBox( "机械键盘改无线主板" );
#endif
        break;

    case BOARDTYPECODE_MX:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( FALSE );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE  );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( FALSE );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( FALSE );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( FALSE );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( FALSE );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( FALSE );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Trackpoint Mechanical keyboard" );
#else
        AfxMessageBox( "小红点机械键盘主板" );
#endif
        break;

    case BOARDTYPECODE_MX60:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( FALSE );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE  );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( FALSE );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( FALSE );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( FALSE );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( FALSE );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( FALSE );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Trackpoint Mechanical keyboard 60" );
#else
        AfxMessageBox( "小红点60机械键盘主板" );
#endif
        break;

    case BOARDTYPECODE_TP2:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( TRUE  );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE );    // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( TRUE  );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( TRUE  );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( TRUE  );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( TRUE  );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( TRUE  );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "THINKPAD Board 2" );
#else
        AfxMessageBox( "THINKPAD改无线主板 2" );
#endif
        break;

    case BOARDTYPECODE_MX602:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( FALSE );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE  );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( FALSE );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( FALSE );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( FALSE );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( FALSE );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( TRUE  );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Trackpoint Mechanical keyboard 60 2" );
#else
        AfxMessageBox( "小红点60机械键盘主板 2" );
#endif
        break;

    case BOARDTYPECODE_TP3:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( TRUE  );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( TRUE  );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE );    // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( TRUE  );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( TRUE  );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( TRUE  );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( TRUE  );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( TRUE  );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( TRUE  );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( TRUE  );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( TRUE  );   // 背光控制
#if LANGUAGE_ENGLISH
        AfxMessageBox( "THINKPAD Board 3" );
#else
        AfxMessageBox( "THINKPAD改无线主板 3" );
#endif
        break;

    case BOARDTYPECODE_USB:
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT3)   ->EnableWindow( FALSE );   // 小红点自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1) ->EnableWindow( TRUE  );   // 小红点移动速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2) ->EnableWindow( TRUE  );   // 小红点滚轮速度
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2)  ->EnableWindow( TRUE  );   // 小红点中键滚轮
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6)  ->EnableWindow( TRUE  );   // 小红点双击中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1)  ->EnableWindow( FALSE );   // 鼠标中键
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9)  ->EnableWindow( TRUE  );   // 小红点XY取反
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10) ->EnableWindow( FALSE );   // USB接收器模式下无按键是否进入低功耗状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8)  ->EnableWindow( FALSE );   // 上电默认小红点状态
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11) ->EnableWindow( FALSE );   // 禁止正常模式下STA闪烁
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12) ->EnableWindow( FALSE );   // STA不闪烁时长灭
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13) ->EnableWindow( TRUE  );   // THINKPAD键盘交换Fn和LCTRL
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14) ->EnableWindow( FALSE );   // 蓝牙配对码(Win7下CSR协议栈需要)
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15) ->EnableWindow( FALSE );   // 只能由特定按键唤醒
        ((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER3) ->EnableWindow( TRUE  );   // 背光控制

        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT4)   ->EnableWindow( FALSE );   // 蓝牙设备名称
        ((CWnd*)pvThis)->GetDlgItem(IDC_EDIT1)   ->EnableWindow( FALSE );   // 键盘自动关机时间
        ((CWnd*)pvThis)->GetDlgItem(IDC_COMBO1)  ->EnableWindow( FALSE );   // 默认无线模式
        ((CWnd*)pvThis)->GetDlgItem(IDC_COMBO2)  ->EnableWindow( FALSE );   // 默认无线信道
        ((CWnd*)pvThis)->GetDlgItem(IDC_CHECK5)  ->EnableWindow( FALSE );   // 低功耗模式保留LED
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Wired USB Board" );
#else
        AfxMessageBox( "有线USB主板" );
#endif
        break;

    default:
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Unknown Board!!!" );
#else
        AfxMessageBox( "未知主板型号!!!" );
#endif
        break;
    }
}

//////////////////////////////////////////////////////////////////////////
////////////////////    升级应用和USB    /////////////////////////////////
//////////////////////////////////////////////////////////////////////////

UINT ThreadUpdateAppUsb(LPVOID pParam)
{
    unsigned short u16PkgIdxStart = ((PST_ThreadXYKBMS_PARA)pParam)->u16PkgIdxStart;
    char          *pcFileName     = ((PST_ThreadXYKBMS_PARA)pParam)->acFileName;
    CProgressCtrl *pProgCtrl      = ((PST_ThreadXYKBMS_PARA)pParam)->pProgCtrl;
    FILE *pFile = NULL;
    CString cMyString;
    BYTE au8SendBuf[19];
    DWORD  dwLen;
    unsigned short u16PkgIdx;
    DWORD dwFileLen;
    BYTE  au8FileBuf[128*1024];
    DWORD dwCommRetryCnt;

    // 清零进度条, 禁止所有按钮
    pProgCtrl->SetPos( 0 );
    DisableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    // 打开文件
    strcpy( (char *)au8FileBuf, s_acDefaultDir );
    strcat( (char *)au8FileBuf, pcFileName );
    pFile = fopen( (char *)au8FileBuf, "rb" );
    if( pFile == NULL )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Fail to open the file");
#else
        AfxMessageBox("未找到文件，无需升级。");
#endif

        goto ThreadUpdateAppUsb_end;
    }
    // 读取文件, 判断长度
    dwFileLen = fread( au8FileBuf, 1, sizeof(au8FileBuf), pFile );
    if( dwFileLen == sizeof(au8FileBuf) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("The file is too long");
#else
        AfxMessageBox("文件过长");
#endif

        goto ThreadUpdateAppUsb_end;
    }
    if( (dwFileLen%2048) != 0 )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("The file length is wrong");
#else
        AfxMessageBox("文件长度错误");
#endif

        goto ThreadUpdateAppUsb_end;
    }

    // 打开设备
    if( OpenDevice() )
    {
        goto ThreadUpdateAppUsb_end;
    }

    // 顺序发送
    u16PkgIdx = 0;
    while( 1 )
    {
        // 更新进度条
        pProgCtrl->SetPos( u16PkgIdx*16*100 / dwFileLen );

        // report ID
        au8SendBuf[0] = 0x02;
        // 是否是最后一包
        if( u16PkgIdx >= dwFileLen/16 )
        {
            // 为兼容老boot程序, 新image要求2K对齐
            // 发送完成标志, 否则键盘无法写入最后一页
            // pkg index
            au8SendBuf[1] = u16PkgIdx & 0xff;
            au8SendBuf[2] = (u16PkgIdx >> 8) | (unsigned char)(0x8000 >> 8);
            // data
            memset( au8SendBuf+3, 0xff, 16 );
            // 写入
            if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
            {
                goto ThreadUpdateAppUsb_end;
            }

#if LANGUAGE_ENGLISH
            AfxMessageBox("Execution succeed");
#else
            AfxMessageBox("执行成功");
#endif
            break;
        }
        else
        {   // 不是最后一包
            // data
            memcpy( au8SendBuf+3, au8FileBuf+u16PkgIdx*16, 16 );
            // pkg index
            au8SendBuf[1] = u16PkgIdx & 0xff;
            au8SendBuf[2] = (u16PkgIdx >> 8) | (u16PkgIdxStart >> 8);

            // 写入接收器
            dwCommRetryCnt = COMM_RETRY_CNT_MAX;
ThreadUpdateAppUsb_Retry:
            if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
            {
                goto ThreadUpdateAppUsb_end;
            }
        }

        // 获取期望的u16PkgIdx
        dwCommRetryCnt --;
        if( DeviceReadFile( au8SendBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) ) // 1字节ID, 18字节DATA
        {
            if( dwCommRetryCnt )
            {
                goto ThreadUpdateAppUsb_Retry;
            }
            else
            {
                goto ThreadUpdateAppUsb_end;
            }
        }
        // 顺序递增或指定u16PkgIdx
        if( (au8SendBuf[1]==0x11) && au8SendBuf[2]==0x22)
        {
            u16PkgIdx ++;
        }
        else
        {
            u16PkgIdx = au8SendBuf[1] + (au8SendBuf[2]<<8);
        }
        u16PkgIdx &= 0x3fff;
    }

ThreadUpdateAppUsb_end:
    // 关闭资源
    if( pFile != NULL )
    {
        fclose( pFile );
    }
    CloseDevice();

    // 清零进度条, 允许所有按钮
    pProgCtrl->SetPos( 0 );
    EnableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    delete pParam;

    return 0;
}

void CSwUpdateDlg::OnUpdateBoot() 
{
    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;
#if LANGUAGE_ENGLISH
const char *c_pcOnUpdateBootMsg = 
   "Whether to upgrade BOOT?                        \
\r\n                                                \
\r\nAfter upgrading, you need to download APP again.\
";
#else
const char *c_pcOnUpdateBootMsg = 
   "是否更新BOOT?               \
\r\n                            \
\r\n更新后需要重新下载APP.      \
";
#endif

    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        if( IDYES == AfxMessageBox( c_pcOnUpdateBootMsg, MB_YESNO ) )
        {
            pstThreadPara->u16PkgIdxStart = 0x0000;
            strcpy( pstThreadPara->acFileName, "xykbms_bootupdate_release.bin" );
            pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
            pstThreadPara->pCButton       = (CButton*)this;
            AfxBeginThread( ThreadUpdateAppUsb, pstThreadPara, THREAD_PRIORITY_HIGHEST, 256*1024, 0, NULL);
        }
    }
}

void CSwUpdateDlg::OnUpdateApp() 
{
    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;
#if LANGUAGE_ENGLISH
const char *c_pcOnUpdateAppMsg = 
   "Whether to upgrade the APP?                                     \
\r\n                                                                \
\r\nAfter upgrading, you need to update the pin configuration file. \
";
#else
const char *c_pcOnUpdateAppMsg = 
   "是否更新APP?                \
\r\n                            \
\r\n更新后需要更新引脚配置文件. \
";
#endif

    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        if( IDYES == AfxMessageBox( c_pcOnUpdateAppMsg, MB_YESNO ) )
        {
            pstThreadPara->u16PkgIdxStart = 0x0000;
            strcpy( pstThreadPara->acFileName, "xykbms_app_release.bin" );
            pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
            pstThreadPara->pCButton       = (CButton*)this;
            AfxBeginThread( ThreadUpdateAppUsb, pstThreadPara, THREAD_PRIORITY_HIGHEST, 256*1024, 0, NULL);
        }
    }
}

void CSwUpdateDlg::OnUpdateUsb() 
{
    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;
#if LANGUAGE_ENGLISH
const char *c_pcOnUpdateUsbMsg = 
   "Whether to upgrade USB host ?                                   \
\r\n                                                                \
\r\nThis feature is only valid with USB host motherboard.           \
\r\nAfter upgrading, you need to update the pin configuration file. \
";
#else
const char *c_pcOnUpdateUsbMsg = 
   "是否更新USB?                \
\r\n                            \
\r\n此功能只对带USB的主板有效.  \
\r\n更新后需要更新引脚配置文件. \
";
#endif

    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        if( IDYES == AfxMessageBox( c_pcOnUpdateUsbMsg, MB_YESNO ) )
        {
            pstThreadPara->u16PkgIdxStart = 0x4000;
            strcpy( pstThreadPara->acFileName, "xykbms_usb_release.bin" );
            pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
            pstThreadPara->pCButton       = (CButton*)this;
            AfxBeginThread( ThreadUpdateAppUsb, pstThreadPara, THREAD_PRIORITY_HIGHEST, 256*1024, 0, NULL);
        }
    }
}

//////////////////////////////////////////////////////////////////////////
/////////////////////////    恢复配置    /////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CSwUpdateDlg::OnRestoreCfg() 
{
    BYTE au8SendBuf[19];
    CString cMyString;
    DWORD  dwLen;
#if LANGUAGE_ENGLISH
const char *c_pcOnRestoreCfgMsg = 
   "Whether to reset the configuration?                    \
\r\n                                                       \
\r\nNeed to update the pin configuration file after reset. \
";
#else
const char *c_pcOnRestoreCfgMsg = 
   "是否恢复配置                \
\r\n                            \
\r\n恢复后需要更新引脚配置文件. \
";
#endif

    if( IDYES == AfxMessageBox( c_pcOnRestoreCfgMsg, MB_YESNO ) )
    {
        // 打开设备
        if( OpenDevice() )
        {
            return;
        }

        // report ID
        au8SendBuf[0] = 0x02;
        // pkg index
        au8SendBuf[1] = 0x00;
        au8SendBuf[2] = 0x80;
        // data
        memset( au8SendBuf+3, 0xff, 16 );
        // 写入
        if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
        {
            return;
        }

#if LANGUAGE_ENGLISH
        AfxMessageBox("Execution succeed");
#else
        AfxMessageBox("执行成功");
#endif

        CloseDevice();
    }
}

//////////////////////////////////////////////////////////////////////////
///////////////////////    升级配置   ////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

UINT ThreadUpdateCfg(LPVOID pParam)
{
    CProgressCtrl *pProgCtrl      = ((PST_ThreadXYKBMS_PARA)pParam)->pProgCtrl;
    CEdit         *pCEdit         = ((PST_ThreadXYKBMS_PARA)pParam)->pCEdit;
    CString cMyString;
    BYTE au8SendBuf[19];
    BYTE   au8FileBuf[32*1024];
    DWORD  dwLen;
    DWORD  dwFileLen;
    FILE *pFile = NULL;
    unsigned short u16PkgIdx;
    DWORD dwCommRetryCnt;

    // 清零进度条, 禁止所有按钮
    pProgCtrl->SetPos( 0 );
    DisableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    // 打开设备
    if( OpenDevice() )
    {
        goto ThreadUpdateCfg_end;
    }
    // 打开文件
    memcpy( au8FileBuf, &s_stProductCfg, sizeof(s_stProductCfg) );
    dwFileLen = sizeof(s_stProductCfg);

//////////////////////////////////////////////////////////////////////////
    // 使键盘进入接收配置状态
    if( RfChgSta( 0x11 ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto ThreadUpdateCfg_end;
    }

//////////////////////////////////////////////////////////////////////////
    // 顺序发送
    u16PkgIdx = 0;
    while( 1 )
    {
        // 更新进度条
        pProgCtrl->SetPos( u16PkgIdx*16*100 / dwFileLen );

        // report ID
        au8SendBuf[0] = 0x02;
        // 是否是最后一包
        if( u16PkgIdx >= dwFileLen/16 )
        {
            // 为兼容老boot程序, 新image要求2K对齐
            // 发送完成标志, 否则键盘无法写入最后一页
            // pkg index
            au8SendBuf[1] = u16PkgIdx & 0xff;
            au8SendBuf[2] = u16PkgIdx >> 8;
            // data
            memset( au8SendBuf+3, 0xff, 16 );
            // 写入
            if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
            {
                goto ThreadUpdateCfg_end;
            }

#if LANGUAGE_ENGLISH
            AfxMessageBox("Execution succeed");
#else
            AfxMessageBox("执行成功");
#endif
            break;
        }
        else
        {   // 不是最后一包
            // data
            memcpy( au8SendBuf+3, au8FileBuf+u16PkgIdx*16, 16 );
            // pkg index
            au8SendBuf[1] = u16PkgIdx & 0xff;
            au8SendBuf[2] = u16PkgIdx >> 8;

            // 写入接收器
            dwCommRetryCnt = COMM_RETRY_CNT_MAX;
ThreadUpdateCfg_Retry:
            if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
            {
                goto ThreadUpdateCfg_end;
            }
        }

        // 获取期望的u16PkgIdx
        dwCommRetryCnt --;
        if( DeviceReadFile( au8SendBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) ) // 1字节ID, 18字节DATA
        {
            if( dwCommRetryCnt )
            {
                goto ThreadUpdateCfg_Retry;
            }
            else
            {
                goto ThreadUpdateCfg_end;
            }
        }
        // 顺序递增或指定u16PkgIdx
        if( (au8SendBuf[1]==0x11) && au8SendBuf[2]==0x22)
        {
            u16PkgIdx ++;
        }
        else
        {
            u16PkgIdx = au8SendBuf[1] + (au8SendBuf[2]<<8);
        }
        u16PkgIdx &= 0x3fff;
    }

//////////////////////////////////////////////////////////////////////////
ThreadUpdateCfg_end:
    // 关闭资源
    CloseDevice();

    // 清零进度条, 允许所有按钮
    pProgCtrl->SetPos( 0 );
    EnableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    delete pParam;

    return 0;
}

int CSwUpdateDlg::ParseDispConfig( void )
{
    CSliderCtrl   *pSlidCtrl_MoveSpeed  = (CSliderCtrl*)GetDlgItem(IDC_SLIDER1);
    CSliderCtrl   *pSlidCtrl_WheelSpeed = (CSliderCtrl*)GetDlgItem(IDC_SLIDER2);
    CString cMyString;

    // 初始化功能参数
    s_stProductCfg.m_u16TpBaudrate        = 14400;                         // 小红点波特率

    // 蓝牙设备名称
    GetDlgItemText( IDC_EDIT4, cMyString );
    if( cMyString.GetLength() < 1 )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Bluetooth name is too short");
#else
        AfxMessageBox("蓝牙名字过短");
#endif
        return -1;
    }
    if( cMyString.GetLength() > 14 )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Bluetooth name is too long, up to 14 bytes");
#else
        AfxMessageBox("蓝牙名字过长, 最长14个字节");
#endif
        return -1;
    }
    strcpy( s_stProductCfg.m_acBleName , cMyString );
    // 自动关机时间
    GetDlgItemText( IDC_EDIT1, cMyString );
    s_stProductCfg.m_u16PwrOffTicks = atoi( cMyString );
    // 小红点自动关闭时间
    GetDlgItemText( IDC_EDIT3, cMyString );
    s_stProductCfg.m_u16TpPwrOffTicks = atoi( cMyString );

    // 无线连接
    GetDlgItemText( IDC_COMBO1, cMyString );
    if( !strcmp( cMyString, "BT4" ) )
    {
        s_stProductCfg.m_u8RadioMode = RADIO_MODE_BLE;
    }
    else if( !strcmp( cMyString, "USB" ) )
    {
        s_stProductCfg.m_u8RadioMode = RADIO_MODE_GAZELL;
    }
    else if( !strcmp( cMyString, "URT" ) )
    {
        s_stProductCfg.m_u8RadioMode = RADIO_MODE_URT;
    }
    else
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("RF mode is wrong");
#else
        AfxMessageBox("无线模式不对");
#endif
        return -1;
    }
    // RfCh
    GetDlgItemText( IDC_COMBO2, cMyString );
    s_stProductCfg.m_u8RadioCentralNum = atoi( cMyString );
    s_stProductCfg.m_u8RadioCentralNum -= 1;
    if( s_stProductCfg.m_u8RadioCentralNum >= RADIO_RFCH_NUM )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Wrong RF channel");
#else
        AfxMessageBox("无线信道不对");
#endif
        return -1;
    }

    // tp移动速度
    s_stProductCfg.m_u8TpMoveSpeed = pSlidCtrl_MoveSpeed ->GetPos();
    // tp滚轮速度
    s_stProductCfg.m_i8WheelSpeed  = pSlidCtrl_WheelSpeed->GetPos();

    // tp中键模拟滚轮
    if( ((CButton *)GetDlgItem( IDC_CHECK2 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_TpWheelEnable;    // 使能中键滚轮
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_TpWheelEnable;   // 禁止中键滚轮
    }
    // tp中键双击模拟Backspace
    if( ((CButton *)GetDlgItem( IDC_CHECK6 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_TpMkBackspace;    // 使能tp中键双击模拟Backspace
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_TpMkBackspace;   // 禁止tp中键双击模拟Backspace
    }
    // 鼠标中键模拟backspace
    if( ((CButton *)GetDlgItem( IDC_CHECK1 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_MsMkBackspace;    // 使能鼠标中键模拟backspace
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_MsMkBackspace;   // 禁止鼠标中键模拟backspace
    }
    // 关机后保留LED
    if( ((CButton *)GetDlgItem( IDC_CHECK5 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_KeepLedOnSysoff;  // 使能关机后保留LED
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_KeepLedOnSysoff; // 禁止关机后保留LED
    }
    // win键禁止
    if( ((CButton *)GetDlgItem( IDC_CHECK7 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_WinkeyDisable;    // 使能win键禁止
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_WinkeyDisable  ; // 禁止win键禁止
    }
    // 上电时默认的tp电源状态
    if( ((CButton *)GetDlgItem( IDC_CHECK8 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_TpPwrOnPwrUp;     // 使能上电时默认的tp电源状态
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_TpPwrOnPwrUp;    // 禁止上电时默认的tp电源状态
    }
    // 对TP XY取反
    if( ((CButton *)GetDlgItem( IDC_CHECK9 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_TpInvXY;          // 使能对TP XY取反
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_TpInvXY;         // 禁止对TP XY取反
    }
    // 对TP XY取反
    if( ((CButton *)GetDlgItem( IDC_CHECK10 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte0 |= CFG_OPTBYTE_USBLOWPOWER;      // 使能USB接收器模式下无按键进入低功耗状态
    }
    else
    {
        s_stProductCfg.m_u8OptByte0 &= ~CFG_OPTBYTE_USBLOWPOWER;     // 禁止USB接收器模式下无按键进入低功耗状态
    }
    // 禁止正常模式下STA闪烁
    if( ((CButton *)GetDlgItem( IDC_CHECK11 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte1 |= CFG_OPTBYTE_STALEDNOFLASH;    // 使能正常模式下STA闪烁
    }
    else
    {
        s_stProductCfg.m_u8OptByte1 &= ~CFG_OPTBYTE_STALEDNOFLASH;   // 禁止正常模式下STA闪烁
    }
    // STA不闪烁时长灭
    if( ((CButton *)GetDlgItem( IDC_CHECK12 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte1 |= CFG_OPTBYTE_STALEDOFF;        // STA不闪烁时长灭
    }
    else
    {
        s_stProductCfg.m_u8OptByte1 &= ~CFG_OPTBYTE_STALEDOFF;       // STA不闪烁时长亮
    }
    // THINKPAD键盘交换Fn和LCTRL
    if( ((CButton *)GetDlgItem( IDC_CHECK13 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte1 |= CFG_OPTBYTE_TPSWAPFNCTRL;     // 使能THINKPAD键盘交换Fn和LCTRL
    }
    else
    {
        s_stProductCfg.m_u8OptByte1 &= ~CFG_OPTBYTE_TPSWAPFNCTRL;    // 禁止THINKPAD键盘交换Fn和LCTRL
    }
    // 蓝牙配对码(Win7下CSR协议栈需要)
    if( ((CButton *)GetDlgItem( IDC_CHECK14 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte1 |= CFG_OPTBYTE_BlePairCode;      // 使能蓝牙配对码(Win7下CSR协议栈需要)
    }
    else
    {
        s_stProductCfg.m_u8OptByte1 &= ~CFG_OPTBYTE_BlePairCode;     // 禁止蓝牙配对码(Win7下CSR协议栈需要)
    }
    // 只能由特定按键唤醒
    if( ((CButton *)GetDlgItem( IDC_CHECK15 ))->GetCheck() )
    {
        s_stProductCfg.m_u8OptByte1 |= CFG_OPTBYTE_SPECKEYONONLY;    // 使能只能由特定按键唤醒
    }
    else
    {
        s_stProductCfg.m_u8OptByte1 &= ~CFG_OPTBYTE_SPECKEYONONLY;   // 禁止只能由特定按键唤醒
    }

    s_stProductCfg.m_u32CfgCrc = Crc32( 0xffffffff, (const unsigned char *)&s_stProductCfg, CFGCRC_LENGTH );
    s_stProductCfg.m_u32CfgCrc ^= 0xffffffff;

    return 0;
}

void CSwUpdateDlg::OnWriteCfg() 
{
    FILE *pFile = NULL;
    CString cMyString;

    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;

    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        // 更新功能参数, 由配置界面获得
        if( ParseDispConfig() )
        {
            return;
        }
        // 更新板子参数, 由配置文件获得
        if( ((CButton *)GetDlgItem( IDC_CHECK4 ))->GetCheck() )
        {
            // 分析引脚配置文件
#if LANGUAGE_ENGLISH
            if( ParseConfigFile( &(s_stProductCfg.m_u8NumCapPin), "XYKBMS Pin Configuration File (*.cfg)|*.cfg||" ) )
#else
            if( ParseConfigFile( &(s_stProductCfg.m_u8NumCapPin), "XYKBMS引脚配置文件 (*.cfg)|*.cfg||" ) )
#endif
            {
#if LANGUAGE_ENGLISH
                AfxMessageBox( "Pin configuration file open failed" );
#else
                AfxMessageBox( "引脚配置文件打开失败" );
#endif
                return;
            }
            if(    s_stProductCfg.m_au8Pad1[0] != 0xaa
                || s_stProductCfg.m_au8Pad1[1] != 0xbb
                || s_stProductCfg.m_au8Pad1[2] != 0xcc
                || s_stProductCfg.m_au8Pad1[3] != 0xdd )
            {
#if LANGUAGE_ENGLISH
                AfxMessageBox( "Pin configuration file analysis failed" );
#else
                AfxMessageBox( "引脚配置文件分析失败" );
#endif
                return;
            }
            if( s_stProductCfg.m_u8CfgPinVer != CFG_VERSION )
            {
#if LANGUAGE_ENGLISH
                cMyString.Format( "Pin configuration file version error %d", s_stProductCfg.m_u8CfgPinVer );
#else
                cMyString.Format( "引脚配置文件版本不对 %d", s_stProductCfg.m_u8CfgPinVer );
#endif
                AfxMessageBox( cMyString );
                return;
            }

        }

        // 算CRC
        s_stProductCfg.m_u32CfgCrc = Crc32( 0xffffffff, (uint8 *)&s_stProductCfg, CFGCRC_LENGTH );
        s_stProductCfg.m_u32CfgCrc ^= 0xffffffff;

        // 启动线程, 下载配置
        pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
        pstThreadPara->pCButton       = (CButton*)this;
        AfxBeginThread( ThreadUpdateCfg, pstThreadPara, THREAD_PRIORITY_HIGHEST, 256*1024, 0, NULL);

        // 清除 更新引脚配置文件
        ((CButton*)GetDlgItem(IDC_CHECK4))->SetCheck(FALSE);
    }
}

//////////////////////////////////////////////////////////////////////////
////////////////////////    读取配置    //////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void DispConfig( void *pvThis, PRODUCT_CONFIG_T *pstProductCfg )
{
    CSliderCtrl   *pSlidCtrl_MoveSpeed  = (CSliderCtrl*)((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER1);
    CSliderCtrl   *pSlidCtrl_WheelSpeed = (CSliderCtrl*)((CWnd*)pvThis)->GetDlgItem(IDC_SLIDER2);
    FILE *pFile = NULL;
    CString cMyString;

    // 蓝牙设备名称
    cMyString.Format( "%s", pstProductCfg->m_acBleName );
    ((CWnd*)pvThis)->SetDlgItemText(IDC_EDIT4,cMyString);
    // 自动关机时间
    cMyString.Format( "%u", pstProductCfg->m_u16PwrOffTicks );
    ((CWnd*)pvThis)->SetDlgItemText(IDC_EDIT1,cMyString);
    // 小红点自动关闭时间
    cMyString.Format( "%u", pstProductCfg->m_u16TpPwrOffTicks );
    ((CWnd*)pvThis)->SetDlgItemText(IDC_EDIT3,cMyString);

    // 无线连接
    if( pstProductCfg->m_u8RadioMode == RADIO_MODE_BLE )
    {
        cMyString.Format( "%s", "BT4" );
    }
    else if( pstProductCfg->m_u8RadioMode == RADIO_MODE_GAZELL )
    {
        cMyString.Format( "%s", "USB" );
    }
    else if( pstProductCfg->m_u8RadioMode == RADIO_MODE_URT )
    {
        cMyString.Format( "%s", "URT" );
    }
    else
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("RF mode is wrong");
#else
        AfxMessageBox("无线模式不对");
#endif
        return;
    }
    ((CWnd*)pvThis)->SetDlgItemText(IDC_COMBO1,cMyString);
    // RfCh
    cMyString.Format( "%d", pstProductCfg->m_u8RadioCentralNum + 1 );
    ((CWnd*)pvThis)->SetDlgItemText(IDC_COMBO2,cMyString);

    // tp移动速度
    pSlidCtrl_MoveSpeed ->SetRange( 0x50, 0xff );
    pSlidCtrl_MoveSpeed ->SetPos( pstProductCfg->m_u8TpMoveSpeed );
    // tp滚轮速度
    pSlidCtrl_WheelSpeed->SetRange(    1,  15 );
    pSlidCtrl_WheelSpeed->SetPos( pstProductCfg->m_i8WheelSpeed );

    // tp中键模拟滚轮
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_TpWheelEnable )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK2))->SetCheck(FALSE);
    }
    // tp中键双击模拟backspace
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_TpMkBackspace )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK6))->SetCheck(FALSE);
    }
    // 鼠标中键模拟backspace
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_MsMkBackspace )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK1))->SetCheck(FALSE);
    }
    // 关机后保留LED
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_KeepLedOnSysoff )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK5))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK5))->SetCheck(FALSE);
    }
    // win键禁止
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_WinkeyDisable )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK7))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK7))->SetCheck(FALSE);
    }
    // 上电时默认的tp电源状态
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_TpPwrOnPwrUp )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK8))->SetCheck(FALSE);
    }
    // 对TP XY取反
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_TpInvXY  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK9))->SetCheck(FALSE);
    }
    // USB模式允许低功耗
    if( s_stProductCfg.m_u8OptByte0 & CFG_OPTBYTE_USBLOWPOWER  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK10))->SetCheck(FALSE);
    }
    // 正常模式下STA是否闪烁
    if( s_stProductCfg.m_u8OptByte1 & CFG_OPTBYTE_STALEDNOFLASH  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK11))->SetCheck(FALSE);
    }
    // STA不闪烁时长灭
    if( s_stProductCfg.m_u8OptByte1 & CFG_OPTBYTE_STALEDOFF  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12))->SetCheck(FALSE);
    }
    // THINKPAD键盘交换Fn和LCTRL
    if( s_stProductCfg.m_u8OptByte1 & CFG_OPTBYTE_TPSWAPFNCTRL  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK13))->SetCheck(FALSE);
    }
    // 蓝牙配对码(Win7下CSR协议栈需要)
    if( s_stProductCfg.m_u8OptByte1 & CFG_OPTBYTE_BlePairCode  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK14))->SetCheck(FALSE);
    }
    // 只能由特定按键唤醒
    if( s_stProductCfg.m_u8OptByte1 & CFG_OPTBYTE_SPECKEYONONLY  )
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15))->SetCheck(TRUE);
    }
    else
    {
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK15))->SetCheck(FALSE);
    }

    // 更新 STA不闪烁时长灭 按钮状态
    if( ((CButton*)((CWnd*)pvThis)->GetDlgItem( IDC_CHECK11 ))->GetCheck() )
    {   // 使能 STA不闪烁时长灭 按钮
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12))->EnableWindow( TRUE );
    }
    else
    {   // 禁止 STA不闪烁时长灭 按钮
        ((CButton*)((CWnd*)pvThis)->GetDlgItem(IDC_CHECK12))->EnableWindow( FALSE );
    }
}

UINT ThreadReadCfg(LPVOID pParam)
{
    CProgressCtrl *pProgCtrl      = ((PST_ThreadXYKBMS_PARA)pParam)->pProgCtrl;
    CEdit         *pCEdit         = ((PST_ThreadXYKBMS_PARA)pParam)->pCEdit;
    CString cMyString;
    BYTE au8SendBuf[19];
    DWORD  dwLen;
    unsigned short u16PkgIdx;
    PRODUCT_CONFIG_T stProductCfg;
    BYTE *pu8StProductCfg = (BYTE *)(&stProductCfg);
    unsigned long u32CfgCrcCal;
    DWORD dwCommRetryCnt;

    // 清零进度条, 禁止所有按钮
    pProgCtrl->SetPos( 0 );
    DisableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    // 打开设备
    if( OpenDevice() )
    {
        goto ThreadReadCfg_end;
    }

//////////////////////////////////////////////////////////////////////////
    // 使键盘进入发送配置状态
    if( RfChgSta( 0x22 ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto ThreadReadCfg_end;
    }
    
//////////////////////////////////////////////////////////////////////////
    // 顺序接收
    u16PkgIdx = 0;
    while( 1 )
    {
        // 更新进度条
        pProgCtrl->SetPos( u16PkgIdx*8*100 / sizeof(stProductCfg) );

        // report ID
        au8SendBuf[0] = 0x02;
        // pkg index
        au8SendBuf[1] = u16PkgIdx & 0xff;
        au8SendBuf[2] = u16PkgIdx >> 8;

        // 写入接收器
        dwCommRetryCnt = COMM_RETRY_CNT_MAX;
ThreadReadCfg_Retry:
        if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
        {
            goto ThreadReadCfg_end;
        }

        // 读取返回的数据, id + u16PkgIdx + 8字节数据
        dwCommRetryCnt --;
        if( DeviceReadFile( au8SendBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) ) // 1字节ID, 18字节DATA
        {
            if( dwCommRetryCnt )
            {
                goto ThreadReadCfg_Retry;
            }
            else
            {
                goto ThreadReadCfg_end;
            }
        }
        dwLen = (au8SendBuf[1]+(au8SendBuf[2]<<8)) * 8;
        if( dwLen > sizeof(stProductCfg)-8 )
        {
#if LANGUAGE_ENGLISH
            AfxMessageBox("Execution failed, package ID error");
#else
            AfxMessageBox("执行失败, 包ID错误");
#endif

            goto ThreadReadCfg_end;
        }
        memcpy( pu8StProductCfg+dwLen, au8SendBuf+3, 8 );

        // 下一包
        u16PkgIdx = (au8SendBuf[1]+(au8SendBuf[2]<<8));
        u16PkgIdx ++;

        // 是否是最后一包？
        if( u16PkgIdx == sizeof(stProductCfg)/8 )
        {
            // report ID
            au8SendBuf[0] = 0x02;
            // pkg index
            au8SendBuf[1] = 0xff;
            au8SendBuf[2] = 0xff;

            // 写入接收器
            if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
            {
                goto ThreadReadCfg_end;
            }

            // 判断crc值
            u32CfgCrcCal = Crc32( 0xffffffff, (const unsigned char *)&stProductCfg, CFGCRC_LENGTH );
            u32CfgCrcCal ^= 0xffffffff;
            if( stProductCfg.m_u32CfgCrc == u32CfgCrcCal )
            {
                // 检查配置结构体版本
                if( stProductCfg.m_u8CfgVer == CFG_VERSION )
                {   // 读取成功, 保存至静态变量
                    memcpy( &s_stProductCfg, &stProductCfg, sizeof(s_stProductCfg) );
                    // 更新显示
                    DispConfig( ((PST_ThreadXYKBMS_PARA)pParam)->pvThis, &stProductCfg );

                    s_iReadCfgDone = 1;

                    UpdateDispOptForBoardType( ((PST_ThreadXYKBMS_PARA)pParam)->pvThis );
                }
                else
                {
#if LANGUAGE_ENGLISH
                    cMyString.Format( "Wrong keyboard configuration file version %d", stProductCfg.m_u8CfgVer );
#else
                    cMyString.Format( "键盘配置文件版本不对 %d", stProductCfg.m_u8CfgVer );
#endif
                    AfxMessageBox( cMyString );
                }
            }
            else
            {
#if LANGUAGE_ENGLISH
                AfxMessageBox( "Keyboard configuration file verification is wrong, please retry" );
#else
                AfxMessageBox( "键盘配置文件校验不对, 请重新读取" );
#endif
            }

            break;
        }
    }

//////////////////////////////////////////////////////////////////////////
ThreadReadCfg_end:
    // 关闭资源
    CloseDevice();

    // 清零进度条, 允许所有按钮
    pProgCtrl->SetPos( 0 );
    EnableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    SetLastError( 0 );

    delete pParam;

    return 0;
}

void CSwUpdateDlg::OnReadCfg() 
{
    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;

    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
        pstThreadPara->pCButton       = (CButton*)this;
        pstThreadPara->pvThis         = this;
        AfxBeginThread( ThreadReadCfg, pstThreadPara, THREAD_PRIORITY_HIGHEST, 256*1024, 0, NULL);
    }
}

//////////////////////////////////////////////////////////////////////////
////////////////////   下载层             ////////////////////////////////
//////////////////////////////////////////////////////////////////////////
UINT ThreadUpdateKeyCodeLayer(LPVOID pParam)
{
    CProgressCtrl *pProgCtrl      = ((PST_ThreadXYKBMS_PARA)pParam)->pProgCtrl;
    CEdit         *pCEdit         = ((PST_ThreadXYKBMS_PARA)pParam)->pCEdit;
    CString cMyString;
    BYTE au8SendBuf[19];
    BYTE   au8FileBuf[32*1024];
    DWORD  dwLen;
    DWORD  dwFileLen;
    FILE *pFile = NULL;
    unsigned short u16PkgIdx;
    DWORD dwCommRetryCnt;

    // 清零进度条, 禁止所有按钮
    pProgCtrl->SetPos( 0 );
    DisableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    // 打开设备
    if( OpenDevice() )
    {
        goto ThreadUpdateKeyCodeLayer_end;
    }
    // 打开文件
    memcpy( au8FileBuf, s_au8KeyCodeLayerData, sizeof(s_au8KeyCodeLayerData) );
    dwFileLen = sizeof(s_au8KeyCodeLayerData) - 4;  // 去掉校验字节

//////////////////////////////////////////////////////////////////////////
    // 使键盘进入接收层配置状态
    if( RfChgSta( 0x33 ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto ThreadUpdateKeyCodeLayer_end;
    }

//////////////////////////////////////////////////////////////////////////
    // 顺序发送
    u16PkgIdx = 0;
    while( 1 )
    {
        // 更新进度条
        pProgCtrl->SetPos( u16PkgIdx*16*100 / dwFileLen );

        // report ID
        au8SendBuf[0] = 0x02;

        // data
        memcpy( au8SendBuf+3, au8FileBuf+u16PkgIdx*16, 16 );
        // pkg index
        au8SendBuf[1] = u16PkgIdx & 0xff;
        au8SendBuf[2] = u16PkgIdx >> 8;

        // 写入接收器
        dwCommRetryCnt = COMM_RETRY_CNT_MAX;
ThreadUpdateKeyCodeLayer_Retry:
        if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
        {
            goto ThreadUpdateKeyCodeLayer_end;
        }

        // 获取期望的u16PkgIdx
        dwCommRetryCnt --;
        if( DeviceReadFile( au8SendBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) )  // 1字节ID, 18字节DATA
        {
            if( dwCommRetryCnt )
            {
                goto ThreadUpdateKeyCodeLayer_Retry;
            }
            else
            {
                goto ThreadUpdateKeyCodeLayer_end;
            }
        }
        // 下一包ID
        u16PkgIdx = au8SendBuf[1] + (au8SendBuf[2]<<8);

        // 发送完毕？
        if( (DWORD)u16PkgIdx * 16 >= dwFileLen )
        {
            // report ID
            au8SendBuf[0] = 0x02;

            // data
            memset( au8SendBuf+3, 0xff, 16 );
            // pkg index
            au8SendBuf[1] = 0xff;
            au8SendBuf[2] = 0xff;

            // 写入接收器
            if( DeviceWriteFile( au8SendBuf, 1+18, &dwLen ) ) // 1字节ID, 18字节DATA
            {
                goto ThreadUpdateKeyCodeLayer_end;
            }

#if LANGUAGE_ENGLISH
            AfxMessageBox("Execution succeed");
#else
            AfxMessageBox("执行成功");
#endif
            break;
        }
    }

//////////////////////////////////////////////////////////////////////////
ThreadUpdateKeyCodeLayer_end:
    // 关闭资源
    CloseDevice();

    // 清零进度条, 允许所有按钮
    pProgCtrl->SetPos( 0 );
    EnableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );

    delete pParam;

    return 0;
}

void CSwUpdateDlg::OnWriteKeyCodeLayer() 
{
    FILE *pFile = NULL;

    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;

    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        // 分析层配置文件
#if LANGUAGE_ENGLISH
        if( ParseConfigFile( s_au8KeyCodeLayerData, "XYKBMS Layer data file (*.cfg)|*.cfg||" ) )
#else
        if( ParseConfigFile( s_au8KeyCodeLayerData, "XYKBMS层配置文件 (*.cfg)|*.cfg||" ) )
#endif
        {
#if LANGUAGE_ENGLISH
            AfxMessageBox( "Layer data file failed to open" );
#else
            AfxMessageBox( "层配置文件打开失败" );
#endif
            return;
        }
        if(    s_au8KeyCodeLayerData[2048+0] != 0xaa
            || s_au8KeyCodeLayerData[2048+1] != 0xbb
            || s_au8KeyCodeLayerData[2048+2] != 0xcc
            || s_au8KeyCodeLayerData[2048+3] != 0xdd )
        {
#if LANGUAGE_ENGLISH
            AfxMessageBox( "Layer data file Analysis Failed" );
#else
            AfxMessageBox( "层配置文件分析失败" );
#endif
            return;
        }

        // 启动线程, 下载层
        pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
        pstThreadPara->pCButton       = (CButton*)this;
        AfxBeginThread( ThreadUpdateKeyCodeLayer, pstThreadPara, THREAD_PRIORITY_HIGHEST, 256*1024, 0, NULL);
    }
}

//////////////////////////////////////////////////////////////////////////
////////////////////    显示键盘扫描码    ////////////////////////////////
//////////////////////////////////////////////////////////////////////////
UINT ThreadGetKeycode(LPVOID pParam)
{
    CProgressCtrl *pProgCtrl      = ((PST_ThreadXYKBMS_PARA)pParam)->pProgCtrl;
    CEdit         *pCEdit         = ((PST_ThreadXYKBMS_PARA)pParam)->pCEdit;
    CString cMyString;
    BYTE au8SendBuf[19];
    DWORD  dwLen;
    DWORD dwCommRetryCnt;

    // 清零进度条, 禁止所有按钮
    pProgCtrl->SetPos( 0 );
    DisableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );
#if LANGUAGE_ENGLISH
    (((PST_ThreadXYKBMS_PARA)pParam)->pCButton->GetDlgItem(IDC_BUTTON4))->SetWindowText( "Stop read" );
#else
    (((PST_ThreadXYKBMS_PARA)pParam)->pCButton->GetDlgItem(IDC_BUTTON4))->SetWindowText( "停止读取" );
#endif
    (((PST_ThreadXYKBMS_PARA)pParam)->pCButton->GetDlgItem(IDC_BUTTON4))->EnableWindow( TRUE );

    // 打开设备
    if( OpenDevice() )
    {
        goto ThreadGetKeycode_end;
    }

//////////////////////////////////////////////////////////////////////////
    // 使键盘进入发送扫描码状态. 
    if( RfCmdPara( 0x44, NULL, 0, NULL, 0 ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto ThreadGetKeycode_end;
    }

//////////////////////////////////////////////////////////////////////////
    // 循环接收扫描码
    s_iReadingScancode = 1;
    while( 1 )
    {
        // 获取键盘返回的扫描码
        dwCommRetryCnt = COMM_RETRY_CNT_MAX;
        while( dwCommRetryCnt-- )
        {
            if( DeviceReadFile( au8SendBuf, 1+18, &dwLen, dwCommRetryCnt, COMM_RETRY_WAIT_MS ) ) // 1字节ID, 18字节DATA
            {
                if( dwCommRetryCnt == 0 )
                {
                    goto ThreadGetKeycode_end;
                }
            }
            else
            {   // 读取成功
                break;
            }
        }

        cMyString.Format( "ScanCode : %.2x %.2x %.2x %.2x %.2x %.3d %.2d %.2d",
                          au8SendBuf[1], au8SendBuf[2], au8SendBuf[3], au8SendBuf[4],
                          au8SendBuf[5], (signed char)au8SendBuf[6], au8SendBuf[7], au8SendBuf[8] );
        pCEdit->SetWindowText( cMyString );

        // 退出读取扫描码？
        if( s_iBreakRdScanCode )
        {
            break;
        }
    }

//////////////////////////////////////////////////////////////////////////
    // 使键盘退出发送扫描码状态. 
    if( RfCmdPara( 0x45, NULL, 0, NULL, 0 ) )
    {
        goto ThreadGetKeycode_end;
    }

//////////////////////////////////////////////////////////////////////////
ThreadGetKeycode_end:
    CloseDevice();

    // 清零进度条, 允许所有按钮
    pCEdit->SetWindowText("");
    pProgCtrl->SetPos( 0 );
    EnableAllButton( ((PST_ThreadXYKBMS_PARA)pParam)->pCButton );
#if LANGUAGE_ENGLISH
    (((PST_ThreadXYKBMS_PARA)pParam)->pCButton->GetDlgItem(IDC_BUTTON4))->SetWindowText( "Read Scancode" );
#else
    (((PST_ThreadXYKBMS_PARA)pParam)->pCButton->GetDlgItem(IDC_BUTTON4))->SetWindowText( "读扫描码" );
#endif

    s_iReadingScancode = 0;
    delete pParam;

    return 0;
}

void CSwUpdateDlg::OnGetKeycode() 
{
    PST_ThreadXYKBMS_PARA pstThreadPara = new ST_ThreadXYKBMS_PARA;
    if (NULL == pstThreadPara)
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox("Failed to create thread");
#else
        AfxMessageBox("创建线程失败");
#endif
    }
    else
    {
        if( s_iReadingScancode )
        {
            s_iBreakRdScanCode = 1;
        }
        else
        {
            s_iBreakRdScanCode = 0;

            strcpy( pstThreadPara->acFileName, "xykbms_usb_release.bin" );
            pstThreadPara->pProgCtrl      = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS1);
            pstThreadPara->pCButton       = (CButton*)this;
            pstThreadPara->pCEdit         = (CEdit *)GetDlgItem( IDC_EDIT2 );
            AfxBeginThread( ThreadGetKeycode, pstThreadPara, THREAD_PRIORITY_HIGHEST, 0, 0, NULL);
        }
    }
}

//////////////////////////////////////////////////////////////////////////
///////////////////////    启动到BOOT    /////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CSwUpdateDlg::OnGotoBoot() 
{
    CString cMyString;

    // 打开设备
    if( OpenDevice() )
    {
        goto OnGotoBoot_end;
    }

//////////////////////////////////////////////////////////////////////////
    // 发送进入boot命令. 
    if( s_iStm32ToBoot == 5 )
    {   // stm32恢复DFU
        if( RfCmdPara( 0xcd, (uint8 *)"\x11\x22\x33\x44\x55", 5, NULL, 0 ) )
        {
#if LANGUAGE_ENGLISH
            AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
            AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
            goto OnGotoBoot_end;
        }
    }
    else
    {   // 51822进入boot
        if( RfCmdPara( 0xcc, NULL, 0, NULL, 0 ) )
        {
#if LANGUAGE_ENGLISH
            AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
            AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
            goto OnGotoBoot_end;
        }
    }

#if LANGUAGE_ENGLISH
    AfxMessageBox("Execution succeed");
#else
    AfxMessageBox("执行成功");
#endif

//////////////////////////////////////////////////////////////////////////
OnGotoBoot_end:
    CloseDevice();
}

//////////////////////////////////////////////////////////////////////////
////////////////////////    保存配置    //////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CSwUpdateDlg::OnSaveCfg() 
{
	// TODO: Add your control notification handler code here
    FILE *pFile = NULL;
    char  acFilePath[MAX_PATH];   
    char acTempBuf[40][MAX_PATH] = {0};
    int   i;
    CString myString;

    s_iStm32ToBoot ++;
    myString.Format( "%d", s_iStm32ToBoot ); 
    GetDlgItem( IDC_EDIT2 )->SetWindowText( myString );

    if( ParseDispConfig() )
    {
        return;
    }

    strcpy( acFilePath, s_acDefaultDir );
    strcat( acFilePath, "xykbms_config.bin" );

    // 将配置写入文件
    pFile = fopen( acFilePath, "wb" );
    if( pFile == NULL )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Fail to open the file" );
#else
        AfxMessageBox( "打开文件失败" );
#endif
        return;
    }
    SetLastError( 0 );
    fwrite( &s_stProductCfg, 1, sizeof(s_stProductCfg), pFile );
#if LANGUAGE_ENGLISH
    AfxMessageBox( "Configuration saved to \"xykbms_config.bin\" succeeded" );
#else
    AfxMessageBox( "配置保存到\"xykbms_config.bin\"成功" );
#endif

    fclose( pFile );

    RefreshDrives( acTempBuf, &i, 1 );
}

void CSwUpdateDlg::OnHelp() 
{
    MyKBMS_Help dlg;
    
    dlg.DoModal();
}

void CSwUpdateDlg::OnCheck8() 
{
	// TODO: Add your control notification handler code here
    if( s_stProductCfg.m_u8BoardTypeCode == BOARDTYPECODE_TP )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Only valid for none USB host motherboards" );
#else
        AfxMessageBox( "只对无USB主板有效" );
#endif
    }
}

void CSwUpdateDlg::OnCheck5() 
{
	// TODO: Add your control notification handler code here
    if( s_stProductCfg.m_u8BoardTypeCode == BOARDTYPECODE_TP )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Only valid for none USB host motherboards" );
#else
        AfxMessageBox( "只对无USB主板有效" );
#endif
    }
}

void CSwUpdateDlg::OnCheck1() 
{
	// TODO: Add your control notification handler code here
    if( s_stProductCfg.m_u8BoardTypeCode == BOARDTYPECODE_TP )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "Only available for USB host motherboards" );
#else
        AfxMessageBox( "只对有USB主板有效" );
#endif
    }
}

void CSwUpdateDlg::OnReleasedcaptureSlider3(NMHDR* pNMHDR, LRESULT* pResult) 
{
    uint8 u8LedBlPos;
    CSliderCtrl   *pSlidCtrl_LedBl      = (CSliderCtrl*)GetDlgItem(IDC_SLIDER3);
    CString MyString;

    // 打开设备
    if( OpenDevice() )
    {
        goto OnReleasedcaptureSlider3_end;
    }

    // 获取背光状态
    pSlidCtrl_LedBl ->SetRange( 0x00, 0x64 );
    u8LedBlPos = pSlidCtrl_LedBl ->GetPos();

    // 键盘接收背光控制并执行
    if( RfCmdPara( 0x66, &u8LedBlPos, 1, NULL, 0 ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto OnReleasedcaptureSlider3_end;
    }

    // 显示执行成功
#if LANGUAGE_ENGLISH
    MyString.Format( "Execution succeed : %d%%", u8LedBlPos );
#else
    MyString.Format( "执行成功 : %d%%", u8LedBlPos );
#endif
    AfxMessageBox( MyString );

OnReleasedcaptureSlider3_end:
    CloseDevice();

	*pResult = 0;
}

void CSwUpdateDlg::OnGetVersion() 
{
    char acVersion[32];
    CString MyString;

    // 打开设备
    if( OpenDevice() )
    {
        goto OnGetVersion_end;
    }

    // 键盘接收背光控制并执行
    if( RfCmdPara( 0x6b, NULL, 0, (uint8 *)acVersion, sizeof(acVersion) ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto OnGetVersion_end;
    }

    // 显示执行成功
#if LANGUAGE_ENGLISH
    MyString.Format( "Execution succeed : %s", acVersion );
#else
    MyString.Format( "执行成功 : %s", acVersion );
#endif
    AfxMessageBox( MyString );

OnGetVersion_end:
    CloseDevice();
}

void CSwUpdateDlg::OnGetBatVol() 
{
    uint8 au8Ret[32];
    uint32 u32BatVol;
    CString MyString;

    // 打开设备
    if( OpenDevice() )
    {
        goto OnGetBatVol_end;
    }

    // 读取电压
    if( RfCmdPara( 0x6a, NULL, 0, au8Ret, sizeof(au8Ret) ) )
    {
#if LANGUAGE_ENGLISH
        AfxMessageBox( "No keyboard found. If the keyboard goes into a low-power state (Trackpoint is off), press and hold Fn to try again." );
#else
        AfxMessageBox( "未找到键盘. 如果键盘进入低功耗状态(小红点关闭), 请按住Fn键再试." );
#endif
        goto OnGetBatVol_end;
    }

    // 显示执行成功
    u32BatVol = (au8Ret[3]<<24) + (au8Ret[2]<<16) + (au8Ret[1]<<8) + (au8Ret[0]<<0);
#if LANGUAGE_ENGLISH
    MyString.Format( "Execution succeed : %d mV", u32BatVol );
#else
    MyString.Format( "执行成功 : %d mV", u32BatVol );
#endif
    AfxMessageBox( MyString );

OnGetBatVol_end:
    CloseDevice();
}

void CSwUpdateDlg::OnDisStaFlash() 
{
    // 禁止STA闪烁则长灭选项不可选
    if( ((CButton *)GetDlgItem( IDC_CHECK11 ))->GetCheck() )
    {   // 使能 STA不闪烁时长灭 按钮
        GetDlgItem(IDC_CHECK12)->EnableWindow( TRUE );
    }
    else
    {   // 禁止 STA不闪烁时长灭 按钮
        GetDlgItem(IDC_CHECK12)->EnableWindow( FALSE );
    }
}
