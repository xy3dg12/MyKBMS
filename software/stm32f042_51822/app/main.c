//                           _ooOoo_                           //
//                          o8888888o                          //
//                          88" . "88                          //
//                          (| -_- |)                          //
//                          O\  =  /O                          //
//                       ____/`---'\____                       //
//                     .'  \\|     |//  `.                     //
//                    /  \\|||  :  |||//  \                    //
//                   /  _||||| -:- |||||-  \                   //
//                   |   | \\\  -  /// |   |                   //
//                   | \_|  ''\---/''  |   |                   //
//                   \  .-\__  `-`  ___/-. /                   //
//                 ___`. .'  /--.--\  `. . __                  //
//              ."" '<  `.___\_<|>_/___.'  >'"".               //
//             | | :  `- \`.;`\ _ /`;.`/ - ` : | |             //
//             \  \ `-.   \_ __\ /__ _/   .-` /  /             //
//        ======`-.____`-.___\_____/___.-`____.-'======        //
//                           `=---='                           //
//                                                             //
//        ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^        //
//                   佛祖保佑       永不死机                   //
//                   心外无法       法外无心                   //


/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : main.c
* @brief          : Main program body
******************************************************************************
* @attention
*
* <h2><center>&copy; Copyright (c) 2019 STMicroelectronics.
* All rights reserved.</center></h2>
*
* This software component is licensed by ST under Ultimate Liberty license
* SLA0044, the "License"; You may not use this file except in compliance with
* the License. You may obtain a copy of the License at:
*                             www.st.com/SLA0044
*
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>

#include "include/wttc_types.h"

#include "main.h"
#include "usb_device.h"
#include "app_util.h"
#include "app_scheduler.h"

//////////////////////////////////////////////////////////////////////////
IWDG_HandleTypeDef hiwdg;

UART_HandleTypeDef huart2;
static uint8_t s_au8UartRecvBuf[20];

extern uint32                           g_u32SofCnt;
       TIMER_TASK_TCB                   s_stBackgroundTimerTask;
       TIMER_TASK_TCB                   s_stUartRxTimeOutTimerTCB;

static int                              g_iUartInit;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* USER CODE BEGIN PFP */
void DisableDFUBoot( void )
{
    FLASH_OBProgramInitTypeDef obData;

    HAL_FLASHEx_OBGetConfig(&obData);
    if(      obData.USERConfig & OB_BOOT_SEL_SET        // sel   == 1
        || ((obData.USERConfig & OB_BOOT0_SET) == 0) )  // boot0 == 0
    {
        // sel=0, boot0=1, boot1=1. Main Flash memory
        obData.USERConfig &= ~OB_BOOT_SEL_SET;
        obData.USERConfig |= (OB_BOOT1_SET | OB_BOOT0_SET);

        HAL_FLASH_Unlock();
        HAL_FLASH_OB_Unlock();

        HAL_FLASHEx_OBErase();
        HAL_FLASHEx_OBProgram( &obData );

        HAL_FLASH_Lock();
        HAL_FLASH_OB_Lock();
    }
}

void EnableDFUBoot( void )
{
    FLASH_OBProgramInitTypeDef obData;

    HAL_FLASHEx_OBGetConfig(&obData);
    // sel=0, boot0=0, boot1=1. System memory
    obData.USERConfig &= ~(OB_BOOT_SEL_SET | OB_BOOT0_SET);
    obData.USERConfig |= OB_BOOT1_SET;

    HAL_FLASH_Unlock();
    HAL_FLASH_OB_Unlock();

    HAL_FLASHEx_OBErase();
    HAL_FLASHEx_OBProgram( &obData );

    HAL_FLASH_Lock();
    HAL_FLASH_OB_Lock();
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void radio_recv_pack(void * p_event_data, uint16_t event_size)
{
    if( g_iUartInit )
    {
        HAL_HalfDuplex_EnableTransmitter( &huart2 );
        HAL_UART_Transmit( &huart2, "\xaa",       1,          10000 );
        if( event_size == 1 )
        {   // 控制键盘led
            HAL_UART_Transmit( &huart2, "\x01",       1, 10000 );
            HAL_UART_Transmit( &huart2, p_event_data, 1, 10000 );
            HAL_UART_Transmit( &huart2, "\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc\xcc", 17, 10000 );
        }
        else
        {   // xy report
            if( memcmp( p_event_data, "\x02\x3e\xcd\x11\x22\x33\x44\x55", 8 ) )
            {   // 发送给51822
                HAL_UART_Transmit( &huart2, p_event_data, 19, 10000 );
            }
            else
            {   // stm32进入DFU
                EnableDFUBoot();
            }
        }
        HAL_HalfDuplex_EnableReceiver( &huart2 );
        HAL_UART_AbortReceive_IT( &huart2 );
        HAL_UART_Receive_IT( &huart2, s_au8UartRecvBuf, 20 );
    }
}

/* USER CODE END 0 */

/**
* @brief  The application entry point.
* @retval int
*/
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 38400;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_HalfDuplex_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

void UartRxTimeOutTimerTask( void )
{
    // 接收超时，重新接收
    TimerTaskStop( &s_stUartRxTimeOutTimerTCB );

    HAL_HalfDuplex_EnableReceiver( &huart2 );
    HAL_UART_AbortReceive_IT( &huart2 );
    HAL_UART_Receive_IT( &huart2, s_au8UartRecvBuf, 20 );
}

void HAL_UART_RxFirstCallback(UART_HandleTypeDef *huart)
{
    // 收到第一字节，开始接收超时timer
    TimerTaskStart( &s_stUartRxTimeOutTimerTCB, 10 );
}

//////////////////////////////////////////////////////////////////////////
static uint32_t s_u32BlPwmVal;
static uint32_t s_u32BlPwmCnt = 0xffffffff;
void BlPwmTimer( void )
{
    if( s_u32BlPwmCnt != 0xffffffff )
    {
        s_u32BlPwmCnt ++;

        if( s_u32BlPwmCnt > s_u32BlPwmVal )
        {
            HAL_GPIO_WritePin( GPIOA, GPIO_PIN_6, GPIO_PIN_RESET );
        }
        else
        {
            HAL_GPIO_WritePin( GPIOA, GPIO_PIN_6, GPIO_PIN_SET );
        }

        if( s_u32BlPwmCnt > 20 )
        {
            s_u32BlPwmCnt = 0;
        }
    }
}

void Do51822Cmd( uint8_t *pu8Cmd )
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // set LED_VCC
    GPIO_InitStruct.Pin   = GPIO_PIN_0;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin( GPIOA, GPIO_PIN_0, GPIO_PIN_SET );

    switch( pu8Cmd[0] )
    {
    case 0x11:  // caps led on
        GPIO_InitStruct.Pin = GPIO_PIN_1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_1, GPIO_PIN_RESET );
        break;
    case 0x12:  // caps led off
        GPIO_InitStruct.Pin = GPIO_PIN_1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_1, GPIO_PIN_SET );
        break;

    case 0x21:  // pwr led on
        GPIO_InitStruct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_4, GPIO_PIN_RESET );
        break;
    case 0x22:  // pwr led off
        GPIO_InitStruct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_4, GPIO_PIN_SET );
        break;

    case 0x31:  // mute led on
        GPIO_InitStruct.Pin = GPIO_PIN_3;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_3, GPIO_PIN_RESET );
        break;
    case 0x32:  // mute led off
        GPIO_InitStruct.Pin = GPIO_PIN_3;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_3, GPIO_PIN_SET );
        break;

    case 0x41:  // set bl
        // set bl vcc
        GPIO_InitStruct.Pin = GPIO_PIN_5;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_5, GPIO_PIN_SET );
        // bl pwm pin
        GPIO_InitStruct.Pin = GPIO_PIN_6;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        HAL_GPIO_WritePin( GPIOA, GPIO_PIN_6, GPIO_PIN_SET );
        // 
        s_u32BlPwmVal = pu8Cmd[1] / 5;
        s_u32BlPwmCnt = 0;
        break;

    default:
        break;
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
#define XYGZL_REPORT_KB_ID              1                               /**< Id of reference to Keyboard Input Report. */
#define XYGZL_REPORT_MS_ID              2                               /**< Id of reference to Mouse Input Report containing movement data. */
#define XYGZL_REPORT_MM_ID              3                               /**< Id of 多媒体控制器. */
#define XYGZL_REPORT_XY_ID              4                               /**< Id of 自定义控制器. */
#define XYGZL_REPORT_CT_ID              5                               /**< Id of 控制键盘LED等. */
    uint8_t au8SendBuf[20];

    TimerTaskStop( &s_stUartRxTimeOutTimerTCB );

    memcpy( au8SendBuf, s_au8UartRecvBuf, 20 );
    HAL_UART_Receive_IT( &huart2, s_au8UartRecvBuf, 20 );

    switch( au8SendBuf[1] )
    {
    case XYGZL_REPORT_KB_ID:
        XyGzllKbSendRep( au8SendBuf+2 );
        break;

    case XYGZL_REPORT_MS_ID:
        XyGzllTpSendRep( au8SendBuf+2 );
        break;

    case XYGZL_REPORT_MM_ID:
        XyGzllMmSendRep( au8SendBuf+2 );
        break;

    case XYGZL_REPORT_XY_ID:
        XyGzllXySendRep( au8SendBuf+2, 15 );
        break;

    case XYGZL_REPORT_CT_ID:
        Do51822Cmd( au8SendBuf + 2 );
        break;

    default:
        HAL_Delay( 100 );
        HAL_UART_AbortReceive_IT( &huart2 );
        HAL_UART_Receive_IT( &huart2, s_au8UartRecvBuf, 20 );
        break;
    }
}

static void MX_GPIO_Init(void)
{
    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
}

static void MX_IWDG_Init(void)
{

  /* USER CODE BEGIN IWDG_Init 0 */

  /* USER CODE END IWDG_Init 0 */

  /* USER CODE BEGIN IWDG_Init 1 */

  /* USER CODE END IWDG_Init 1 */
  hiwdg.Instance = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_256;    // 大约3S
  hiwdg.Init.Window = 4095 / 9;
  hiwdg.Init.Reload = 4095 / 9;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IWDG_Init 2 */

  /* USER CODE END IWDG_Init 2 */

}

void GoToSTANDBYMode( void )
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /*Configure GPIO pins : PB8 PB1 */
    GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /*Configure GPIO pins : PF0 PF1 */
    GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

    /*Configure GPIO pins : PA0 PA1 PA3 PA4 
                           PA5 PA6 PA7 PA13 
                           PA14 */
    GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_3|GPIO_PIN_4 
                          |GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_13 
                          |GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    __HAL_RCC_GPIOB_CLK_DISABLE();
    __HAL_RCC_GPIOF_CLK_DISABLE();
    __HAL_RCC_GPIOA_CLK_DISABLE();

    // 喂狗，等待3s后重启
    HAL_IWDG_Refresh( &hiwdg );
    HAL_PWR_EnterSTANDBYMode();
}

void BackgroundTimerTask( void )
{
static int s_iPwrDnCnt    = 5;      // 上电后5秒内USB未连接则进入休眠
static int s_i51822Wakeup = 2;
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 判断USB是否连接
    if( g_u32SofCnt == 0 )
    {   // USB未连接
        s_iPwrDnCnt --;
        if( s_iPwrDnCnt == 0 )
        {
            GoToSTANDBYMode();
        }
    }
    else
    {   // USB已连接
        s_iPwrDnCnt = 2;            // 已连接后断开则2S后休眠

        // USB连接后唤醒51822，然后配置通讯串口
        if( s_i51822Wakeup == 2 )
        {   // 连接后拉高通讯引脚，唤醒51822
            GPIO_InitStruct.Pin = GPIO_PIN_2;
            GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
            HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
            HAL_GPIO_WritePin( GPIOA, GPIO_PIN_2, GPIO_PIN_SET );

            s_i51822Wakeup --;
        }
        else if( s_i51822Wakeup == 1 )
        {   // 拉高后1S，配置为UART引脚
            MX_USART2_UART_Init();

            // 发送进入URT模式命令
            HAL_HalfDuplex_EnableTransmitter( &huart2 );
            HAL_UART_Transmit( &huart2, "\xaa\x02\x3e\xdd\x11\x22\x33\x44\x55\x11\x22\x33\x44\x55\x11\x22\x33\x44\x55\x11",
                               20, 10000 );

            HAL_HalfDuplex_EnableReceiver( &huart2 );
            HAL_UART_Receive_IT( &huart2, s_au8UartRecvBuf, 20 );
            HAL_NVIC_EnableIRQ( USART2_IRQn );
            g_iUartInit = 1;

            s_i51822Wakeup --;
        }
    }

    // 清零SOF计数器，用于下次检测
    g_u32SofCnt = 0;
}

int main(void)
{
    int i;
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    //////////////////////////////////// 早期初始化 //////////////////////////////////////
    HAL_Init();
    MX_GPIO_Init();
    MX_IWDG_Init();

    // 测试，唤醒指示
#if 0
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin( GPIOA, GPIO_PIN_3, GPIO_PIN_SET );
    HAL_Delay( 20 );
#endif

    // 检测是否有USB电源
    if( !HAL_GPIO_ReadPin( GPIOB, GPIO_PIN_8 ) )
    {   // 没有USB电源
        // 检测通讯引脚，为高则拉低10S使51822休眠
        if( HAL_GPIO_ReadPin( GPIOA, GPIO_PIN_2 ) )
        {
            GPIO_InitStruct.Pin = GPIO_PIN_2;
            GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
            HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
            HAL_GPIO_WritePin( GPIOA, GPIO_PIN_2, GPIO_PIN_RESET );
            for( i=0; i<100; i++ )
            {
                HAL_IWDG_Refresh( &hiwdg );
                HAL_Delay( 100 );
            }
        }
        // 进入休眠
        GoToSTANDBYMode();
    }

    SystemClock_Config();
    DisableDFUBoot();

    // 初始化CRC32
    Crc32TableGen();

    // 系统初始化，用于读取flash中的配置结构体
    APP_SCHED_INIT(SCHED_MAX_EVENT_DATA_SIZE, SCHED_QUEUE_SIZE);
    TimerTaskInit();

//////////////////////////////////// 正确开机，继续初始化 //////////////////////////////////////
    TimerTaskRegister( &s_stBackgroundTimerTask, BackgroundTimerTask );
    TimerTaskStart   ( &s_stBackgroundTimerTask, 1000 );

    TimerTaskRegister( &s_stUartRxTimeOutTimerTCB, UartRxTimeOutTimerTask );

//////////////////////////////////// 初始化完毕，开始主循环 //////////////////////////////////////
    // 打开USB
    MX_USB_DEVICE_Init();
    while (1)
    {
        app_sched_execute();
        HAL_IWDG_Refresh( &hiwdg );
    }
    /* USER CODE END 3 */
}

#if 1   // 表在flash，节省ram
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
#else   // 表在ram，节省flash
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
// 分段计算CRC32，第一段ui32Crc32Ori应为0xffffffff，最后一段返回结果应取反(^0xffffffff)
unsigned long Crc32( unsigned long ui32Crc32Ori, const unsigned char * paui8Src, unsigned long ui32Len )
{
    while(0 != (ui32Len--))
    {
        ui32Crc32Ori = (ui32Crc32Ori >> 8) ^ s_au32Crc32ValTbl[(ui32Crc32Ori & 0xFF) ^ *paui8Src++];
    }

    return ui32Crc32Ori;
}

int memchk( uint8 *pu8Src, uint8 u8Des, uint32 u32Len )
{
    while( u32Len -- )
    {
        if( *pu8Src != u8Des )
        {
            return -1;
        }
        else
        {
            pu8Src++;
        }
    }

    return 0;
}

void sw_delay_us( uint32 us )
{
    volatile uint32 i;

    for( i=0; i<6*us; i++ );
}

/**
* @brief System Clock Configuration
* @retval None
*/
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
    RCC_CRSInitTypeDef RCC_CRSInitStruct = {0};
    
    /** Initializes the CPU, AHB and APB busses clocks 
    */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
    RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }
    /** Initializes the CPU, AHB and APB busses clocks 
    */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
        |RCC_CLOCKTYPE_PCLK1;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
    {
        Error_Handler();
    }
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
    PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;
    
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        Error_Handler();
    }
    /** Enable the SYSCFG APB clock 
    */
    __HAL_RCC_CRS_CLK_ENABLE();
    /** Configures CRS 
    */
    RCC_CRSInitStruct.Prescaler = RCC_CRS_SYNC_DIV1;
    RCC_CRSInitStruct.Source = RCC_CRS_SYNC_SOURCE_USB;
    RCC_CRSInitStruct.Polarity = RCC_CRS_SYNC_POLARITY_RISING;
    RCC_CRSInitStruct.ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(48000000,1000);
    RCC_CRSInitStruct.ErrorLimitValue = 34;
    RCC_CRSInitStruct.HSI48CalibrationValue = 32;
    
    HAL_RCCEx_CRSConfig(&RCC_CRSInitStruct);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
* @brief  This function is executed in case of error occurrence.
* @retval None
*/
void Error_Handler(void)
{
    /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    
    /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
* @brief  Reports the name of the source file and the source line number
*         where the assert_param error has occurred.
* @param  file: pointer to the source file name
* @param  line: assert_param error line source number
* @retval None
*/
void assert_failed(char *file, uint32_t line)
{ 
    /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

void app_error_handler(uint32_t error_code, uint32_t line_num, const uint8_t * p_file_name)
{
    CRITICAL_REGION_ENTER();

    error_code  = error_code;
    line_num    = line_num;
    p_file_name = p_file_name;

    while( 1 );
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
