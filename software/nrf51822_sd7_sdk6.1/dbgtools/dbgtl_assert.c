
#include "include/wttc_types.h"

#include "dbgtl_assert.h"
#include "dbgtl_log.h"

//////////////////////////////////////////////////////////////////////////
void dbgtl_assert( uint32 u32ErrorCode, char *pcFileName, const char *pcFunName, uint32 u32LineNumber )
{
    DBGTL_LOG_FUN_ENABLE( 1 );

    DBGTL_LOG_STR( "", NULL );
    DBGTL_LOG_STR( "!!! ASSERT !!!", (char *)pcFunName );
    DBGTL_LOG_HEX( "! ERROR CODE !",  &u32ErrorCode,  4 );
    DBGTL_LOG_DEC( pcFileName, u32LineNumber );

    DBGTL_LOG_FUN_RESTORE();
}
