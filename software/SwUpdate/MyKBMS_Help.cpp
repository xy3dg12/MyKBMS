// MyKBMS_Help.cpp : implementation file
//

#include "stdafx.h"
#include "swupdate.h"
#include "MyKBMS_Help.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//////////////////////////////////////////////////////////////////////////
#if LANGUAGE_ENGLISH

 char *c_pcHelpOther = 
   "                                                                                                \
\r\nEasy to use:                                                                                    \
\r\n  1 Set power-on default RF mode and channel: Factory default USB receiver channel 1            \
\r\n    Press 6 times INS -> F3 -> numbers (1 to 4 for Bluetooth, 5 to 8 for USB receiver)          \
\r\n  2 Clear the current channel pairing: Press (Fn + LCTRL + s)                                   \
\r\n    Clear the current mode    pairing: Press (Fn + LCTRL + a)                                   \
\r\n  3 Re-pairing: Bluetooth mode: search the keyboard with the host, follow the prompts           \
\r\n                                Before pairing, please clear the host side's pairing information\
\r\n                USB receiver  : Switch to unpaired channel and insert receiver                  \
\r\n  4 Quickly select channel: Press (Fn + LCTRL + number)                                         \
\r\n                            1 to 4 for Bluetooth, 5 to 8 for the usb receiver                   \
\r\n  5 USB receiver mode can be configured with PC software for more options                       \
\r\n                                                                                                \
\r\nAdvanced use:                                                                                   \
\r\n    The modified kit supports pin configuration file to modify the key, add features, series    \
\r\n    Edit programmable buttons and other advanced features. Specific modifications see the       \
\r\n    description of the pin configuration file, Or Wangwang advice.                              \
\r\n                                                                                                \
\r\n    Shop address  : shop65864038.taobao.com                                                     \
\r\n    Wangwang group: 449483159                                                                   \
"                                                               // string 长度限制，拼接
   "                                                                                                \
\r\n Update log:                                                                                    \
\r\n 2018.01.10                                                                                     \
\r\n 1 Add layer switching function, support 8 layers, can be locked and non-locked.                \
\r\n 2 Add Pn mapping, the mapping table in the key table 0x80 above position.                      \
\r\n 3 Enhanced key-value table, you can define the combination keys, send programmable keys and    \
\r\n   emulate mouse.                                                                               \
\r\n 4 Close the trackpoint keys can be customized.                                                 \
\r\n 5 Fix bug: the STA light blinking in off mode after turning off the Trackpoint power.          \
\r\n 6 Fix bug: the Bluetooth pairing code is a 5-digit crash may crash.                            \
";

const char *c_pcHelpPower = 
   "                                                                                                \
\r\nSwitch machine:                                                                                 \
\r\n    Power on: Press and hold the power button until all three LEDs are lit.                     \
\r\n    Shutdown: Press the power button in power on.                                               \
\r\n    If after power on, the three led flashes several times, which means the battery is low.     \
\r\n                                                                                                \
\r\nAutomatically shut down and automatically turn off the trackpoint:                              \
\r\n    Through configuration software to set the keyboard and trackpoint automatic shutdown time.  \
\r\n    The keyboard is automatically shut down after 5 seconds of losing the RF connection.        \
\r\n                                                                                                \
\r\nClose the trackpoint:                                                                           \
\r\n    Press Fn + F8 to switch trackpoint on / off.                                                \
\r\n                                                                                                \
\r\nCharging:                                                                                       \
\r\n    STA is always on when charging. Can not display charging status when keyboard is off.       \
";

const char *c_pcHelpLed = 
   "                                                                                                \
\r\nDisplayed by priority, high priority to be displayed will ignore low priority.                  \
\r\n                                                                                                \
\r\nNUM and CAPS leds:                                                                              \
\r\nMode         Priority  Status Description                                                       \
\r\nConfigure      1       NUM flash wait for select functions                                      \
\r\n                       CAP flash wait for select parameters                                     \
\r\nNo connection  2       NUM flash in Bluetooth mode, CAP on unpaired, off paired.                \
\r\n                       CAP flash in USB mode,       NUM on unpaired, off paired.                \
\r\n                       The number of flashes represents the channel selected.                   \
\r\nNormal         3       NUM and CAP used for normal keyboard functions.                          \
\r\n                                                                                                \
\r\nSTA led:                                                                                        \
\r\nMode         Priority  Status Description                                                       \
\r\nCharging       1       Always on (need turn on the keyboard).                                   \
\r\nLow battery    2       Fast flash.                                                              \
\r\nNormal         3       Flash 2 times, trackpoint is on. Flash 1 time, trackpoint is off.        \
";

const char *c_pcHelpRadio = 
   "                                                                                                \
\r\nSupport for two RF modes: Bluetooth 4.0 BLE and USB receiver.                                   \
\r\nEach RF mode has 4 channels, each channel can only be paired with a host receiver.              \
\r\n                                                                                                \
\r\nQuickly select RF modes and channels:                                                           \
\r\n  Method 1: press PAUSE button 3 times, cap flash, then press the number button.                \
\r\n  Method 2: (Fn + LCTRL + number) Press simultaneously.                                         \
\r\n  The numbers 1 to 4 are Bluetooth, 5 to 8 are USB receivers.                                   \
\r\n  This feature does not change the power-on default RF mode and channel.                        \
\r\n                                                                                                \
\r\nUSB receiver pairing:                                                                           \
\r\n  In the unpaired channel (CAP flash, NUM Always on), insert the USB receiver, the keyboard     \
\r\n  automatically shut down. Turn on, pairing success. This pairing changes the default RF mode   \
\r\n  and channel.                                                                                  \
\r\n                                                                                                \
\r\nBluetooth 4.0BLE pairing:                                                                       \
\r\n  In the unpaired channel (NUM flash, CAP Always on), Search the keyboard with the host,        \
\r\n  according to the host prompts. This pairing does not automatically shut down, nor does it     \
\r\n  change the default RF mode and channel.                                                       \
\r\n                                                                                                \
"
  "   Clear the pairing information:                                                                \
\r\n  Switch to the channel to clear (Fn + LCTRL + number).                                         \
\r\n  Clear the current channel pairing: Press (Fn + LCTRL + s)                                     \
\r\n  Clear the current mode    pairing: Press (Fn + LCTRL + a)                                     \
\r\n  Automatically shut down after cleaning.                                                       \
";

const char *c_pcHelpConfig = 
   "                                                                                                \
\r\nThere are two configuration modes: PC configuration software (via USB receiver) and keyboard    \
\r\nshortcuts.                                                                                      \
\r\n                                                                                                \
\r\nPC configuration software :                                                                     \
\r\n  1 Turn on the keyboard and connect to your computer with the USB receiver mode.               \
\r\n  2 Open the PC configuration software and click \"Read Configuration\".                          \
\r\n  3 Modify setting.                                                                             \
\r\n  4 Click \"Write Configuration\", the keyboard automatically shut down after the success.        \
\r\n  5 Turn on the power again, the keyboard use the new configuration.                            \
"
   "                                                                                                \
\r\nShortcut configuration:                                                                         \
\r\n  1 Press 6 consecutive INS keys to enter configuration mode.                                   \
\r\n  2 NUM flash, press Fx or letter to select the configuration functions.                        \
\r\n  3 CAP flash, press the numeric keys to select configuration parameters.                       \
\r\n  4 After the keyboard automatically shut down, then turn on to use the new configuration.      \
\r\n                                                                                                \
\r\nFunction and Parameter Selection Table:                                                         \
\r\n     Function                   Parameter                                                       \
\r\n  r  Reset all configurations   Press \"1\" to reset all the configurations. Includes USB receiver\
\r\n                                pairing information, but does not include Bluetooth pairing     \
\r\n                                information.                                                    \
\r\n  a  Clear all pairing          Press \"1\" to clear all channel pairing in current RF mode.      \
\r\n  s  Clear the current pairing  Press \"1\" to clear current channel pairing in current RF mode.  \
"
 "    F1 Automatic shutdown time    The numbers 0 to 9 are infinity, 15 minutes, 30 minutes, 1 hour,\
\r\n  F2 Trackpoint automatically   2 hours, 3 hours, 4 hours, 5 hours, 6 hours, respectively.      \
\r\n     shut down time.                                                                            \
\r\n  F3 Default RF mode and        The numbers 1 to 4 are Bluetooth, 5 to 8 for the usb receiver.  \
\r\n     channel                                                                                    \
\r\n  F4 Middle key wheel speed     The numbers 1 to 9 are from slow to fast.                       \
\r\n                                0 is off the wheel, used as the middle mouse button.            \
\r\n  F5 Middle mouse button        Press \"0\" to Middle mouse button as backspace key.            \
\r\n                                Press \"1\" to The middle mouse button does not change.         \
\r\n  F6 Trackpoint sensitivity     The numbers 1 to 9 are from slow to fast.                       \
";  

const char *c_pcHelpUpdate = 
   "                                                                                                \
\r\nMotherboard supports firmware upgrade via USB receiver. Upgrade order:                          \
\r\n Upgrade BOOT (if needed) -> Upgrade APP and USB-> Re-pair and download the configuration.      \
\r\n                                                                                                \
\r\nBOOT upgrade:                                                                                   \
\r\n  1 Press and hold ThinkVantage, turn on the power, NUM flashes indicating that BOOT is entered.\
\r\n    You can also connect the receiver and click the BOOT button. Go straight to step 4.         \
\r\n  2 Then insert the USB receiver into the computer, the keyboard turns num steady, indicating   \
\r\n    that the receiver has been connected.                                                       \
\r\n  3 Wait about 10 seconds for the USB receiver to enumerate.                                    \
\r\n  4 Open the upgrade program on your computer, click the \"Upgrade BOOT\" button, wait for the  \
\r\n    upgrade to finish. If the progress bar stops for a long time, communication may be disturbed.\
\r\n    Turn off the keyboard power, unplug the USB receiver, repeat the above steps.               \
\r\n  5 Turn on the keyboard and wait for 5 seconds, the keyboard NUM flashes to enter BOOT.        \
"
"                                                                                                   \
\r\nAPP and USB (Motherboard with USB Host) Upgrade:                                                \
\r\n  1 Press and hold ThinkVantage, turn on the power, NUM flashes indicating that BOOT is entered.\
\r\n    You can also connect the receiver and click the BOOT button. Go straight to step 4.         \
\r\n  2 Then insert the USB receiver into the computer, the keyboard turns num steady, indicating   \
\r\n    that the receiver has been connected.                                                       \
\r\n  3 Wait about 10 seconds for the USB receiver to enumerate.                                    \
\r\n  4 Open the upgrade program on your computer, click the \"Upgrade APP(USB)\" button, wait for the\
\r\n    upgrade to finish. If the progress bar stops for a long time, communication may be disturbed.\
\r\n    Turn off the keyboard power, unplug the USB receiver, repeat the above steps.               \
\r\n  5 After the upgrade you need to pair and download the pin configuration.                      \
\r\n                                                                                                \
"
"   Repair and download the pin configuration file:                                                 \
\r\n  1 After the keyboard is upgraded, all pairing information and configuration information will  \
\r\n    be cleared, and channel 5 (USB receiver) will be used by default when the keyboard is       \
\r\n    powered on. Turn on the keyboard power, plug the USB receiver, the keyboard automatically   \
\r\n    shut down, the pairing is successful.                                                       \
\r\n  2 Trun on the keyboard power, click \"Read configuration\", modify the configuration as needed.\
\r\n  3 Tick the \"Update Pin Configuration\" in the lower right corner, click \"Write Configuration\"\
\r\n    and select the pin configuration file in the dialog box that is displayed. The T60 file is  \
\r\n    selected for the pin configuration except for the T430 keyboard.                            \
\r\n  4 Upgrade completed, enjoy it.                                                                \
\r\n                                                                                                \
\r\nBOOT reset configuration: Clear all pairing information and user settings.                      \
\r\n  1 Press and hold ThinkVantage, turn on the power, NUM flashes indicating that BOOT is entered.\
\r\n  2 After the reset you need to pair and download the pin configuration.                        \
\r\n                                                                                                \
\r\nTip: Upgrade as close as possible to the USB receiver, improve communication quality.           \
\r\n     The old BOOT version upgrade LED indicator and the current version is different, but the   \
\r\n     same process. See the old version of the documentation.                                    \
";

#else

 char *c_pcHelpOther = 
   "                                                        \
\r\n简单使用：                                              \
\r\n  1 快速选择信道：同时按下(Fn + LCTRL + 数字)           \
\r\n                  1到4为蓝牙，5到8为usb接收器           \
\r\n  2 清除当前信道配对：同时按下(Fn + LCTRL + s)          \
\r\n    清除当前模式配对：同时按下(Fn + LCTRL + a)          \
\r\n    清除当前模式是指蓝牙或接收器模式下的4个信道。       \
\r\n  3 重新配对：                                          \
\r\n      切换并清除要配对的信道。清除后，蓝牙模式cap常亮， \
\r\n      接收器模式num常亮，表示清除成功。                 \
\r\n      蓝牙模式 ：用主机搜索键盘，按提示操作             \
\r\n      USB接收器：未配对信道下插入USB接收器              \
\r\n  4 设置开机默认无线模式和信道：出厂默认USB接收器信道1  \
\r\n    按6下ins -> F3 -> 数字(1到4为蓝牙，5到8为usb接收器) \
\r\n                                                        \
\r\n高级使用：                                              \
\r\n    本改装套件支持通过引脚配置文件修改键位，增加功能，编\
\r\n辑可编程按键等高级功能。具体修改参看引脚配置文件内说明，\
\r\n或旺旺咨询。                                            \
\r\n                                                        \
\r\n    店铺地址：xy3dg12.taobao.com                        \
\r\n    旺旺群  ：449483159                                 \
\r\n                                                        \
"                                                               // string 长度限制，拼接
   "                                                        \
\r\n 更新日志：                                             \
\r\n 2019.11.18                                             \
\r\n 1 等待所有按键抬起增加超时检测(5秒)                    \
\r\n                                                        \
\r\n 2019.06.27                                             \
\r\n 1 增加蓝牙升级和配置，上电(插入电池或硬件复位)过程变为 \
\r\n   a，进入接收器升级模式，等待插入接收器10秒            \
\r\n   b，进入蓝牙升级模式，等待配对60秒                    \
\r\n   c，进入工作模式                                      \
\r\n   d，休眠后唤醒直接进入工作模式                        \
\r\n 2 TP三键可配置                                         \
\r\n 3 修改了一些bug                                        \
\r\n                                                        \
\r\n 2018.05.17                                             \
\r\n 1 修改了TP二代主板等待Fn抬起的bug                      \
\r\n 2 更新了使用说明                                       \
\r\n                                                        \
\r\n 2018.05.14                                             \
\r\n 1 修改了带USB主板鼠标中键不起作用的bug                 \
\r\n 2 增加关机键在引脚配置文件中可配置功能                 \
\r\n                                                        \
\r\n 2018.01.10                                             \
\r\n 1 增加层切换功能，支持8个层，可锁定和非锁定            \
\r\n 2 增加Pn映射，映射表在键值表0x80以上位置               \
\r\n 3 增强键值表，可定义组合按键，发送可编程按键和模拟鼠标 \
\r\n 4 关闭小红点按键可自定义                               \
\r\n 5 修改sta灯常灭模式关闭小红点后闪烁的bug               \
\r\n 6 修改蓝牙配对码为5位数时可能死机的bug                 \
"                                                               // string 长度限制，拼接
   "                                                        \
\r\n 2017.10.21                                             \
\r\n 1 解除Fn只能同时按下一个按键的限制                     \
\r\n 2 增加Fn和lctrl互换功能                                \
\r\n                                                        \
\r\n 2017.08.01                                             \
\r\n 1 增加正常工作模式下STA禁止闪烁功能                    \
\r\n 2 增加读取电池电压功能                                 \
\r\n 3 增加读取版本号(编译日期)功能                         \
\r\n                                                        \
\r\n 2017.02.28                                             \
\r\n 1 增加USB模式下是否进入低功耗模式选项                  \
\r\n 2 修改快速切换主机时没有发送全部按键抬起的bug          \
\r\n 3 增加Fn功能最多按键数                                 \
\r\n                                                        \
\r\n 2016.11.25                                             \
\r\n 1 改进了LED信息显示方式，可以显示配对状态              \
\r\n 2 增加(Fn + LCTRL + 数字)快速选择信道等快捷键          \
\r\n 3 无USB的主板关闭小红点后进入低功耗状态，更加省电      \
\r\n 4 增加可编程按键等功能，在引脚配置文件中修改           \
\r\n 5 修改PC软件配置界面，增加帮助等                       \
\r\n                                                        \
\r\n 2016.01.05                                             \
\r\n 1 修改了win8等某些主机无法蓝牙配对的bug。              \
\r\n 2 升级软件需要先读取配置才能下载配置。                 \
\r\n                                                        \
\r\n 2015.12.25                                             \
\r\n 1 增加小红点灵敏度调节。                               \
\r\n 2 增加带USB主板的USB控制器升级。                       \
\r\n 3 增加PC配置界面。                                     \
\r\n 4 增加引脚配置文件，可以自定义按键扫描码等。           \
\r\n                                                        \
\r\n 2015.10.13                                             \
\r\n 更新了中键滚轮调速方式，防止报告速率过快。             \
";

const char *c_pcHelpPower = 
   "                                                        \
\r\n开关机：                                                \
\r\n    开机：按住电源键，等三个LED全部亮起后松开。         \
\r\n    关机：开机状态下按电源键则关机。                    \
\r\n    若开机后三个LED闪烁若干次后关机，则表示电池电量低。 \
\r\n    二代主板无硬件关机功能。插入电池后在BOOT中等待约10秒\
\r\n    后进入工作状态，自动或指定键进入休眠。              \
\r\n                                                        \
\r\n自动关机和自动关闭小红点：                              \
\r\n    可配置无操作一定时间后自动关闭键盘或小红点。        \
\r\n    在丢失无线连接5秒后自动关闭键盘。                   \
\r\n                                                        \
\r\n关闭小红点：                                            \
\r\n    此功能只适用于不带usb的版本。                       \
\r\n    小红点打开时按Fn+F8关闭小红点。                     \
\r\n    小红点关闭后按Fn+F8打开小红点。                     \
\r\n    小红点开机默认状态可配置。                          \
\r\n                                                        \
\r\n充电：                                                  \
\r\n    电池容量为2000mah，预计充电时间为8小时左右。        \
\r\n    充电时打开键盘，STA灯表示充电状态，常亮为正在充电， \
\r\n    不亮或闪烁为已充满。键盘关闭时无法显示充电状态。    \
";

const char *c_pcHelpLed = 
   "                                                        \
\r\n按优先级显示，有高优先级要显示的则会忽略低优先级的。    \
\r\n                                                        \
\r\nNUM 和 CAPS 灯：                                        \
\r\n模式    优先级  状态说明                                \
\r\n配置    1       num闪等待选择功能，cap闪等待选择参数    \
\r\n无连接  2       num闪为蓝牙模式，cap亮未配对，灭已配对  \
\r\n                cap闪为 USB模式，num亮未配对，灭已配对  \
\r\n                闪烁次数代表选择的信道                  \
\r\n正常    3       num和cap用于正常键盘功能                \
\r\nBOOT            num和cap交替闪烁表示等待插入接收器      \
\r\n                                                        \
\r\nSTA 灯：                                                \
\r\n模式    优先级  状态说明                                \
\r\n充电    1       常亮，需开机否则不亮                    \
\r\n电量低  2       快闪                                    \
\r\n正常    3       闪2下小红点打开，闪1下小红点关闭        \
";

const char *c_pcHelpRadio = 
   "                                                        \
\r\n支持两种无线模式：USB接收器和蓝牙4.0BLE。               \
\r\n每种无线模式有4个信道，每个信道只能配对一个主机接收器。 \
\r\n                                                        \
\r\n快速选择无线模式和信道：                                \
\r\n  方法一：连续按3下pause键(引脚配置文件中可修改)，cap闪 \
\r\n          烁，再按数字键选择主机。                      \
\r\n  方法二：(Fn + LCTRL + 数字) 同时按下                  \
\r\n  数字1到4为蓝牙，5到8为USB接收器。                     \
\r\n  此功能不改变上电默认无线模式和信道。                  \
\r\n                                                        \
\r\nUSB接收器配对：                                         \
\r\n    未配对状态下(cap闪num常亮)，插入USB接收器，键盘自动 \
\r\n  关机。重新打开键盘，配对成功。此模式配对会改变默认无线\
\r\n  模式和信道。                                          \
\r\n                                                        \
\r\n蓝牙4.0BLE配对：                                        \
\r\n    未配对状态下(num闪cap常亮)，用主机搜索键盘，按主机提\
\r\n  示操作。此模式配对不会自动关机，也不会改变默认无线模式\
\r\n  和信道。重新配对时，请先删除主机端的原配对信息。      \
\r\n                                                        \
\r\n清除配对信息：                                          \
\r\n  方法一：按6下ins键(引脚配置文件中可修改)，进入配置模式\
\r\n          选择清除模式 a键 当前无线模式下全部信道       \
\r\n                       s键 当前无线模式下当前信道       \
\r\n          数字1键，开始清除。                           \
\r\n  方法二：(Fn + LCTRL + a)，清除当前无线模式下全部信道。\
\r\n          (Fn + LCTRL + s)，清除当前无线模式下当前信道。\
";

const char *c_pcHelpConfig = 
   "                                                        \
\r\n两种配置模式：PC配置软件(需通过USB接收器)和快捷键。     \
\r\n                                                        \
\r\nPC配置软件：                                            \
\r\n  1 打开键盘，用USB接收器模式与电脑连接。               \
\r\n  2 打开PC配置软件，点击“读取配置”。                  \
\r\n  3 修改配置。APP升级后需要选择“更新引脚配置文件”。   \
\r\n  4 点击“下载配置”。                                  \
\r\n                                                        \
\r\n快捷键配置：                                            \
\r\n  1 连续按6下ins键(引脚配置文件中可修改)，进入配置模式。\
\r\n  2 num快闪，按Fx或字母选择配置内容。                   \
\r\n  3 cap快闪，按数字键选择配置参数。                     \
\r\n  4 等待3秒钟后键盘自动关机，再开机使用新配置。         \
\r\n                                                        \
\r\n  功能和参数选择表：                                    \
\r\n  功能              参数                                \
\r\n  r  重置全部配置   数字1重置全部配置。包括USB接收器配对\
\r\n                    信息，但不包括蓝牙配对信息。        \
\r\n  a  清除全部配对   数字1清除当前无线模式下所有信道配对 \
\r\n  s  清除当前配对   数字1清除当前无线模式下当前信道配对 \
\r\n  F1 自动关机时间   数字0到9分别为无限，15分钟, 30分钟, \
\r\n  F2 TP自动关闭时间 45分钟, 1小时，2小时，3小时，4小时，\
\r\n                    5小时，6小时。                      \
\r\n  F3 默认连接主机   数字1到4为蓝牙，5到8为usb接收器。   \
\r\n  F4 中键滚轮速度   数字1到9为从慢到快。0为关闭滚轮，   \
\r\n                    用作鼠标中键。                      \
\r\n  F5 鼠标中键       数字0鼠标中键作为backspace键        \
\r\n                    数字1作为鼠标中键                   \
\r\n  F6 小红点灵敏度   数字1到9为从慢到快                  \
";  

const char *c_pcHelpUpdate = 
   "                                                        \
\r\n主板支持通过USB接收器升级固件。升级顺序：               \
\r\n 升级BOOT（如果需要）->升级APP ->重新配对和下载配置     \
\r\n                                                        \
\r\n 升级固件需要在BOOT中进行，进入BOOT的方法：             \
\r\n  1 用接收器方式可正常使用键盘，点击“启动BOOT”按钮。  \
\r\n  2 无法使用方法1时可用下面方法强行进入BOOT。           \
\r\n    一代主板按住蓝键开机，num和cap交替闪，表示进入BOOT。\
\r\n    二代主板插入电池后，直接进入BOOT。                  \
\r\n    num和cap交替闪烁时插入接收器，停止闪烁表示已配对。  \
\r\n    注意：主板只在BOOT中停留约10秒，插入接收器要快。    \
\r\n  进入BOOT且配对后即可进行下面操作。                    \
\r\n                                                        \
\r\nBOOT升级：                                              \
\r\n  1 点击“升级BOOT”按钮，等待升级结束。若长时间进度条停\
\r\n    止，则可能是通信受到干扰。重新进入BOOT再试。        \
\r\n  2 一代主板需按电源按钮打开键盘。                      \
\r\n    num亮5秒后进入BOOT(num和cap交替闪)，升级成功。拔插下\
\r\n    接收器，重新配对，然后升级APP。                     \
\r\n  BOOT升级后每次上电都会进入BOOT，等待升级APP。         \
"
    "                                                       \
\r\nAPP升级：                                               \
\r\n  1 点击“升级APP”按钮，等待升级结束。若长时间进度条停 \
\r\n    止，则可能是通信受到干扰重新进入BOOT再试。          \
\r\n  2 一代主板需按电源按钮打开键盘。                      \
\r\n    升级后num常亮，cap闪一下，表示进入接收器信道1，拔插 \
\r\n    下接收器重新配对。                                  \
\r\n  3 点击“读取配置”按钮，勾选“更新引脚配置文件”选项，\
\r\n    根据需要修改其它选项。                              \
\r\n  4 点击“下载配置”按钮。除特定型号外，其他键盘选T60。 \
\r\n                                                        \
\r\nBOOT下恢复配置：清除所有配对信息和用户设置。            \
\r\n  1 进入BOOT且配对，点击“恢复配置”按钮。              \
\r\n  2 恢复后需要重新配对和下载引脚配置。                  \
\r\n                                                        \
\r\n                                                        \
\r\n提示：升级时尽量将键盘靠近USB接收器，提高通信质量 。    \
\r\n      升级是通过BOOT进行的，老BOOT升级时LED指示和现版本 \
\r\n      不一样，但过程一样。参看老版本说明文件。          \
";

#endif

#define TAB_ID_OTHER        0
#define TAB_ID_POWER        1
#define TAB_ID_LED          2
#define TAB_ID_RADIO        3
#define TAB_ID_CONFIG       4
#define TAB_ID_UPDATE       5

static char *GetHelpText( int iTabID )
{
    char *pcRet;

    switch( iTabID )
    {
    case TAB_ID_POWER:
        pcRet = (char *)c_pcHelpPower;
        break;
    case TAB_ID_LED:
        pcRet = (char *)c_pcHelpLed;
        break;
    case TAB_ID_RADIO:
        pcRet = (char *)c_pcHelpRadio;
        break;
    case TAB_ID_CONFIG:
        pcRet = (char *)c_pcHelpConfig;
        break;
    case TAB_ID_UPDATE:
        pcRet = (char *)c_pcHelpUpdate;
        break;
    case TAB_ID_OTHER:
        pcRet = (char *)c_pcHelpOther;
        break;
    default:
        pcRet = "标签错误";
        break;
    }

    return pcRet;
}

/////////////////////////////////////////////////////////////////////////////
// MyKBMS_Help dialog


MyKBMS_Help::MyKBMS_Help(CWnd* pParent /*=NULL*/)
	: CDialog(MyKBMS_Help::IDD, pParent)
{
	//{{AFX_DATA_INIT(MyKBMS_Help)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void MyKBMS_Help::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(MyKBMS_Help)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(MyKBMS_Help, CDialog)
	//{{AFX_MSG_MAP(MyKBMS_Help)
	ON_NOTIFY(TCN_SELCHANGE, IDC_TAB1, OnSelchangeTab1)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// MyKBMS_Help message handlers

BOOL MyKBMS_Help::OnInitDialog() 
{
	CDialog::OnInitDialog();

    // TODO: Add extra initialization here
#if LANGUAGE_ENGLISH
                           SetWindowPos(NULL, 0, 0, 845, 510, SWP_NOZORDER | SWP_NOMOVE);
    GetDlgItem(IDC_TAB1) ->SetWindowPos(NULL, 0, 0, 815, 460, SWP_NOZORDER | SWP_NOMOVE);
    GetDlgItem(IDC_EDIT1)->SetWindowPos(NULL, 0, 0, 800, 400, SWP_NOZORDER | SWP_NOMOVE);
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_OTHER,  _T("0 Simple to use and update log"));
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_POWER,  _T("1 Turn on/off and charge"));
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_LED,    _T("2 LED indicator")   );
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_RADIO,  _T("3 RF connections")    );
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_CONFIG, _T("4 Configure the keyboard")    );
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_UPDATE, _T("5 Upgrade the firmware")    );
#else
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_OTHER,  _T("0 简单使用和更新日志"));
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_POWER,  _T("1 开关机和充电"));
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_LED,    _T("2 LED指示灯")   );
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_RADIO,  _T("3 无线连接")    );
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_CONFIG, _T("4 配置键盘")    );
	((CTabCtrl *)GetDlgItem(IDC_TAB1))->InsertItem( TAB_ID_UPDATE, _T("5 升级固件")    );
#endif

	((CTabCtrl *)GetDlgItem(IDC_TAB1 ))->SetCurFocus( TAB_ID_OTHER );
    ((CEdit    *)GetDlgItem(IDC_EDIT1))->SetWindowText( GetHelpText(TAB_ID_OTHER) );

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void MyKBMS_Help::OnSelchangeTab1(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int iTabID;

	// TODO: Add your control notification handler code here
	iTabID = ((CTabCtrl *)GetDlgItem(IDC_TAB1 ))->GetCurFocus();
             ((CEdit    *)GetDlgItem(IDC_EDIT1))->SetWindowText( GetHelpText(iTabID) );

	*pResult = 0;
}
