/**
******************************************************************************
* @file    main.c
* @author  MCD Application Team
* @version V1.0.1
* @date    11-November-2013
* @brief   Main program body
******************************************************************************
* @attention
*
* <h2><center>&copy; COPYRIGHT 2013 STMicroelectronics</center></h2>
*
* Licensed under MCD-ST Liberty SW License Agreement V2, (the "License");
* You may not use this file except in compliance with the License.
* You may obtain a copy of the License at:
*
*        http://www.st.com/software_license_agreement_liberty_v2
*
* Unless required by applicable law or agreed to in writing, software 
* distributed under the License is distributed on an "AS IS" BASIS, 
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*
******************************************************************************
*/

#define DBGTL_LOG_FILE_ENABLE       1

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "bsp.h"
#include "stm32f10x.h"

#include "wttc_types.h"
#include "wtclib.h"
#include "dbgtl_log.h"
#include "dbgtl_port.h"

#include "ucos_ii.h"

#include "uart.h"

int TrackpointInit( uint32 u32TpBaudrate, uint8 u8TpMoveSpeed );
int TrackpointProc( void );

//////////////////////////////////////////////////////////////////////////
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

//////////////////////////////////////////////////////////////////////////
#define APP_TASK_START_PRIO         3
#define APP_TASK_START_STK_SIZE     1024
static  OS_STK          App_TaskStartStk[APP_TASK_START_STK_SIZE];

extern uint32_t __IO USB_Host_Application_Ready;

static  void  App_TaskStart (void *p_arg)
{
    RCC_ClocksTypeDef  RCC_Clocks;
    uint32 u32TpBaudrate;
    uint8  u8TpMoveSpeed;

    DBGTL_LOG_FUN_ENABLE( 1 );

    OS_CPU_SysTickInit();                                       /* Initialize the SysTick.                              */
    OSStatInit();                                               /* Determine CPU capacity.                              */

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    RCC_GetClocksFreq( &RCC_Clocks );

    // 初始化trace模块
    dbgtl_init();
    DBGTL_LOG_STR( "\n\r\n\r\n\rchip start ...", NULL);

    // 初始化与主cpu通讯串口
    UartOpen( NRF_UART_NUM, 14400, NULL );

    // 接收tp配置参数
    UartReadWait( NRF_UART_NUM, &u32TpBaudrate, sizeof(u32TpBaudrate), 0 );
    UartReadWait( NRF_UART_NUM, &u8TpMoveSpeed, sizeof(u8TpMoveSpeed), 0 );
    // 初始化tp
    if( TrackpointInit( u32TpBaudrate, u8TpMoveSpeed ) )
    {
        DBGTL_LOG_STR( "Trackpoint init fail !!!", NULL);
    }

    /* Initialize the BSP layer */
    LowLevel_Init();

    while( 1 )
    {
//        OSTimeDly( 1 );
        
        /* Handle USB Host background process */
        USBH_USR_BackgroundProcess();

        TrackpointProc();
    }

    DBGTL_LOG_FUN_RESTORE;
}

/**
* @brief  Main program.
* @param  None
* @retval None
*/ 
int main(void)
{
    INT8U  os_err;

    // 重定位异常向量表
    NVIC_SetVectorTable( NVIC_VectTab_FLASH, 0x2000 );

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);

    OSInit();
 
    os_err = OSTaskCreateExt((void (*)(void *)) App_TaskStart,  /* Create the start task.                               */
                             (void          * ) 0,
                             (OS_STK        * )&App_TaskStartStk[APP_TASK_START_STK_SIZE - 1],
                             (INT8U           ) APP_TASK_START_PRIO,
                             (INT16U          ) APP_TASK_START_PRIO,
                             (OS_STK        * )&App_TaskStartStk[0],
                             (INT32U          ) APP_TASK_START_STK_SIZE,
                             (void          * )0,
                             (INT16U          )(OS_TASK_OPT_STK_CLR | OS_TASK_OPT_STK_CHK));

#if (OS_TASK_NAME_SIZE >= 11)
    OSTaskNameSet(APP_TASK_START_PRIO, (INT8U *)"Start Task", &os_err);
#endif

    OSStart();                                                  /* Start multitasking (i.e. give control to uC/OS-II).  */
}

#ifdef  USE_FULL_ASSERT
/**
* @brief  Reports the name of the source file and the source line number
*   where the assert_param error has occurred.
* @param  file: pointer to the source file name
* @param  line: assert_param error line source number
* @retval None
*/
void assert_failed(uint8_t* file, uint32_t line)
{
/* User can add his own implementation to report the file name and line number,
ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    
    /* Infinite loop */
    while (1)
    {}
}
#endif

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/

void  USR_KEYBRD_Init (void)
{
    DBGTL_LOG_STR( "USR_KEYBRD_Init", NULL );
}
void  USR_KEYBRD_ProcessData (uint8_t pbuf)
{
    DBGTL_LOG_HEX( "USR_KEYBRD_ProcessData", &pbuf, 1 );
}
void  USR_MOUSE_Init (void)
{
    DBGTL_LOG_STR( "USR_MOUSE_Init", NULL );
}
void  USR_MOUSE_ProcessData (uint8_t *data)
{
    uint8_t u8SendTmp;

    u8SendTmp = 0x02;   // 数据来自鼠标
    UartWrite( NRF_UART_NUM, &u8SendTmp, 1, 0 );
    UartWrite( NRF_UART_NUM, data, 4, 0 );
//    DBGTL_LOG_HEX( "MS", data, 4 );
}
void  USR_REPORT_Init (void)
{
    DBGTL_LOG_STR( "USR_REPORT_Init", NULL );
}
void  USR_REPORT_ProcessData (uint8_t *data)
{
    uint8_t u8SendTmp;

    u8SendTmp = 0x02;   // 数据来自鼠标
    UartWrite( NRF_UART_NUM, &u8SendTmp, 1, 0 );
    UartWrite( NRF_UART_NUM, data, 4, 0 );
//    DBGTL_LOG_HEX( "RP", data, 4 );
}

//////////////////////////////////////////////////////////////////////////
void          App_TaskCreateHook      (OS_TCB          *ptcb)
{
}

void          App_TaskDelHook         (OS_TCB          *ptcb)
{
}

void          App_TaskIdleHook        (void)
{
    __WFI();
}

void          App_TaskStatHook        (void)
{
}

void          App_TCBInitHook         (OS_TCB          *ptcb)
{
}

void          App_TaskSwHook          (void)
{
}

void          App_TimeTickHook        (void)
{
}
