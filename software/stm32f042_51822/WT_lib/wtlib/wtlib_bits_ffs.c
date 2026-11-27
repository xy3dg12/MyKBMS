
#include "include/wttc_types.h"

uint32 wtlib_bits_ffs( uint32 val )
{
    uint32 i;

    for( i=31; i>0; i-- )
    {
        if( val & (1<<i) )
        {
            break;
        }
    }

    return i;
}
