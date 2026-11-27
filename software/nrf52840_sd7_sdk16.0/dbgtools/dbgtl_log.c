
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#include "include/wttc_types.h"
#include "dbgtools/dbgtl_log.h"

//#include "app_uart.h"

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

uint32 wtlib_hextoascii( char *pcDesBuf, uint8 *pu8SrcBuf, uint32 len )
{
    int i;
    uint8 temp;

    for( i=0; i<len; i++ )
    {
        *pcDesBuf++ = ' ';

        temp = ((*pu8SrcBuf)&0xf0) >> 4;
        *pcDesBuf++ = (temp>0x9) ? (temp+0x37) : (temp+0x30);

        temp = (*pu8SrcBuf++)&0x0f;
        *pcDesBuf++ = (temp>0x9) ? (temp+0x37) : (temp+0x30);

        if( (i % 4) == 3 )
        {
            *pcDesBuf++ = ' ';
        }
    }

    return len*3 + len/4;
}

int dbgtl_uart_write( void *pvBuf, uint32 u32Len );


//////////////////////////////////////////////////////////////////////////
char g_bDbgtlLogEnable = 1;

//////////////////////////////////////////////////////////////////////////
const static char   s_acLrCr[]  = { 0x0d, 0x0a };
const static char   s_cSpace    = ' ';
const static char   s_acSpace[] = { 0x20, 0x20, 0x20, 0x20 };
      static uint32 s_u32XyLogFunLevel = 0;

//////////////////////////////////////////////////////////////////////////
// UART输出信息
// *pcAscii        输出字符串指针
// *pu8Data        输出数据指针,HEX形式
// u32DataLen8     输出数据长度,最大支持64字节
void dbgtl_log_hex( char *pcAscii, void *pvData, uint32 u32DataLen8 )
{
    int   i;
    uint32 u32DispLen8;
    uint32 u32AsciiLen;
    uint8  *pu8Ptr;
    char   acUartTraceLogDispBuf[3*DBGTLLOGHEX_DATALEN_MAX];

    pu8Ptr = (uint8 *)pvData;
    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        dbgtl_uart_write( (void *)s_acSpace, sizeof(s_acSpace) );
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
    dbgtl_uart_write( pcAscii, u32AsciiLen );

    // 是否有数据要输出?
    if( pvData )
    {
        // 输出数据部分
        if( u32DataLen8 > DBGTLLOGHEX_DATALEN_MAX )
        {
            dbgtl_uart_write( " 数据区超长", strlen(" 数据区超长") );
        }
        else
        {
            // 将HEX数据转换成ASCII
            u32DispLen8 = wtlib_hextoascii( acUartTraceLogDispBuf, pu8Ptr, u32DataLen8 );
            dbgtl_uart_write( acUartTraceLogDispBuf, u32DispLen8 );
        }
    }

    // 输出回车换行
    dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
}

void dbgtl_log_dec( char *pcAscii, int32 iData )
{
    int   i;
    uint32 u32AsciiLen;
    char acDispBuf[16];
    char *pcDisp;

    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        dbgtl_uart_write( (void *)s_acSpace, sizeof(s_acSpace) );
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
    dbgtl_uart_write( pcAscii, u32AsciiLen );
    dbgtl_uart_write( (void *)&s_cSpace, 1 );

    // 输出十进制部分
    pcDisp = itona( iData, acDispBuf, sizeof(acDispBuf), 10 );
    dbgtl_uart_write( pcDisp, strlen( pcDisp ) );

    // 输出回车换行
    dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr )  );
}

void dbgtl_log_str( char *pcAscii, char *pcStr )
{
    int   i;
    uint32 u32AsciiLen;

    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        dbgtl_uart_write( (void *)s_acSpace, sizeof(s_acSpace) );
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
    dbgtl_uart_write( pcAscii, u32AsciiLen );
    dbgtl_uart_write( (void *)&s_cSpace, 1 );

    // 输出第二个字符串
    if( pcStr )
    {
        dbgtl_uart_write( pcStr, strlen( pcStr ) );
    }

    // 输出回车换行
    dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
}

void dbgtl_log_memdump8( char *pcAscii, uint32 u32Addr, uint32 u32Len )
{
    int   i;
    uint32 u32AsciiLen;

    u32AsciiLen = strlen( pcAscii );

    // 查找"入口"
    if( memcmp( "入口", pcAscii+u32AsciiLen-5, 4 ) == 0 )
    {
        // 输出函数前换行
        if( s_u32XyLogFunLevel == 0 )
        {
            dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
        }
        s_u32XyLogFunLevel ++;
    }

    // 输出函数前空格
    for( i=0; i<s_u32XyLogFunLevel; i++ )
    {
        dbgtl_uart_write( (void *)s_acSpace, sizeof(s_acSpace) );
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
    dbgtl_uart_write( pcAscii, u32AsciiLen );

    // 输出回车换行
    dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );

    // 是否有数据要输出?
    while( u32Len > 16 )
    {
        dbgtl_log_hex( "  ", (void *)u32Addr, 16 );
        u32Addr += 16;

        u32Len  -= 16;
    }
    dbgtl_log_hex( "  ", (void *)u32Addr, u32Len );

    // 输出回车换行
    dbgtl_uart_write( (void *)s_acLrCr, sizeof( s_acLrCr ) );
}

void dbgtl_log_printf( char *pcAscii, ... )
{
    va_list argptr;
    uint32  u32CharCnt;
    char    acSendBuf[128];

    va_start(argptr, pcAscii);
    u32CharCnt = vsprintf( acSendBuf, pcAscii, argptr );
    va_end(argptr);

    dbgtl_uart_write( acSendBuf, u32CharCnt );
}
