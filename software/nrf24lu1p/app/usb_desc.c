/* Copyright (c) 2008 Nordic Semiconductor. All Rights Reserved.
 *
 * The information contained herein is property of Nordic Semiconductor ASA.
 * Terms and conditions of usage are described in detail in NORDIC
 * SEMICONDUCTOR STANDARD SOFTWARE LICENSE AGREEMENT. 
 *
 * Licensees are granted free, non-transferable use of the information. NO
 * WARRENTY of ANY KIND is provided. This heading must NOT be removed from
 * the file.
 *
 * $LastChangedRevision: 133 $
 */

#include "usb_desc.h"
#include "nordic_common.h"
#include "gzll.h"

//-----------------------------------------------------------------------------
// Report descriptor
//-----------------------------------------------------------------------------

code uint8_t g_usb_hid_report_data0[] = 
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

code uint8_t g_usb_hid_report_data1[] = 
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

code uint8_t g_usb_hid_report_data2[] = 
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

//-----------------------------------------------------------------------------
// Device descriptor
//-----------------------------------------------------------------------------

code const hal_usb_dev_desc_t g_usb_dev_desc =
{
  sizeof(hal_usb_dev_desc_t),         // bLength
  USB_DESC_DEVICE,                    // bDescriptorType
  SWAP(0x0200),                       // bcdUSB
  0x00,                               // bDeviceClass
  0x00,                               // bDeviceSubClass
  0x00,                               // bDeviceProtocol
  MAX_PACKET_SIZE_EP0,                // bMaxPacketSize0        Maximum packet size for endpoint zero (only 8, 16, 32, or 64 are valid)
  SWAP(VID),                          // idVendor (VID)
  SWAP(PID),                          // idProduct (PID)
  SWAP(0x0100),                       // bcdDevice              Device release number in binary-coded decimal
  0x01,                               // iManufacturer          Index of string descriptor describing manufacturer
  0x02,                               // iProduct               Index of string descriptor describing product
  0x00,                               // iSerialNumber          Index of string descriptor describing the device’s serial number
  0x01                                // bNumConfigurations     Number of possible configurations
};

// Array of hid descriptors and corresponding report descriptors.
code hal_usb_hid_t g_usb_hid_hids[] = 
{
  { &g_usb_conf_desc.hid0, g_usb_hid_report_data0, sizeof(g_usb_hid_report_data0) },
  { &g_usb_conf_desc.hid1, g_usb_hid_report_data1, sizeof(g_usb_hid_report_data1) },
  { &g_usb_conf_desc.hid2, g_usb_hid_report_data2, sizeof(g_usb_hid_report_data2) },
};

//-----------------------------------------------------------------------------
// Configuration, interface and endpoint descriptors
// From "USB Device Class Definition for Human Interface Devices (HID)".
// Section 7.1:
// "When a Get_Descriptor(Configuration) request is issued,
// it returns the Configuration descriptor, all Interface descriptors,
// all Endpoint descriptors, and the HID descriptor for each interface."
//-----------------------------------------------------------------------------
code const usb_conf_desc_templ_t g_usb_conf_desc =
{
  { // configuration_descriptor 
    sizeof(hal_usb_conf_desc_t),          // Length
    USB_DESC_CONFIGURATION,               // Type                             
    SWAP(sizeof(usb_conf_desc_templ_t)),  // Totallength
    0x03,                                 // NumInterfaces          Number of interfaces supported by this configuration
    0x01,                                 // bConfigurationValue    Value to use as an argument to the SetConfiguration() request to select this configuration
    0x00,                                 // iConfiguration         Index of string descriptor describing this configuration
    0xa0,                                 // bmAttributes (0xa0 Enable Remote Wakeup at the moment)
    0x32                                  // MaxPower (in 2mA units) = 100 * 2mA
  },
//-----------------------------------------------------------------------------
// HID Data interface descriptors
//-----------------------------------------------------------------------------
  //////////////////////////////////////////////////////////////////////////
  // Interface descriptor 0 boot keyboard
  { 
    sizeof(hal_usb_if_desc_t),            // bLength
    USB_DESC_INTERFACE,                   // bDescriptorType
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
    SWAP(0x0110),                         // bcdHID -  HID Spec 1.11
    0x00,                                 // bCountryCode 
    0x01,                                 // bNumDescriptors - Number of HID class descriptors to follow
    USB_CLASS_DESCRIPTOR_REPORT,          // bDescriptorType - Report descriptor type 
    SWAP(sizeof(g_usb_hid_report_data0)), // wDescriptorLength - Report descriptor length
  },
  // Endpoint Descriptor EP1IN 
  {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_ENDPOINT,                    // bDescriptorType
    0x81,                                 // bEndpointAddress
    USB_ENDPOINT_TYPE_INTERRUPT,          // bmAttributes
    SWAP(EP12345_PACKET_SIZE),            // wMaxPacketSize
    EP1_POLLING_INTERVAL                  // bInterval              
  },
//   // Endpoint Descriptor EP2OUT 
//   {
//     sizeof(hal_usb_ep_desc_t),            // bLength
//     USB_DESC_ENDPOINT,                    // bDescriptorType
//     0x02,                                 // bEndpointAddress
//     USB_ENDPOINT_TYPE_INTERRUPT,          // bmAttributes
//     SWAP(EP12345_PACKET_SIZE),            // wMaxPacketSize
//     EP2_POLLING_INTERVAL                  // bInterval
//   },

  //////////////////////////////////////////////////////////////////////////
  // Interface descriptor 1 boot mouse
  { 
    sizeof(hal_usb_if_desc_t),            // bLength
    USB_DESC_INTERFACE,                   // bDescriptorType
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
    SWAP(0x0110),                         // bcdHID -  HID Spec 1.11
    0x00,                                 // bCountryCode 
    0x01,                                 // bNumDescriptors - Number of HID class descriptors to follow
    USB_CLASS_DESCRIPTOR_REPORT,          // bDescriptorType - Report descriptor type 
    SWAP(sizeof(g_usb_hid_report_data1)), // wDescriptorLength - Report descriptor length
  },
  // Endpoint Descriptor EP3IN 
  {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_ENDPOINT,                    // bDescriptorType
    0x83,                                 // bEndpointAddress
    USB_ENDPOINT_TYPE_INTERRUPT,          // bmAttributes
    SWAP(EP12345_PACKET_SIZE),            // wMaxPacketSize
    EP3_POLLING_INTERVAL                  // bInterval
  },

  //////////////////////////////////////////////////////////////////////////
  // Interface descriptor 2 report consumer
  { 
    sizeof(hal_usb_if_desc_t),            // bLength
    USB_DESC_INTERFACE,                   // bDescriptorType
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
    SWAP(0x0110),                         // bcdHID -  HID Spec 1.11
    0x00,                                 // bCountryCode 
    0x01,                                 // bNumDescriptors - Number of HID class descriptors to follow
    USB_CLASS_DESCRIPTOR_REPORT,          // bDescriptorType - Report descriptor type 
    SWAP(sizeof(g_usb_hid_report_data2)), // wDescriptorLength - Report descriptor length
  },
  // Endpoint Descriptor EP4IN 
  {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_ENDPOINT,                    // bDescriptorType
    0x84,                                 // bEndpointAddress
    USB_ENDPOINT_TYPE_INTERRUPT,          // bmAttributes
    SWAP(EP12345_PACKET_SIZE),            // wMaxPacketSize
    EP4_POLLING_INTERVAL                  // bInterval
  },
  // Endpoint Descriptor EP5OUT 
  {
    sizeof(hal_usb_ep_desc_t),            // bLength
    USB_DESC_ENDPOINT,                    // bDescriptorType
    0x05,                                 // bEndpointAddress
    USB_ENDPOINT_TYPE_INTERRUPT,          // bmAttributes
    SWAP(EP12345_PACKET_SIZE),            // wMaxPacketSize
    EP5_POLLING_INTERVAL                  // bInterval
  }
};

//-----------------------------------------------------------------------------
// String descriptors
//-----------------------------------------------------------------------------

// Number of chars times 2 to get unicode length. 
// Add two for descriptor type and size.
#define USB_STRING_IDX_1_DESC_LENGTH 8*2 + 2 
#define USB_STRING_IDX_2_DESC_LENGTH 23*2 + 2

code uint8_t g_usb_string_desc_1[] = {
  USB_STRING_IDX_1_DESC_LENGTH, 
  USB_DESC_STRING, 
  'x',00,
  'y',00,
  '_',00,
  '3',00,
  'd',00,
  'g',00,
  '1',00,
  '2',00,
};

code uint8_t g_usb_string_desc_2[] = {
  USB_STRING_IDX_2_DESC_LENGTH,
  USB_DESC_STRING, 
  'x',00,
  'y',00,
  '_',00,
  '3',00,
  'd',00,
  'g',00,
  '1',00,
  '2',00,
  ' ',00, 
  'U',00,
  'S',00,
  'B',00,
  ' ',00,
  'R',00,
  'F',00,
  ' ',00,
  'A',00,
  'd',00,
  'a',00,
  'p',00,
  't',00,
  'e',00, 
  'r',00,
};

code usb_string_desc_templ_t g_usb_string_desc = {
  g_usb_string_desc_1,
  g_usb_string_desc_2,
};
