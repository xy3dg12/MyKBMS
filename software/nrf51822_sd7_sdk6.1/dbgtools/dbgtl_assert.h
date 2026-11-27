
#ifndef DBGTL_ASSERT_H
#define DBGTL_ASSERT_H

#ifndef ASSERT_ENABLE
#define ASSERT_ENABLE               0
#endif

//////////////////////////////////////////////////////////////////////////
#if ASSERT_ENABLE > 0
void dbgtl_assert( uint32 u32ErrorCode, char *pcFileName, const char *pcFunName, uint32 u32LineNumber );
#define ASSERT( f )             {if(f){ dbgtl_assert( f, __FILE__, __FUNCTION__, __LINE__ ); }}
#else
#define ASSERT( f )
#endif

#endif  // DBGTL_ASSERT_H
