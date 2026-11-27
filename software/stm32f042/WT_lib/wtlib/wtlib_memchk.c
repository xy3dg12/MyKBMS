
#include "include/wttc_types.h"

uint32 wtlib_memchk( const void *cs, uint8 val, uint32 count)
{
    const uint8  *su1;
          uint32  res = 0;

    for( su1 = cs; 0 < count; ++su1, count--)
    {
        if ((res = *su1 - val) != 0)
        {
            break;
        }
    }

    return res;
}
