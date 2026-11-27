
#include "include/wttc_types.h"

uint32 wtlib_bits_get( uint32 *src, uint32 pos, uint32 bitlen )
{
    uint32 ret;

    src = src + (pos/32);
    pos = pos % 32;

    ret = (*src >> pos) & BM32(bitlen);
    if( pos + bitlen > 32 )
    {
        src ++;
        ret |= (*src & BM32(pos + bitlen -32)) << (32-pos);
    }
    return ret;
}
