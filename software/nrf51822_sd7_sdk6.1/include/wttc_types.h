
#ifndef XY_TYPES_H
#define XY_TYPES_H

//////////////////////////////////////////////////////////////////////////
typedef signed   char           int8;           /* 1 byte  :           -128 <-> 127           */
typedef unsigned char           uint8;          /* 1 byte  :              0 <-> 255           */
typedef signed   short          int16;          /* 2 bytes :              0 <-> 65,536        */
typedef unsigned short          uint16;         /* 2 bytes :        -32,768 <-> 32,767        */
typedef signed   int            int32;          /* 4 bytes : -2,147,483,648 <-> 2,147,483,647 */
typedef unsigned int            uint32;         /* 4 bytes :              0 <-> 4,294,967,295 */
// typedef          int            bool;           /* 4 bytes :              0 <-> 1             */
typedef unsigned short          result;         /* 4 bytes :              0 <-> 65,536        */

typedef signed char             int8_t;
typedef signed short            int16_t;
typedef signed int              int32_t;

typedef unsigned char           uint8_t;
typedef unsigned short          uint16_t;
typedef unsigned int            uint32_t;

typedef int32_t                 S32;
typedef int16_t                 S16;
typedef int8_t                  S8;

#define S8_MAX                  (127)
#define S8_MIN                  (-128)
#define S16_MAX                 (32767)
#define S16_MIN                 (-32768)
#define S32_MAX                 (2147483647)
#define S32_MIN                 (-2147483648uL)

typedef uint32_t                U32;
typedef uint16_t                U16;
typedef uint8_t                 U8;

#define U8_MAX                  (255)
#define U16_MAX                 (65535u)
#define U32_MAX                 (4294967295uL)

//////////////////////////////////////////////////////////////////////////
#ifndef TRUE
#define TRUE                    1
#endif
#ifndef FALSE
#define FALSE                   0
#endif

#ifndef NULL
#define NULL                    ((void *)0)
#endif

//////////////////////////////////////////////////////////////////////////
// BIT16( 6 )    = 0b 00000000 01000000
#define BIT32(x)                ( (uint32)1 << (x) )
#define BIT16(x)                ( (uint16)1 << (x) )
#define BIT8(x)                 ( (uint8 )1 << (x) )
// SBF16( 5, 7 ) = 0b 00000010 10000000
#define SBF32(v,s)              (((uint32)(v)) << (s))
#define SBF16(v,s)              (((uint16)(v)) << (s))
#define SBF8(v,s)               (((uint8 )(v)) << (s))
// BM16( 4 )     = 0b 00000000 00001111
#define BM32(f)                 ( BIT32(f) - 1)
#define BM16(f)                 ( BIT16(f) - 1)
#define BM8(f)                  ( BIT8(f)  - 1)
// SBM16( 4, 5 ) = 0b 00000001 11100000
#define SBM32(m,s)              ( SBF32( BM32( m ), s ) )
#define SBM16(m,s)              ( SBF16( BM16( m ), s ) )
#define SBM8(m,s)               (  SBF8( BM8( m ),  s ) )

//////////////////////////////////////////////////////////////////////////
#define PORT_BITSSET( a, b )     { (a) = (a) | b;}
#define PORT_BITSCLR( a, b )     { (a) = (a) & ~b;}
#define PORT_BITSGET( a, b )     ( (a) & b )

//////////////////////////////////////////////////////////////////////////
// 0x12345678 => 0x78563412
#define LONG_SWAP(n)            ( (((n)&0x000000ff)<<24) \
                                + (((n)&0x0000ff00)<<8 ) \
                                + (((n)&0x00ff0000)>>8 ) \
                                + (((n)&0xff000000)>>24) )
// 0x1234 => 0x3412
#define WORD_SWAP(n)            ( (((n)&0x00ff)<<8)  \
                                + (((n)&0xff00)>>8)  )

//////////////////////////////////////////////////////////////////////////
//   12 => 0x0c
#define BCD2HEX8(b)             ( (((b)>>4)&0x0f)*10 + ((b)&0x0f) )
// 0x12 => 18
#define HEX2BCD8(h)             ( (((h)/10)<<4) + ((h)%10) )

//////////////////////////////////////////////////////////////////////////
// #define MAX(a, b)               ( (a)>(b) ? (a) : (b) )
// #define MIN(a, b)               ( (a)<(b) ? (a) : (b) )

//////////////////////////////////////////////////////////////////////////
#define MAKE_U32_LITENDIAN( p8 )        ( ((*((uint8 *)(p8)+0))<<0 ) + ((*((uint8 *)(p8)+1))<<8 ) + ((*((uint8 *)(p8)+2))<<16) + ((*((uint8 *)(p8)+3))<<24) )
#define MAKE_U24_LITENDIAN( p8 )        ( ((*((uint8 *)(p8)+0))<<0 ) + ((*((uint8 *)(p8)+1))<<8 ) + ((*((uint8 *)(p8)+2))<<16)                              )
#define MAKE_U16_LITENDIAN( p8 )        ( ((*((uint8 *)(p8)+0))<<0 ) + ((*((uint8 *)(p8)+1))<<8 )                                                           )
#define MAKE_U32_BIGENDIAN( p8 )        ( ((*((uint8 *)(p8)+0))<<24) + ((*((uint8 *)(p8)+1))<<16) + ((*((uint8 *)(p8)+2))<<8 ) + ((*((uint8 *)(p8)+3))<< 0) )
#define MAKE_U24_BIGENDIAN( p8 )        ( ((*((uint8 *)(p8)+0))<<16) + ((*((uint8 *)(p8)+1))<<8 ) + ((*((uint8 *)(p8)+2))<<0 )                              )
#define MAKE_U16_BIGENDIAN( p8 )        ( ((*((uint8 *)(p8)+0))<<8 ) + ((*((uint8 *)(p8)+1))<<0 )                                                           )

#define PUT_U32_LITENDIAN( p8, u32 )    { *((uint8 *)(p8)+0)=(u32)>>0 ; *((uint8 *)(p8)+1)=(u32)>>8 ; *((uint8 *)(p8)+2)=(u32)>>16; *((uint8 *)(p8)+3)=(u32)>>24;}
#define PUT_U24_LITENDIAN( p8, u24 )    { *((uint8 *)(p8)+0)=(u24)>>0 ; *((uint8 *)(p8)+1)=(u24)>>8 ; *((uint8 *)(p8)+2)=(u24)>>0 ;                              }
#define PUT_U16_LITENDIAN( p8, u16 )    { *((uint8 *)(p8)+0)=(u16)>>0 ; *((uint8 *)(p8)+1)=(u16)>>8 ;                                                            }
#define PUT_U32_BIGENDIAN( p8, u32 )    { *((uint8 *)(p8)+0)=(u32)>>24; *((uint8 *)(p8)+1)=(u32)>>16; *((uint8 *)(p8)+2)=(u32)>>8 ; *((uint8 *)(p8)+3)=(u32)>>0 ;}
#define PUT_U24_BIGENDIAN( p8, u24 )    { *((uint8 *)(p8)+0)=(u24)>>16; *((uint8 *)(p8)+1)=(u24)>>8 ; *((uint8 *)(p8)+2)=(u24)>>0 ;                              }
#define PUT_U16_BIGENDIAN( p8, u16 )    { *((uint8 *)(p8)+0)=(u16)>>8 ; *((uint8 *)(p8)+1)=(u16)>>0 ;                                                            }

//////////////////////////////////////////////////////////////////////////
// (3,4)=4  (4,4)=4  (5,4)=8
// (6,7)=7  (7,7)=7  (8,7)=14
#define XUP2N(x,n)                      ( ( (((x)+(n)-1)) / n ) * n )
// (3,4)=1  (4,4)=1  (5,4)=2
// (6,7)=1  (7,7)=1  (8,7)=2
#define XDIV2N(x,n)                     ( ( (((x)+(n)-1)) / n ) )

//////////////////////////////////////////////////////////////////////////
#define ARR_SIZE(a)                     (sizeof((a))/sizeof((a[0])))

#endif  // XY_TYPES_H
