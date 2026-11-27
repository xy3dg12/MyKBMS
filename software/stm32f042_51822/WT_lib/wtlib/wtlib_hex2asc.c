
#include "include/wttc_types.h"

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
    }

    return i*3;
}
