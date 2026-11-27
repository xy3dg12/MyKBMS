
#if 0


#define DBGTL_LOG_FILE_ENABLE       0

#include "wtclib/wtclib.h"
#include "include/wttc_types.h"

#include "bsp/systemerror.h"
#include "dbgtl_log.h"

//////////////////////////////////////////////////////////////////////////
uint32 dbgtl_StackGetPtr(void);
uint32 dbgtl_StackGetBegin( void );
uint32 dbgtl_StackGetEnd( void );

//////////////////////////////////////////////////////////////////////////
void dbgtl_chkstack( void )
{
       uint32 u32StackCur   = dbgtl_StackGetPtr() - 200;  // 输出函数约占200字节堆栈
       uint32 u32StackEnd   = dbgtl_StackGetEnd();
static uint32 s_u32StackMax = 0xffffffff;

    DBGTL_LOG_FUN_ENABLE( 1 );

    // 判断是否超界
    if( u32StackCur <= u32StackEnd )
    {
        DBGTL_LOG_HEX( "致命错误 堆栈超界 !!!", &u32StackCur, 4 );
        SystemError( SYSERR_NUM_STACKOVERFLOW,
                     "严重错误!!!堆栈溢出!!! :",
                     u32StackCur );

    }

    // 是否刷新纪录
    if( u32StackCur < s_u32StackMax )
    {
        s_u32StackMax = u32StackCur;
        DBGTL_LOG_HEX( "", NULL, 0 );
        DBGTL_LOG_HEX( "!!!堆栈新纪录!!! :", &u32StackCur, 4 );
        DBGTL_LOG_DEC( "!!! 剩余空间 !!! :", u32StackCur - u32StackEnd );
    }

    DBGTL_LOG_FUN_RESTORE();
}

void dbgtl_stastack( void )
{
       uint32 *pu32StackEnd   = (uint32 *)dbgtl_StackGetEnd();
       uint32 u32StackFree;
static uint32 s_u32StackFreeMin = 0xffffffff;

    DBGTL_LOG_FUN_ENABLE( 1 );

    // 从栈顶向下寻找使用痕迹（非0x55555555）
    u32StackFree = 0;
    while( 1 )
    {
        if( *pu32StackEnd != 0x55555555 )
        {   // 此处已被堆栈使用过
            break;
        }
        else
        {   // 此处尚未使用
            pu32StackEnd ++;    // 下一地址+4byte
            u32StackFree += 4;  // 剩余空间+4byte
        }
    }
    // 堆栈是否用尽
    if( u32StackFree < 4 )
    {
        SystemError( SYSERR_NUM_STACKOVERFLOW,
                     "严重错误!!!堆栈用尽!!! :",
                     u32StackFree );
    }

    // 是否刷新纪录
    if( u32StackFree < s_u32StackFreeMin )
    {
        s_u32StackFreeMin = u32StackFree;
        DBGTL_LOG_HEX( "", NULL, 0 );
        DBGTL_LOG_HEX( "!!!堆栈新纪录!!! :", &pu32StackEnd, 4 );
        DBGTL_LOG_DEC( "!!! 剩余空间 !!! :", s_u32StackFreeMin );
    }

    DBGTL_LOG_FUN_RESTORE();
}

#endif
