/**
  ******************************************************************************
  * @file    usbd_hid.c
  * @author  MCD Application Team
  * @brief   This file provides the HID core functions.
  *
  * @verbatim
  *
  *          ===================================================================
  *                                HID Class  Description
  *          ===================================================================
  *           This module manages the HID class V1.11 following the "Device Class Definition
  *           for Human Interface Devices (HID) Version 1.11 Jun 27, 2001".
  *           This driver implements the following aspects of the specification:
  *             - The Boot Interface Subclass
  *             - The Mouse protocol
  *             - Usage Page : Generic Desktop
  *             - Usage : Joystick
  *             - Collection : Application
  *
  * @note     In HS mode and when the DMA is used, all variables and data structures
  *           dealing with the DMA during the transaction process should be 32-bit aligned.
  *
  *
  *  @endverbatim
  *
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2015 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                      www.st.com/SLA0044
  *
  ******************************************************************************
  */

/* BSPDependencies
- "stm32xxxxx_{eval}{discovery}{nucleo_144}.c"
- "stm32xxxxx_{eval}{discovery}_io.c"
EndBSPDependencies */

/* Includes ------------------------------------------------------------------*/
#include "include/wttc_types.h"
#include "usbd_hid.h"
#include "usbd_ctlreq.h"
#include "app_scheduler.h"

void radio_recv_pack(void * p_event_data, uint16_t event_size);

//////////////////////////////////////////////////////////////////////////

#define INPUT_REPORT_KB_MAX_LEN                   8                         /**< Maximum length of the Input Report characteristic. */
#define INPUT_REPORT_MS_MAX_LEN                   4                         /**< Length of Mouse Input Report containing button data. */
#define INPUT_REPORT_MM_MAX_LEN                   2                         // 多媒体控制器报告长度
#define OUTPUT_REPORT_KB_MAX_LEN                  1                         /**< Maximum length of Output Report. */
#define INOUT_REPORT_XY_MAX_LEN                   18                        // 自定义控制器报告长度   只通过gazell发送，加报告ID一共16字节，由AES加密发送

#define USB_DEVICE_CLASS_HUMAN_INTERFACE            0x03

#define USB_CLASS_DESCRIPTOR_HID                    0x21
#define USB_CLASS_DESCRIPTOR_REPORT                 0x22
#define USB_CLASS_DESCRIPTOR_PHYSICAL_DESCRIPTOR    0x23

#define EP12345_PACKET_SIZE                         64

#define EP1_POLLING_INTERVAL                        1
#define EP2_POLLING_INTERVAL                        1
#define EP3_POLLING_INTERVAL                        1
#define EP4_POLLING_INTERVAL                        1
#define EP5_POLLING_INTERVAL                        1

typedef struct {
     volatile uint8_t bLength;
     volatile uint8_t bDescriptorType;
     volatile uint8_t bcdUSBLo;
     volatile uint8_t bcdUSBHi;
     volatile uint8_t bDeviceClass;
     volatile uint8_t bDeviceSubClass;
     volatile uint8_t bDeviceProtocol;
     volatile uint8_t bMaxPacketSize0;
     volatile uint8_t idVendorLo;
     volatile uint8_t idVendorHi;
     volatile uint8_t idProductLo;
     volatile uint8_t idProductHi;
     volatile uint8_t bcdDeviceLo;
     volatile uint8_t bcdDeviceHi;
     volatile uint8_t iManufacturer;
     volatile uint8_t iProduct;
     volatile uint8_t iSerialNumber;
     volatile uint8_t bNumConfigurations;
} hal_usb_dev_desc_t;

typedef struct {
     volatile uint8_t bLength;
     volatile uint8_t bDescriptorType;
     volatile uint8_t wTotalLengthLo;
     volatile uint8_t wTotalLengthHi;
     volatile uint8_t bNumInterfaces;
     volatile uint8_t bConfigurationValue;
     volatile uint8_t iConfiguration;
     volatile uint8_t bmAttributes;
     volatile uint8_t bMaxPower;
} hal_usb_conf_desc_t;

typedef struct {
     volatile uint8_t bLength;
     volatile uint8_t bDescriptorType;
     volatile uint8_t bInterfaceNumber;
     volatile uint8_t bAlternateSetting;
     volatile uint8_t bNumEndpoints;
     volatile uint8_t bInterfaceClass;
     volatile uint8_t bInterfaceSubClass;
     volatile uint8_t bInterfaceProtocol;
     volatile uint8_t iInterface;
} hal_usb_if_desc_t;

typedef struct {
     volatile uint8_t bLength;
     volatile uint8_t bDescriptorType;
     volatile uint8_t bEndpointAddress;
     volatile uint8_t bmAttributes;
     volatile uint8_t wMaxPacketSizeLo;
     volatile uint8_t wMaxPacketSizeHi;
     volatile uint8_t bInterval;
} hal_usb_ep_desc_t;

typedef struct {
    volatile uint8_t bLength;
    volatile uint8_t bDescriptorType;
    volatile uint8_t bcdHIDLo;
    volatile uint8_t bcdHIDHi;
    volatile uint8_t bCountryCode;
    volatile uint8_t bNumDescriptors;
    volatile uint8_t bDescriptorType2;
    volatile uint8_t wDescriptorLengthLo;
    volatile uint8_t wDescriptorLengthHi;
} hal_usb_hid_desc_t;

typedef struct {
    hal_usb_conf_desc_t conf;

    hal_usb_if_desc_t if0;      // user data
    hal_usb_hid_desc_t hid0;
    hal_usb_ep_desc_t ep1in;
//     hal_usb_ep_desc_t ep2out;

    hal_usb_if_desc_t if1;      // user data
    hal_usb_hid_desc_t hid1;
    hal_usb_ep_desc_t ep3in;

    hal_usb_if_desc_t if2;      // user data
    hal_usb_hid_desc_t hid2;
    hal_usb_ep_desc_t ep4in;
    hal_usb_ep_desc_t ep5out;
} usb_conf_desc_templ_t;

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */


/** @defgroup USBD_HID
  * @brief usbd core module
  * @{
  */

/** @defgroup USBD_HID_Private_TypesDefinitions
  * @{
  */
/**
  * @}
  */


/** @defgroup USBD_HID_Private_Defines
  * @{
  */

/**
  * @}
  */


/** @defgroup USBD_HID_Private_Macros
  * @{
  */
/**
  * @}
  */




/** @defgroup USBD_HID_Private_FunctionPrototypes
  * @{
  */


static uint8_t  USBD_HID_Init(USBD_HandleTypeDef *pdev,
                              uint8_t cfgidx);
static uint8_t  USBD_HID_Deinit(USBD_HandleTypeDef *pdev,
                              uint8_t cfgidx);

static uint8_t  USBD_HID_Setup(USBD_HandleTypeDef *pdev,
                               USBD_SetupReqTypedef *req);

static uint8_t  *USBD_HID_GetFSCfgDesc(uint16_t *length);

static uint8_t  *USBD_HID_GetHSCfgDesc(uint16_t *length);

static uint8_t  *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length);

static uint8_t  *USBD_HID_GetDeviceQualifierDesc(uint16_t *length);

static uint8_t  USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t  USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t USBD_HID_EP0_RxReady(struct _USBD_HandleTypeDef *pdev);

/**
  * @}
  */

uint8_t g_au8Ep5RecvBuf[EP12345_PACKET_SIZE];
uint8_t g_au8Ep0RecvBuf[1];

__ALIGN_BEGIN const uint8_t g_usb_hid_report_data0[] __ALIGN_END = 
{
//-------------键盘部分报告描述符----------------
    //表示用途页为通用桌面设备
    0x05, 0x01,                    // USAGE_PAGE (Generic Desktop)
    //表示用途为键盘
    0x09, 0x06,                    // USAGE (Keyboard)

        //表示应用集合，必须要以END_COLLECTION来结束它，见最后的END_COLLECTION
        0xa1, 0x01,                    // COLLECTION (Application)
        // boot 模式不需要report ID
//         //报告ID（报告ID 0是保留的）
//         0x85, 0x01, //Report ID (1)
        //表示用途页为按键
        0x05, 0x07,                    //   USAGE_PAGE (Keyboard)

        //下面这这几项描述了一个输入用的字段，总共为8个bits，每个bit表示一个按键
        //分别从左ctrl键到右GUI键。这8个bits刚好构成一个字节，它位于报告的第一个字节。
        //它的最低位，即bit-0对应着左ctrl键，如果返回的数据该位为1，则表示左ctrl键被按下，
        //否则，左ctrl键没有按下。最高位，即bit-7表示右GUI键的按下情况。中间的几个位，
        //需要根据HID协议中规定的用途页表（HID Usage Tables）来确定。这里通常用来表示
        //特殊键，例如ctrl，shift，del键等 
        //用途最小值，这里为左ctrl键
        0x19, 0xe0,                    //   USAGE_MINIMUM (Keyboard LeftControl)
        //用途最大值，这里为右GUI键，即window键
        0x29, 0xe7,                    //   USAGE_MAXIMUM (Keyboard Right GUI)
        //逻辑最小值为0
        0x15, 0x00,                    //   LOGICAL_MINIMUM (0)
        //逻辑最大值为1
        0x25, 0x01,                    //   LOGICAL_MAXIMUM (1)
        //报告的个数为8，即总共有8个bits
        0x95, 0x08,                    //   REPORT_COUNT (8)
        //报告大小（即这个字段的宽度）为1bit，所以前面的逻辑最小值为0，逻辑最大值为1
        0x75, 0x01,                    //   REPORT_SIZE (1)
        //输入用，变量，值，绝对值。像键盘这类一般报告绝对值，
        //而鼠标移动这样的则报告相对值，表示鼠标移动多少
        0x81, 0x02,                    //   INPUT (Data,Var,Abs)

        //下面这8个bit是常量，设备必须返回0
        //这样的数据段个数为1
        0x95, 0x01,                    //   REPORT_COUNT (1)
        //每个段长度为8bits
        0x75, 0x08,                    //   REPORT_SIZE (8)
        //输入用，常量，值，绝对值
        0x81, 0x03,                    //   INPUT (Cnst,Var,Abs)

        //以下定义了6个8bit宽的数组，每个8bit（即一个字节）用来表示一个按键，所以可以同时
        //有6个按键按下。没有按键按下时，全部返回0。如果按下的键太多，导致键盘扫描系统
        //无法区分按键时，则全部返回0x01，即6个0x01。如果有一个键按下，则这6个字节中的第一
        //个字节为相应的键值（具体的值参看HID Usage Tables），如果两个键按下，则第1、2两个
        //字节分别为相应的键值，以次类推。
        //用途页为按键
        0x05, 0x07,                    //   USAGE_PAGE (Keyboard)
        //使用最小值为0
        0x19, 0x00,                    //   USAGE_MINIMUM (Reserved (no event indicated))
        //使用最大值为0xff
        0x29, 0xff,                    //   USAGE_MAXIMUM (Keyboard Application)
        //逻辑最小值0
        0x15, 0x00,                    //   LOGICAL_MINIMUM (0)
        //逻辑最大值255
        0x25, 0xFF,                    //   LOGICAL_MAXIMUM (255)
        //报告个数为6
        0x95, 0x06,                    //   REPORT_COUNT (6)
        //每个段大小为8bits
        0x75, 0x08,                    //   REPORT_SIZE (8)
        //输入用，变量，数组，绝对值
        0x81, 0x00,                    //   INPUT (Data,Ary,Abs)

        // 下面定义了5bit输出，控制键盘LED
        //用途是LED，即用来控制键盘上的LED用的，因此下面会说明它是输出用
        0x05, 0x08,                    //   USAGE_PAGE (LEDs)
        //用途最小值是Num Lock，即数字键锁定灯
        0x19, 0x01,                    //   USAGE_MINIMUM (Num Lock)
        //用途最大值是Kana，这个是什么灯我也不清楚^_^
        0x29, 0x05,                    //   USAGE_MAXIMUM (Kana)
        //这样的数据段个数为5
        0x95, 0x05,                    //   REPORT_COUNT (5)
        //每个段大小为1bit
        0x75, 0x01,                    //   REPORT_SIZE (1)
        //如前面所说，这个字段是输出用的，用来控制LED。变量，值，绝对值。
        //1表示灯亮，0表示灯灭
        0x91, 0x02,                    //   OUTPUT (Data,Var,Abs)

        //由于要按字节对齐，而前面控制LED的只用了5个bit，
        //所以后面需要附加3个不用bit，设置为常量。
        //这样的数据段个数为1
        0x95, 0x01,                    //   REPORT_COUNT (1)
        //每个段大小为3bits
        0x75, 0x03,                    //   REPORT_SIZE (3)
        //输出用，常量，值，绝对
        0x91, 0x03,                    //   OUTPUT (Cnst,Var,Abs)    

        //关集合，跟上面的对应
        0xc0 ,                          // END_COLLECTION
};

const uint8_t g_usb_hid_report_data1[] = 
{
//-----------------------鼠标部分报告描述符----------------------------
    //通用桌面设备
    0x05, 0x01, // USAGE_PAGE (Generic Desktop)
    //鼠标
    0x09, 0x02, // USAGE (Mouse)

        //集合
        0xa1, 0x01, // COLLECTION (Application)
        // boot 模式不需要report ID
//         //报告ID（报告ID 0是保留的）
//         0x85, 0x01, // 报告ID (1)
        //指针设备
        0x09, 0x02, // USAGE (Mouse)

            //集合
            0xa1, 0x00, // COLLECTION (Physical)

            //按键
            0x05, 0x09, // USAGE_PAGE (Button)
            //使用最小值1
            0x19, 0x01, // USAGE_MINIMUM (Button 1)
            //使用最大值3。1表示左键，2表示右键，3表示中键
            0x29, 0x03, // USAGE_MAXIMUM (Button 3)
            //逻辑最小值0
            0x15, 0x00, // LOGICAL_MINIMUM (0)
            //逻辑最大值1
            0x25, 0x01, // LOGICAL_MAXIMUM (1)
            //数量为3
            0x95, 0x03, // REPORT_COUNT (3)
            //大小为1bit
            0x75, 0x01, // REPORT_SIZE (1)
            //输入，变量，数值，绝对值
            //以上3个bit分别表示鼠标的三个按键情况，最低位（bit-0）为左键
            //bit-1为右键，bit-2为中键，按下时对应的位值为1，释放时对应的值为0
            0x81, 0x02, // INPUT (Data,Var,Abs)

            //填充5个bit，补足一个字节
            0x95, 0x01, // REPORT_COUNT (1)
            0x75, 0x05, // REPORT_SIZE (5)
            0x81, 0x03, // INPUT (Cnst,Var,Abs)

            //用途页为通用桌面
            0x05, 0x01, // USAGE_PAGE (Generic Desktop)
            //用途为X
            0x09, 0x30, // USAGE (X)
            //用途为Y
            0x09, 0x31, // USAGE (Y)
            //用途为滚轮
            0x09, 0x38, // USAGE (Wheel)
            //逻辑最小值为-127
            0x15, 0x81, // LOGICAL_MINIMUM (-127)
            //逻辑最大值为+127
            0x25, 0x7f, // LOGICAL_MAXIMUM (127)
            //数量为3个，即分别代表x,y,滚轮
            0x95, 0x03, // REPORT_COUNT (3)
            //大小为8个bits
            0x75, 0x08, // REPORT_SIZE (8)
            //输入，变量，值，相对值
            0x81, 0x06, // INPUT (Data,Var,Rel)

            //关集合
            0xc0, // END_COLLECTION

        0xc0, // END_COLLECTION
};

const uint8_t g_usb_hid_report_data2[] = 
{
//-----------------------多媒体部分报告描述符----------------------------
    0x05, 0x0c,         // USAGE_PAGE (Consumer Page)
    0x09, 0x01,         // USAGE (Consumer Control)

        0xa1, 0x01,         // COLLECTION (Application)
        0x85, 0x01,         // Report ID (1)

        0x15, 0x00,         // LOGICAL_MINIMUM (0)
        0x26, 0x80, 0x03,   // LOGICAL_MAXIMUM (0380H) 
        0x19, 0x00,         // Usage Minimum (0)
        0x2a, 0x80, 0x03,   // Usage Maximum (0380H)
        0x75, 0x10,         // REPORT_SIZE (0x10) 2*16bit=2byte
        0x95, 0x01,         // REPORT_COUNT (1) 
        0x81, 0x00,         // Input (Data,Ary,Abs) 可变量，数组，绝对值 

        0xc0,               // END_COLLECTION

//-----------------------自定义部分报告描述符----------------------------
    0x06, 0x00, 0xff,   // USAGE_PAGE (Vendor defined page 1)
    0x09, 0x00,         // USAGE (Vendor Usage 1)

        0xa1, 0x01,         // COLLECTION (Application)
        0x85, 0x02,         // Report ID (2)

        0x15, 0x00,         // LOGICAL_MINIMUM (0)
        0x25, 0xff,         // LOGICAL_MAXIMUM (255)
        0x75, 0x08,         // REPORT_SIZE (8 bit)
        0x95, 18,           // REPORT_COUNT （18字节，两字节序列号，16字节数据）
        0x09, 0x00,         // USAGE (Vendor Usage 1)
        0x81, 0x02,         // INPUT (Data,Var,Abs)
        0x09, 0x00,         // USAGE (Vendor Usage 1)
        0x91, 0x02,         // OUTPUT (Data,Var,Abs)

        0xc0                // END_COLLECTION
};

/** @defgroup USBD_HID_Private_Variables
  * @{
  */

USBD_ClassTypeDef  USBD_HID =
{
  USBD_HID_Init,
  USBD_HID_Deinit,
  USBD_HID_Setup,
  NULL,                 /*EP0_TxSent*/
  USBD_HID_EP0_RxReady, /*EP0_RxReady*/
  USBD_HID_DataIn,      /*DataIn*/
  USBD_HID_DataOut,     /*DataOut*/
  NULL, /*SOF */
  NULL,
  NULL,
  USBD_HID_GetHSCfgDesc,
  USBD_HID_GetFSCfgDesc,
  USBD_HID_GetOtherSpeedCfgDesc,
  USBD_HID_GetDeviceQualifierDesc,
};

/* USB HID device FS Configuration Descriptor */
__ALIGN_BEGIN static const usb_conf_desc_templ_t USBD_HID_CfgFSDesc  __ALIGN_END =
{
    // configuration_descriptor 
    {
    sizeof(hal_usb_conf_desc_t),          // Length
    USB_DESC_TYPE_CONFIGURATION,          // Type                             
    LOBYTE(sizeof(usb_conf_desc_templ_t)),  // Totallength
    HIBYTE(sizeof(usb_conf_desc_templ_t)),  // Totallength
    0x03,                                 // NumInterfaces          Number of interfaces supported by this configuration
    0x01,                                 // bConfigurationValue    Value to use as an argument to the SetConfiguration() request to select this configuration
    0x00,                                 // iConfiguration         Index of string descriptor describing this configuration
    0xa0,                                 // bmAttributes (0xa0 Enable Remote Wakeup at the moment)
    0x32,                                 // MaxPower (in 2mA units) = 100 * 2mA
    },

//-----------------------------------------------------------------------------
// HID Data interface descriptors
//-----------------------------------------------------------------------------
    //////////////////////////////////////////////////////////////////////////
    // Interface descriptor 0 boot keyboard
    {
    sizeof(hal_usb_if_desc_t),            // bLength
    USB_DESC_TYPE_INTERFACE,              // bDescriptorType
    0x00,                                 // bInterfaceNumber       Number of this interface. Zero-based value identifying the index in the array of concurrent interfaces supported by this configuration.
    0x00,                                 // bAlternateSetting      Value used to select this alternate setting for the interface identified in the prior field 
    0x01,                                 // bNumEndpoints          Number of endpoints used by this interface (excluding endpoint zero). If this value is zero, this interface only uses the Default Control Pipe.
    USB_DEVICE_CLASS_HUMAN_INTERFACE,     // bInterfaceClass        Class code (assigned by the USB-IF).
    0x01,                                 // bInterfaceSubClass     Subclass code (assigned by the USB-IF).
    0x01,                                 // bInterfaceProtocol     Protocol code (assigned by the USB).
    0x00,                                 // iInterface             Index of string descriptor describing this interface
    },

    // HID descriptor
    {
    sizeof(hal_usb_hid_desc_t),           // bLength
    USB_CLASS_DESCRIPTOR_HID,             // bDescriptorType
    LOBYTE(0x0110),                       // bcdHID -  HID Spec 1.11
    HIBYTE(0x0110),                       // bcdHID -  HID Spec 1.11
    0x00,                                 // bCountryCode 
    0x01,                                 // bNumDescriptors - Number of HID class descriptors to follow
    USB_CLASS_DESCRIPTOR_REPORT,          // bDescriptorType - Report descriptor type 
    LOBYTE(sizeof(g_usb_hid_report_data0)), // wDescriptorLength - Report descriptor length
    HIBYTE(sizeof(g_usb_hid_report_data0)), // wDescriptorLength - Report descriptor length
    },

    // Endpoint Descriptor EP1IN 
    {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_TYPE_ENDPOINT,               // bDescriptorType
    0x81,                                 // bEndpointAddress
    USBD_EP_TYPE_INTR,                    // bmAttributes
    LOBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    HIBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    EP1_POLLING_INTERVAL,                 // bInterval              
    },

//     // Endpoint Descriptor EP2OUT 
//     {
//     sizeof(hal_usb_ep_desc_t),            // bLength
//     USB_DESC_ENDPOINT,                    // bDescriptorType
//     0x02,                                 // bEndpointAddress
//     USB_ENDPOINT_TYPE_INTERRUPT,          // bmAttributes
//     SWAP(EP12345_PACKET_SIZE),            // wMaxPacketSize
//     EP2_POLLING_INTERVAL,                 // bInterval
//     },

//////////////////////////////////////////////////////////////////////////
    // Interface descriptor 1 boot mouse
    {
    sizeof(hal_usb_if_desc_t),            // bLength
    USB_DESC_TYPE_INTERFACE,              // bDescriptorType
    0x01,                                 // bInterfaceNumber       Number of this interface. Zero-based value identifying the index in the array of concurrent interfaces supported by this configuration.
    0x00,                                 // bAlternateSetting      Value used to select this alternate setting for the interface identified in the prior field 
    0x01,                                 // bNumEndpoints          Number of endpoints used by this interface (excluding endpoint zero). If this value is zero, this interface only uses the Default Control Pipe.
    USB_DEVICE_CLASS_HUMAN_INTERFACE,     // bInterfaceClass        Class code (assigned by the USB-IF).
    0x01,                                 // bInterfaceSubClass     Subclass code (assigned by the USB-IF).
    0x02,                                 // bInterfaceProtocol     Protocol code (assigned by the USB).
    0x00,                                 // iInterface             Index of string descriptor describing this interface
    },

    // HID descriptor
    {
    sizeof(hal_usb_hid_desc_t),           // bLength
    USB_CLASS_DESCRIPTOR_HID,             // bDescriptorType
    LOBYTE(0x0110),                       // bcdHID -  HID Spec 1.11
    HIBYTE(0x0110),                       // bcdHID -  HID Spec 1.11
    0x00,                                 // bCountryCode 
    0x01,                                 // bNumDescriptors - Number of HID class descriptors to follow
    USB_CLASS_DESCRIPTOR_REPORT,          // bDescriptorType - Report descriptor type 
    LOBYTE(sizeof(g_usb_hid_report_data1)), // wDescriptorLength - Report descriptor length
    HIBYTE(sizeof(g_usb_hid_report_data1)), // wDescriptorLength - Report descriptor length
    },

    // Endpoint Descriptor EP3IN 
    {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_TYPE_ENDPOINT,               // bDescriptorType
    0x83,                                 // bEndpointAddress
    USBD_EP_TYPE_INTR,                    // bmAttributes
    LOBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    HIBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    EP3_POLLING_INTERVAL,                 // bInterval
    },

    //////////////////////////////////////////////////////////////////////////
    // Interface descriptor 2 report consumer
    {
    sizeof(hal_usb_if_desc_t),            // bLength
    USB_DESC_TYPE_INTERFACE,              // bDescriptorType
    0x02,                                 // bInterfaceNumber       Number of this interface. Zero-based value identifying the index in the array of concurrent interfaces supported by this configuration.
    0x00,                                 // bAlternateSetting      Value used to select this alternate setting for the interface identified in the prior field 
    0x02,                                 // bNumEndpoints          Number of endpoints used by this interface (excluding endpoint zero). If this value is zero, this interface only uses the Default Control Pipe.
    USB_DEVICE_CLASS_HUMAN_INTERFACE,     // bInterfaceClass        Class code (assigned by the USB-IF).
    0x00,                                 // bInterfaceSubClass     Subclass code (assigned by the USB-IF).
    0x00,                                 // bInterfaceProtocol     Protocol code (assigned by the USB).
    0x00,                                 // iInterface             Index of string descriptor describing this interface
    },

    // HID descriptor
    {
    sizeof(hal_usb_hid_desc_t),           // bLength
    USB_CLASS_DESCRIPTOR_HID,             // bDescriptorType
    LOBYTE(0x0110),                       // bcdHID -  HID Spec 1.11
    HIBYTE(0x0110),                       // bcdHID -  HID Spec 1.11
    0x00,                                 // bCountryCode 
    0x01,                                 // bNumDescriptors - Number of HID class descriptors to follow
    USB_CLASS_DESCRIPTOR_REPORT,          // bDescriptorType - Report descriptor type 
    LOBYTE(sizeof(g_usb_hid_report_data2)), // wDescriptorLength - Report descriptor length
    HIBYTE(sizeof(g_usb_hid_report_data2)), // wDescriptorLength - Report descriptor length
    },

    // Endpoint Descriptor EP4IN 
    {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_TYPE_ENDPOINT,               // bDescriptorType
    0x84,                                 // bEndpointAddress
    USBD_EP_TYPE_INTR,                    // bmAttributes
    LOBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    HIBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    EP4_POLLING_INTERVAL,                 // bInterval
    },

    // Endpoint Descriptor EP5OUT 
    {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_TYPE_ENDPOINT,               // bDescriptorType
    0x05,                                 // bEndpointAddress
    USBD_EP_TYPE_INTR,                    // bmAttributes
    LOBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    HIBYTE(EP12345_PACKET_SIZE),          // wMaxPacketSize
    EP5_POLLING_INTERVAL,                 // bInterval
    },
};

/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static const uint8_t USBD_HID_Desc[]  __ALIGN_END  =
{
  /* 18 */
  0x09,         /*bLength: HID Descriptor size*/
  HID_DESCRIPTOR_TYPE, /*bDescriptorType: HID*/
  0x11,         /*bcdHID: HID Class Spec release number*/
  0x01,
  0x00,         /*bCountryCode: Hardware target country*/
  0x01,         /*bNumDescriptors: Number of HID class descriptors to follow*/
  0x22,         /*bDescriptorType*/
  0,//sizeof(HID_MOUSE_ReportDesc),/*wItemLength: Total length of Report descriptor*/
  0x00,
};

/* USB Standard Device Descriptor */
__ALIGN_BEGIN static const uint8_t USBD_HID_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC]  __ALIGN_END =
{
  USB_LEN_DEV_QUALIFIER_DESC,
  USB_DESC_TYPE_DEVICE_QUALIFIER,
  0x00,
  0x02,
  0x00,
  0x00,
  0x00,
  0x40,
  0x01,
  0x00,
};

/**
  * @}
  */

/** @defgroup USBD_HID_Private_Functions
  * @{
  */

/**
  * @brief  USBD_HID_Init
  *         Initialize the HID interface
  * @param  pdev: device instance
  * @param  cfgidx: Configuration index
  * @retval status
  */
static uint8_t  USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  /* Open EP IN */
  USBD_LL_OpenEP(pdev, 0x81, USBD_EP_TYPE_INTR, EP12345_PACKET_SIZE);
  USBD_LL_OpenEP(pdev, 0x83, USBD_EP_TYPE_INTR, EP12345_PACKET_SIZE);
  USBD_LL_OpenEP(pdev, 0x84, USBD_EP_TYPE_INTR, EP12345_PACKET_SIZE);
  USBD_LL_OpenEP(pdev, 0x05, USBD_EP_TYPE_INTR, EP12345_PACKET_SIZE);
  pdev->ep_in[0x81 & 0xFU].is_used = 1U;
  pdev->ep_in[0x83 & 0xFU].is_used = 1U;
  pdev->ep_in[0x84 & 0xFU].is_used = 1U;
  pdev->ep_out[0x05 & 0xFU].is_used = 1U;

  USBD_LL_PrepareReceive( pdev, 0x05, g_au8Ep5RecvBuf, EP12345_PACKET_SIZE );

  pdev->pClassData = USBD_malloc(sizeof(USBD_HID_HandleTypeDef));

  if (pdev->pClassData == NULL)
  {
    return USBD_FAIL;
  }

  ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;

  return USBD_OK;
}

static uint8_t  USBD_HID_Deinit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  /* Close EP IN */
  USBD_LL_CloseEP(pdev, 0x81 );
  USBD_LL_CloseEP(pdev, 0x83 );
  USBD_LL_CloseEP(pdev, 0x84 );
  USBD_LL_CloseEP(pdev, 0x05 );
  pdev->ep_in[0x81 & 0xFU].is_used = 0U;
  pdev->ep_in[0x83 & 0xFU].is_used = 0U;
  pdev->ep_in[0x84 & 0xFU].is_used = 0U;
  pdev->ep_out[0x05 & 0xFU].is_used = 0U;

  if (pdev->pClassData != NULL)
  {
    USBD_free(pdev->pClassData);
  }

  return USBD_OK;
}

/**
  * @brief  USBD_HID_Setup
  *         Handle the HID specific requests
  * @param  pdev: instance
  * @param  req: usb requests
  * @retval status
  */
static uint8_t  USBD_HID_Setup(USBD_HandleTypeDef *pdev,
                               USBD_SetupReqTypedef *req)
{
  USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *) pdev->pClassData;
  uint16_t len = 0U;
  uint8_t *pbuf = NULL;
  uint16_t status_info = 0U;
  USBD_StatusTypeDef ret = USBD_OK;

  switch (req->bmRequest & USB_REQ_TYPE_MASK)
  {
    case USB_REQ_TYPE_CLASS :
      switch (req->bRequest)
      {
        case HID_REQ_SET_PROTOCOL:
          hhid->Protocol = (uint8_t)(req->wValue);
          break;

        case HID_REQ_GET_PROTOCOL:
          USBD_CtlSendData(pdev, (uint8_t *)(void *)&hhid->Protocol, 1U);
          break;

        case HID_REQ_SET_IDLE:
          hhid->IdleState = (uint8_t)(req->wValue >> 8);
          break;

        case HID_REQ_GET_IDLE:
          USBD_CtlSendData(pdev, (uint8_t *)(void *)&hhid->IdleState, 1U);
          break;

        case HID_REQ_SET_REPORT:
            USBD_CtlPrepareRx( pdev, g_au8Ep0RecvBuf, sizeof(g_au8Ep0RecvBuf) );
            break;

        default:
          USBD_CtlError(pdev, req);
          ret = USBD_FAIL;
          break;
      }
      break;
    case USB_REQ_TYPE_STANDARD:
      switch (req->bRequest)
      {
        case USB_REQ_GET_STATUS:
          if (pdev->dev_state == USBD_STATE_CONFIGURED)
          {
            USBD_CtlSendData(pdev, (uint8_t *)(void *)&status_info, 2U);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
          }
          break;

        case USB_REQ_GET_DESCRIPTOR:
          if (req->wValue >> 8 == HID_REPORT_DESC)
          {
            switch( req->wIndex )
            {
            case 0:
              len = MIN(sizeof(g_usb_hid_report_data0), req->wLength);
              pbuf = (uint8_t *)g_usb_hid_report_data0;
              break;
            case 1:
              len = MIN(sizeof(g_usb_hid_report_data1), req->wLength);
              pbuf = (uint8_t *)g_usb_hid_report_data1;
              break;
            case 2:
              len = MIN(sizeof(g_usb_hid_report_data2), req->wLength);
              pbuf = (uint8_t *)g_usb_hid_report_data2;
              break;
            default:
              break;
            }
          }
          else if (req->wValue >> 8 == HID_DESCRIPTOR_TYPE)
          {
            pbuf = (uint8_t *)USBD_HID_Desc;
            len = MIN(sizeof(USBD_HID_Desc), req->wLength);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
          }
          USBD_CtlSendData(pdev, pbuf, len);
          break;

        case USB_REQ_GET_INTERFACE :
          if (pdev->dev_state == USBD_STATE_CONFIGURED)
          {
            USBD_CtlSendData(pdev, (uint8_t *)(void *)&hhid->AltSetting, 1U);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
          }
          break;

        case USB_REQ_SET_INTERFACE :
          if (pdev->dev_state == USBD_STATE_CONFIGURED)
          {
            hhid->AltSetting = (uint8_t)(req->wValue);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
          }
          break;

        default:
          USBD_CtlError(pdev, req);
          ret = USBD_FAIL;
          break;
      }
      break;

    default:
      USBD_CtlError(pdev, req);
      ret = USBD_FAIL;
      break;
  }

  return ret;
}

static int UsbWakeUp( void )
{
extern USBD_HandleTypeDef hUsbDeviceFS;
extern PCD_HandleTypeDef  hpcd_USB_FS;

    if( hUsbDeviceFS.dev_remote_wakeup != 0U )
    {
        HAL_PCD_ActivateRemoteWakeup( &hpcd_USB_FS );
        HAL_Delay( 1 );
        HAL_PCD_DeActivateRemoteWakeup( &hpcd_USB_FS );
        return 0;
    }
    else
    {
        return 1;
    }
}

int XyGzllKbSendRep( uint8_t *pu8Rep )
{
extern USBD_HandleTypeDef hUsbDeviceFS;
static     uint8_t au8SendBuf[INPUT_REPORT_KB_MAX_LEN];
    USBD_HID_HandleTypeDef     *hhid = (USBD_HID_HandleTypeDef *)hUsbDeviceFS.pClassData;

    if( UsbWakeUp() )
    {
        if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
        {
            if (hhid->state == HID_IDLE)
            {
                hhid->state = HID_BUSY;
                memcpy( au8SendBuf, pu8Rep, INPUT_REPORT_KB_MAX_LEN );
                USBD_LL_Transmit(&hUsbDeviceFS, 0x81, pu8Rep, INPUT_REPORT_KB_MAX_LEN);
            }
        }
    }
    return USBD_OK;
}

int XyGzllTpSendRep( uint8_t *pu8Rep )
{
extern USBD_HandleTypeDef hUsbDeviceFS;
static     uint8_t au8SendBuf[INPUT_REPORT_MS_MAX_LEN];
    USBD_HID_HandleTypeDef     *hhid = (USBD_HID_HandleTypeDef *)hUsbDeviceFS.pClassData;

    if( UsbWakeUp() )
    {
        if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
        {
            if (hhid->state == HID_IDLE)
            {
                hhid->state = HID_BUSY;
                memcpy( au8SendBuf, pu8Rep, INPUT_REPORT_MS_MAX_LEN );
                USBD_LL_Transmit(&hUsbDeviceFS, 0x83, au8SendBuf, INPUT_REPORT_MS_MAX_LEN);
            }
        }
    }
    return USBD_OK;
}

int XyGzllMmSendRep( uint8_t *pu8Rep )
{
extern USBD_HandleTypeDef hUsbDeviceFS;
static     uint8_t au8SendBuf[1+INPUT_REPORT_MS_MAX_LEN];
    USBD_HID_HandleTypeDef     *hhid = (USBD_HID_HandleTypeDef *)hUsbDeviceFS.pClassData;
    
    if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
    {
        if (hhid->state == HID_IDLE)
        {
            hhid->state = HID_BUSY;
            au8SendBuf[0] = 0x01;
            memcpy( au8SendBuf+1, pu8Rep, INPUT_REPORT_MS_MAX_LEN );
            USBD_LL_Transmit(&hUsbDeviceFS, 0x84, au8SendBuf, 1+INPUT_REPORT_MM_MAX_LEN);
        }
    }
    return USBD_OK;
}

int XyGzllXySendRep( uint8_t *pu8Rep, uint32_t u32RepLen )
{
extern USBD_HandleTypeDef hUsbDeviceFS;
static     uint8_t au8SendBuf[1+INOUT_REPORT_XY_MAX_LEN];
    USBD_HID_HandleTypeDef     *hhid = (USBD_HID_HandleTypeDef *)hUsbDeviceFS.pClassData;

    if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
    {
        if (hhid->state == HID_IDLE)
        {
            hhid->state = HID_BUSY;
            au8SendBuf[0] = 0x02;
            memcpy( au8SendBuf+1, pu8Rep, INOUT_REPORT_XY_MAX_LEN );
            USBD_LL_Transmit(&hUsbDeviceFS, 0x84, au8SendBuf, 1+INOUT_REPORT_XY_MAX_LEN);
        }
    }
    return USBD_OK;
}


/**
  * @brief  USBD_HID_GetCfgFSDesc
  *         return FS configuration descriptor
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t  *USBD_HID_GetFSCfgDesc(uint16_t *length)
{
  *length = sizeof(USBD_HID_CfgFSDesc);
  return (uint8_t *)&USBD_HID_CfgFSDesc;
}

/**
  * @brief  USBD_HID_GetCfgHSDesc
  *         return HS configuration descriptor
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t  *USBD_HID_GetHSCfgDesc(uint16_t *length)
{
  *length = 0;
  return NULL;
}

/**
  * @brief  USBD_HID_GetOtherSpeedCfgDesc
  *         return other speed configuration descriptor
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t  *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length)
{
  *length = 0;
  return NULL;
}

/**
  * @brief  USBD_HID_DataIn
  *         handle data IN Stage
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t  USBD_HID_DataIn(USBD_HandleTypeDef *pdev,
                                uint8_t epnum)
{

  /* Ensure that the FIFO is empty before a new transfer, this condition could
  be caused by  a new transfer before the end of the previous transfer */
  ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
  return USBD_OK;
}

/**
  * @brief  USBD_HID_DataOut
  *         handle data OUT Stage
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t  USBD_HID_DataOut(USBD_HandleTypeDef *pdev,
                                uint8_t epnum)
{
  PCD_HandleTypeDef *hpcd = (PCD_HandleTypeDef*) pdev->pData;

  if( epnum == 5 )
  {
    app_sched_event_put( g_au8Ep5RecvBuf, hpcd->OUT_ep[5].xfer_count, radio_recv_pack );

    USBD_LL_PrepareReceive( pdev, 0x05, g_au8Ep5RecvBuf, EP12345_PACKET_SIZE );
  }

  return USBD_OK;
}

static uint8_t USBD_HID_EP0_RxReady(struct _USBD_HandleTypeDef *pdev)
{
  PCD_HandleTypeDef *hpcd = (PCD_HandleTypeDef*) pdev->pData;
  app_sched_event_put( g_au8Ep0RecvBuf, hpcd->OUT_ep[0].xfer_count, radio_recv_pack );
  return USBD_OK;
}


/**
* @brief  DeviceQualifierDescriptor
*         return Device Qualifier descriptor
* @param  length : pointer data length
* @retval pointer to descriptor buffer
*/
static uint8_t  *USBD_HID_GetDeviceQualifierDesc(uint16_t *length)
{
  *length = sizeof(USBD_HID_DeviceQualifierDesc);
  return (uint8_t *)USBD_HID_DeviceQualifierDesc;
}

/**
  * @}
  */


/**
  * @}
  */


/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
