
#include "../include/wttc_types.h"

void wtlib_bits_put( uint32 *des, uint32 pos, uint32 bitlen, uint32 val )
{
    val &= BM32( bitlen );

    des = des + (pos/32);
    pos = pos % 32;

    *des &= ~SBM32( bitlen, pos );
    *des |= SBF32( val, pos );
    if( pos + bitlen > 32 )
    {
        val = val >> (32-pos);
        bitlen = pos + bitlen -32;

        des ++;
        *des &= ~BM32( bitlen );
        *des |= val;
    }
}
