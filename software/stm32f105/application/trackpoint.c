
#define DBGTL_LOG_FILE_ENABLE   1

#include "wttc_types.h"
#include "wtclib.h"
#include "dbgtl_log.h"

#include "main.h"

#include "stm32f10x.h"
#include "gpio.h"
#include "uart.h"

#include "ucos_ii.h"

//////////////////////////////////////////////////////////////////////////

#define TP_UART_NUM                 2

#define MS_TIMEOUT_VAL              10000

#define TP_CLK_PIN_DIR_IN()         gpio_dir_in( GPIOA, 4 )
#define TP_CLK_PIN_GET()            gpio_get_bit( GPIOA, 4 )
#define TP_CLK_PIN_SET_HIGH()       {gpio_dir_out( GPIOA, 4 );gpio_set_bit( GPIOA, 4 );}
#define TP_CLK_PIN_SET_LOW()        {gpio_dir_out( GPIOA, 4 );gpio_clr_bit( GPIOA, 4 );}

#define TP_DAT_PIN_DIR_IN()         gpio_dir_in( GPIOA, 3 )
#define TP_DAT_PIN_GET()            gpio_get_bit( GPIOA, 3 )
#define TP_DAT_PIN_SET_HIGH()       {gpio_dir_out( GPIOA, 3 );gpio_set_bit( GPIOA, 3 );}
#define TP_DAT_PIN_SET_LOW()        {gpio_dir_out( GPIOA, 3 );gpio_clr_bit( GPIOA, 3 );}

//////////////////////////////////////////////////////////////////////////
static  uint8 s_u8RecvCnt = 0;

static OS_TMR *s_pstRecvTimeoutTimer;

//////////////////////////////////////////////////////////////////////////
static void delay_us( uint32 us )
{
  __IO uint32_t count = 0;
  const uint32_t utime = (12 * us / 7);
  do
  {
    if ( ++count > utime )
    {
      return ;
    }
  }
  while (1);
}

static void delay_ms( uint32 ms )
{
    for( int i=0; i<ms; i++ )
    {
        delay_us( 1000 );
    }
}

//////////////////////////////////////////////////////////////////////////

uint8 MSSendByte( uint8 dat )
{
    uint8  parityCnt = 0;
    uint8  i;
    uint16 timeCnt   = 0;

    if( TP_CLK_PIN_GET() )
    {
        delay_ms( 100 );
        if( TP_CLK_PIN_GET() )
        {
            // 1) 把时钟线拉低至少100 微秒
            TP_CLK_PIN_SET_LOW();
            delay_us( 200 );

            // 2) 把数据线拉低
            TP_DAT_PIN_SET_LOW();
            // 3) 释放时钟线
            TP_CLK_PIN_DIR_IN();

            // 发送8位数据
            for( i=0; i<8; i++ )
            {
                // 4) 等待设备把时钟线拉低
                while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
                {
                    timeCnt++;
                }
                // 5) 设置/复位数据线发送第一个数据位
                if( dat & BIT8(i) )
                {
                    TP_DAT_PIN_SET_HIGH();
                    parityCnt++;
                }
                else
                {
                    TP_DAT_PIN_SET_LOW();
                }
                // 6) 等待设备把时钟拉高
                while( !TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
                {
                    timeCnt++;
                }
            }

            // 7) 等待设备把时钟拉低
            while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            // 发送校验位
            if( parityCnt & 0x01 )
            {
                TP_DAT_PIN_SET_LOW();
            }
            else
            {
                TP_DAT_PIN_SET_HIGH();
            }
            while( !TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }

            // 9) 释放数据线
            TP_DAT_PIN_DIR_IN();
            // 10) 等待设备把数据线拉低
            while( TP_DAT_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            // 11) 等待设备把时钟线拉低
            while( TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }

            // 12) 等待设备释放数据线和时钟线
            while( !TP_DAT_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }
            while( !TP_CLK_PIN_GET() && (timeCnt<MS_TIMEOUT_VAL) )
            {
                timeCnt++;
            }

            if( timeCnt >= MS_TIMEOUT_VAL )
            {
                return 1;   // 发送超时
            }
            else
            {
                return 0;   // 发送成功
            }
        }
        else
        {
            return 2;       // 设备占用总线
        }
    }
    else
    {
        return 3;           // 设备占用总线
    }
}

void TpProc( uint8 *pu8Data )
{
    uint8 u8SendTmp;

    u8SendTmp = 0x01;   // 数据来自trackpoint
    UartWrite( NRF_UART_NUM, &u8SendTmp, 1, 0 );
    UartWrite( NRF_UART_NUM, pu8Data, 4, 0 );
//    DBGTL_LOG_HEX( "TP", buffer, 4 );
}

static void TpRecvTimeoutHandler(void *ptmr, void *parg)
{
    s_u8RecvCnt = 0;
}

//////////////////////////////////////////////////////////////////////////
int TrackpointInit( uint32 u32TpBaudrate, uint8 u8TpMoveSpeed )
{
    bool bTpPresent;
    int i;
    INT8U err;

    TP_CLK_PIN_DIR_IN();
    TP_DAT_PIN_DIR_IN();
    OSTimeDly( 100 );

    for( i=0; i<3; i++ )
    {
        // enable report
        bTpPresent = !MSSendByte( 0xf4 );
        // skip reponse
        OSTimeDly( 10 );

        if( bTpPresent )
        {
            if( MSSendByte( 0xf5 ) )     // 禁止报告
            {
                continue;
            }
            OSTimeDly( 10 );

            if( MSSendByte( 0xe2 ) )
            {
                continue;
            }
            OSTimeDly( 10 );
            if( MSSendByte( 0x81 ) )
            {
                continue;
            }
            OSTimeDly( 10 );

            if( MSSendByte( 0x4a ) )     // 设置灵敏度
            {
                continue;
            }
            OSTimeDly( 10 );
            if( MSSendByte( u8TpMoveSpeed ) )     // 灵敏度
            {
                continue;
            }
            OSTimeDly( 10 );
            if( MSSendByte( 0xf4 ) )     // 允许报告
            {
                continue;
            }
            OSTimeDly( 10 );

            // 初始化成功，打开tp接收串口，建立定时器
            UartOpen( TP_UART_NUM, u32TpBaudrate, NULL );
            s_pstRecvTimeoutTimer = OSTmrCreate( 3, 0, OS_TMR_OPT_ONE_SHOT, TpRecvTimeoutHandler, NULL, "", &err );

            break;
        }
    }

    if( !bTpPresent )
    {   // tp初始化失败
        return -1;
    }

    return 0;
}

int TrackpointProc( void )
{
    INT8U err;
static  uint8 au8RecvBuf[4];

    if( 1 == UartRead( TP_UART_NUM, au8RecvBuf+s_u8RecvCnt, 1, 0 ) )
    {
        // 如果是第一个数据则设置超时timer，防止数据错位
        if( s_u8RecvCnt == 0 )
        {
            OSTmrStart( s_pstRecvTimeoutTimer, &err );
        }

        s_u8RecvCnt++;
        if( s_u8RecvCnt >= 3 )
        {
            OSTmrStop( s_pstRecvTimeoutTimer, OS_TMR_OPT_NONE, NULL, &err );
            TpProc( au8RecvBuf );
            s_u8RecvCnt = 0;
        }
    }

    return 0;
}
