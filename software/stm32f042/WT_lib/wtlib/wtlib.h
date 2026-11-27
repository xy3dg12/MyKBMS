
#ifndef WTLIB_H
#define WTLIB_H

uint32 wtlib_bits_get( uint32 *src, uint32 pos, uint32 bitlen );
uint32 wtlib_bits_ffs( uint32 val );
void   wtlib_bits_put( uint32 *des, uint32 pos, uint32 bitlen, uint32 val );

uint16 wtlib_crc16( const uint8 *pu8Src, uint32 u32Len8 );
uint32 wtlib_crc32( const uint8 *pu8Src, uint32 u32Len8 );

uint16 wtlib_crc16_tc( const uint8 *pu8Src, uint32 u32Len8 );

uint32 wtlib_hextoascii( char *pcDesBuf, uint8 *pu8SrcBuf, uint32 len );

uint32 wtlib_memchk( const void *cs, uint8 val, uint32 count);

#endif  // WTLIB_H
