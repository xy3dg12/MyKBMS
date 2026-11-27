
#include <stdint.h>
#include <string.h>

#include "stdint.h"
#include "dbgtl_log.h"
#include "hal_uart.h"

//////////////////////////////////////////////////////////////////////////
char *itona( long n, char *buf, int len, int base )
{   
    char *p;
    int minus;

    p = &buf[len];
    *--p = '\0';
    len --;

    if (n < 0)
    {
        minus = 1;
        n = -n;
    }
    else
    {
        minus = 0;
    }

    if (n == 0)
    {
        *--p = '0';
    }
    else
    {
        while (n > 0)
        {
            *--p = "0123456789abcdefghijklmnopqrstuvwxyz"[n % base];
            len --;
            if( len == 0 )
            {
                return p;
            }
            n /= base;
        }
        if (minus)
        {
            *--p = '-';
        }
    }

    return p;
}  

uint32_t wtlib_hextoascii( char *pcDesBuf, uint8_t *pu8SrcBuf, uint32_t len )
{
    int i;
    uint8_t temp;

    for( i=0; i<len; i++ )
    {
        *pcDesBuf++ = ' ';
        
        temp = ((*pu8SrcBuf)&0xf0) >> 4;
        *pcDesBuf++ = (temp>0x9) ? (temp+0x37) : (temp+0x30);

        temp = (*pu8SrcBuf++)&0x0f;
        *pcDesBuf++ = (temp>0x9) ? (temp+0x37) : (temp+0x30);
    }

    return i*3;
}

int UartWrite( void *pvBuf, uint32_t u32Len )
{
	uint8_t *pu8 = pvBuf;

	while( u32Len -- )
	{
		hal_uart_putchar( *pu8++ );
	}
    
    return 0;
}

//////////////////////////////////////////////////////////////////////////
bool g_bDbgtlLogEnable = 0;

//////////////////////////////////////////////////////////////////////////
const  char   s_acLrCr[]  = { 0x0d, 0x0a };
const  char   s_cSpace    = ' ';
const  char   s_acSpace[] = { 0x20, 0x20, 0x20, 0x20 };
       uint32_t s_u32XyLogFunLevel = 0;

//////////////////////////////////////////////////////////////////////////
// UART输出信息
// *pcAscii        输出字符串指针
// *pu8Data        输出数据指针,HEX形式
// u32DataLen8     输出数据长度,最大支持64字节
void dbgtl_log_hex( char *pcAscii, void *pvData, uint32_t u32DataLen8 )
{
    int   i;
    uint32_t u32DispLen8;
    uint32_t u32AsciiLen;
    uint8_t  *pu8Ptr;
    char   acUartTraceLogDispBuf[3*DBGTLLOGHEX_DATALEN_MAX];

    pu8Ptr = (uint8_t *)pvData;
    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        UartWrite( (void *)s_acSpace, sizeof(s_acSpace) );
    }

    // 查找"返回"
    if( memcmp( "返回", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        if( s_u32XyLogFunLevel > 0 )
        {
            s_u32XyLogFunLevel --;
        }
    }

    // 输出字符串部分
    UartWrite( pcAscii, u32AsciiLen );

    // 是否有数据要输出?
    if( pvData )
    {
        // 输出数据部分
        if( u32DataLen8 > DBGTLLOGHEX_DATALEN_MAX )
        {
            UartWrite( " 数据区超长", strlen(" 数据区超长") );
        }
        else
        {
            // 将HEX数据转换成ASCII
            u32DispLen8 = wtlib_hextoascii( acUartTraceLogDispBuf, pu8Ptr, u32DataLen8 );
            UartWrite( acUartTraceLogDispBuf, u32DispLen8 );
        }
    }

    // 输出回车换行
    UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
}

void dbgtl_log_dec( char *pcAscii, int32_t iData )
{
    int   i;
    uint32_t u32AsciiLen;
    char acDispBuf[16];
    char *pcDisp;

    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        UartWrite( (void *)s_acSpace, sizeof(s_acSpace) );
    }

    // 查找"返回"
    if( memcmp( "返回", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        if( s_u32XyLogFunLevel > 0 )
        {
            s_u32XyLogFunLevel --;
        }
    }

    // 输出字符串部分
    UartWrite( pcAscii, u32AsciiLen );
    UartWrite( (void *)&s_cSpace, 1 );

    // 输出十进制部分
    pcDisp = itona( iData, acDispBuf, sizeof(acDispBuf), 10 );
    UartWrite( pcDisp, strlen( pcDisp ) );

    // 输出回车换行
    UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr )  );
}

void dbgtl_log_str( char *pcAscii, char *pcStr )
{
    int   i;
    uint32_t u32AsciiLen;

    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        UartWrite( (void *)s_acSpace, sizeof(s_acSpace) );
    }

    // 查找"返回"
    if( memcmp( "返回", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        if( s_u32XyLogFunLevel > 0 )
        {
            s_u32XyLogFunLevel --;
        }
    }

    // 输出字符串部分
    UartWrite( pcAscii, u32AsciiLen );
    UartWrite( (void *)&s_cSpace, 1 );

    // 输出第二个字符串
    if( pcStr )
    {
        UartWrite( pcStr, strlen( pcStr ) );
    }

    // 输出回车换行
    UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
}

void dbgtl_log_memdump8( char *pcAscii, uint32_t u32Addr, uint32_t u32Len )
{
    int   i;
    uint32_t u32AsciiLen;

    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        UartWrite( (void *)s_acSpace, sizeof(s_acSpace) );
    }

    // 查找"返回"
    if( memcmp( "返回", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        if( s_u32XyLogFunLevel > 0 )
        {
            s_u32XyLogFunLevel --;
        }
    }

    // 输出字符串部分
    UartWrite( pcAscii, u32AsciiLen );

    // 输出回车换行
    UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );

    // 是否有数据要输出?
    while( u32Len > 4 )
    {
        dbgtl_log_hex( "  ", (void *)u32Addr, 4 );
        u32Addr += 4;

        u32Len  -= 4;
    }
    dbgtl_log_hex( "  ", (void *)u32Addr, u32Len );

    // 输出回车换行
    UartWrite( (void *)s_acLrCr, sizeof( s_acLrCr ) );
}
