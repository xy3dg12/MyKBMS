
#ifndef HIDS_H
#define HIDS_H

//////////////////////////////////////////////////////////////////////////
#define INPUT_REPORT_COUNT                        4                         /**< Number of input reports in this application. */
#define INPUT_REPORT_KB_INDEX                     0                         /**< Index of Input Report. */
#define INPUT_REPORT_MS_INDEX                     1                         /**< Index of Mouse Input Report containing movement data. */
#define INPUT_REPORT_MM_INDEX                     2                         // 多媒体控制器
#define INPUT_REPORT_XY_INDEX                     3

#define INPUT_REPORT_KB_REF_ID                    1                         /**< Id of reference to Keyboard Input Report. */
#define INPUT_REPORT_MS_REF_ID                    4                         /**< Id of reference to Mouse Input Report containing movement data. */
#define INPUT_REPORT_MM_REF_ID                    3                         /**< Id of 多媒体控制器. */
#define OUTPUT_REPORT_KB_REF_ID                   1                         /**< Id of reference to Keyboard Output Report. */
#define INOUT_REPORT_XY_REF_ID                    2                         /**< Id of 自定义控制器. */

#define INPUT_REPORT_KB_MAX_LEN                   8                         /**< Maximum length of the Input Report characteristic. */
#define INPUT_REPORT_MS_MAX_LEN                   4                         /**< Length of Mouse Input Report containing button data. */
#define INPUT_REPORT_MM_MAX_LEN                   2                         // 多媒体控制器报告长度
#define OUTPUT_REPORT_KB_MAX_LEN                  1                         /**< Maximum length of Output Report. */
#define INOUT_REPORT_XY_MAX_LEN                   18                        // 自定义控制器报告长度   只通过gazell发送，加报告ID一共16字节，由AES加密发送

#define OUTPUT_REPORT_COUNT                       2                         /**< Number of out reports in this application. */
#define OUTPUT_REPORT_KB_INDEX                    0                         /**< Index of Output Report. */
#define OUTPUT_REPORT_XY_INDEX                    1

//////////////////////////////////////////////////////////////////////////
#define BTCFG_INPUT_REPORT_COUNT                  1                         /**< Number of input reports in this application. */
#define BTCFG_INPUT_REPORT_XY_INDEX               0

#define BTCFG_OUTPUT_REPORT_COUNT                 1                         /**< Number of out reports in this application. */
#define BTCFG_OUTPUT_REPORT_XY_INDEX              0

#define BTCFG_INOUT_REPORT_XY_REF_ID              2                         /**< Id of 自定义控制器. */

#define BTCFG_INOUT_REPORT_XY_MAX_LEN             18                        // 自定义控制器报告长度   只通过gazell发送，加报告ID一共16字节，由AES加密发送

//////////////////////////////////////////////////////////////////////////

#define BASE_USB_HID_SPEC_VERSION       0x0101                              /**< Version number of base USB HID Specification implemented by this application. */

//////////////////////////////////////////////////////////////////////////

#define Keyboard_NULL                   0x00
#define Keyboard_a                      0x04
#define Keyboard_b                      0x05
#define Keyboard_c                      0x06
#define Keyboard_d                      0x07
#define Keyboard_e                      0x08
#define Keyboard_f                      0x09
#define Keyboard_g                      0x0A
#define Keyboard_h                      0x0B
#define Keyboard_i                      0x0C
#define Keyboard_j                      0x0D
#define Keyboard_k                      0x0E
#define Keyboard_l                      0x0F
#define Keyboard_m                      0x10
#define Keyboard_n                      0x11
#define Keyboard_o                      0x12
#define Keyboard_p                      0x13
#define Keyboard_q                      0x14
#define Keyboard_r                      0x15
#define Keyboard_s                      0x16
#define Keyboard_t                      0x17
#define Keyboard_u                      0x18
#define Keyboard_v                      0x19
#define Keyboard_w                      0x1A
#define Keyboard_x                      0x1B
#define Keyboard_y                      0x1C
#define Keyboard_z                      0x1D
#define Keyboard_1                      0x1E
#define Keyboard_2                      0x1F
#define Keyboard_3                      0x20
#define Keyboard_4                      0x21
#define Keyboard_5                      0x22
#define Keyboard_6                      0x23
#define Keyboard_7                      0x24
#define Keyboard_8                      0x25
#define Keyboard_9                      0x26
#define Keyboard_0                      0x27
#define Keyboard_Return                 0x28
#define Keyboard_ESCAPE                 0x29
#define Keyboard_Backspace              0x2A
#define Keyboard_Tab                    0x2B
#define Keyboard_Spacebar               0x2C
#define Keyboard_minus                  0x2D
#define Keyboard_equal                  0x2E
#define Keyboard_bracketleft            0x2F
#define Keyboard_bracketright           0x30
#define Keyboard_backslash              0x31
#define Keyboard_semicolon              0x33
#define Keyboard_quote                  0x34
#define Keyboard_backquote              0x35
#define Keyboard_comma                  0x36
#define Keyboard_dot                    0x37
#define Keyboard_slash                  0x38
#define Keyboard_CapsLock               0x39
#define Keyboard_F1                     0x3A
#define Keyboard_F2                     0x3B
#define Keyboard_F3                     0x3C
#define Keyboard_F4                     0x3D
#define Keyboard_F5                     0x3E
#define Keyboard_F6                     0x3F
#define Keyboard_F7                     0x40
#define Keyboard_F8                     0x41
#define Keyboard_F9                     0x42
#define Keyboard_F10                    0x43
#define Keyboard_F11                    0x44
#define Keyboard_F12                    0x45
#define Keyboard_PrintScreen            0x46
#define Keyboard_ScrollLock             0x47
#define Keyboard_Pause                  0x48
#define Keyboard_Insert                 0x49
#define Keyboard_Home                   0x4A
#define Keyboard_PageUp                 0x4B
#define Keyboard_Delete                 0x4C
#define Keyboard_End                    0x4D
#define Keyboard_PageDown               0x4E
#define Keyboard_RightArrow             0x4F
#define Keyboard_LeftArrow              0x50
#define Keyboard_DownArrow              0x51
#define Keyboard_UpArrow                0x52
#define Keyboard_Application            0x65
#define Keyboard_Power                  0x66
#define Keyboard_Mute                   0x7F
#define Keyboard_VolumeUp               0x80
#define Keyboard_VolumeDown             0x81

#define Keypad_NumLock                  0x53
#define Keypad_slash                    0x54
#define Keypad_multiply                 0x55
#define Keypad_minus                    0x56
#define Keypad_plus                     0x57
#define Keypad_ENTER                    0x58
#define Keypad_1                        0x59
#define Keypad_2                        0x5A
#define Keypad_3                        0x5B
#define Keypad_4                        0x5C
#define Keypad_5                        0x5D
#define Keypad_6                        0x5E
#define Keypad_7                        0x5F
#define Keypad_8                        0x60
#define Keypad_9                        0x61
#define Keypad_0                        0x62
#define Keypad_dot                      0x63

//////////////////////////////////////////////////////////////////////////
void hids_init( void );
int  HidsKbSendRep( uint8_t *pu8Rep );
int  HidsTpSendRep( uint8_t *pu8Rep );
int  HidsMmSendRep( uint8_t *pu8Rep );
int  HidsXySendRep( uint8_t *pu8Rep, uint32_t u32RepLen );

#endif  // HIDS_H
