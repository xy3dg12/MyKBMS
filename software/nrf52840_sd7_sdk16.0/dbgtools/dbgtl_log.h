
#ifndef DBGTL_LOG_H
#define DBGTL_LOG_H

#define DBGTLLOGHEX_DATALEN_MAX        64

#ifndef DBGTL_LOG_FILE_ENABLE
#define DBGTL_LOG_FILE_ENABLE          0
#endif

//////////////////////////////////////////////////////////////////////////
// 在 include 此文件之前定义 DBGTL_LOG_FILE_ENABLE,控制整个文件是否允许LOG.
// DBGTL_LOG_FUN_ENABLE放在函数声明变量之后,控制该函数是否允许LOG.
#if DBGTL_LOG_FILE_ENABLE > 0

#include <stdarg.h>

extern bool g_bDbgtlLogEnable;

void dbgtl_log_hex     ( char *pcAscii, void *pvData, uint32 u32DataLen8 );
void dbgtl_log_dec     ( char *pcAscii, int32 iData );
void dbgtl_log_str     ( char *pcAscii, char *pcStr );
void dbgtl_log_memdump8( char *pcAscii, uint32 u32Addr, uint32 u32Len );
void dbgtl_log_printf  ( char *pcAscii, ... );

#define DBGTL_LOG_HEX( pcAscii, pvData, u32DataLen8 )      { if(g_bDbgtlLogEnable) dbgtl_log_hex( pcAscii, pvData, u32DataLen8 ); }
#define DBGTL_LOG_DEC( pcAscii, iData )                    { if(g_bDbgtlLogEnable) dbgtl_log_dec( pcAscii, iData ); }
#define DBGTL_LOG_STR( pcAscii, pcStr )                    { if(g_bDbgtlLogEnable) dbgtl_log_str( pcAscii, pcStr ); }
#define DBGTL_LOG_MEMDUMP8( pcAscii, u32Addr, u32Len )     { if(g_bDbgtlLogEnable) dbgtl_log_memdump8( pcAscii, u32Addr, u32Len ); }
#define DBGTL_LOG_PRINTF( ... )                            { if(g_bDbgtlLogEnable) dbgtl_log_printf( __VA_ARGS__ ); }
#define DBGTL_LOG_FUN_ENABLE( e )                          bool bDbgtlLogEnableBak = g_bDbgtlLogEnable; bDbgtlLogEnableBak = bDbgtlLogEnableBak; g_bDbgtlLogEnable = e
#define DBGTL_LOG_FUN_INHERIT()                            bool bDbgtlLogEnableBak = g_bDbgtlLogEnable
#define DBGTL_LOG_FUN_RESTORE()                            g_bDbgtlLogEnable = bDbgtlLogEnableBak

#else

#define DBGTL_LOG_HEX( ... )
#define DBGTL_LOG_DEC( ... )
#define DBGTL_LOG_STR( ... )
#define DBGTL_LOG_MEMDUMP8( ... )
#define DBGTL_LOG_PRINTF( ... )
#define DBGTL_LOG_FUN_ENABLE( e )
#define DBGTL_LOG_FUN_INHERIT()
#define DBGTL_LOG_FUN_RESTORE()

#endif

#endif  // DBGTL_LOG_H
