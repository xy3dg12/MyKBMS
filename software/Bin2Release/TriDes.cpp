// TriDes.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

#include <string.h>
#include <stdlib.h>

/////////////////////////////////////////////////////////////////////////
void Byte8_Bit64(unsigned char *Bit64,unsigned char *Byte8)
{
    unsigned char i, j, tmp;
    for(i=0; i<8; i++) 
    {
        for (j=0; j<8; j++) 
        {
            tmp = Byte8[i];
            Bit64[i*8+7-j] = tmp>>j & 0x01;
        }
    }
}

void DEScrypt(unsigned char *subkey,unsigned char *dest,unsigned char *sour,unsigned char flag)
{
    unsigned char i,j;
    unsigned char m, PS2, PS1,tmp;
    unsigned char *T, *W,*L0,*R0;
    unsigned char Q[8];
    unsigned char FRK[64];
    unsigned char LR[64]; 

    const unsigned char IP[] = {
    58-1, 50-1, 42-1, 34-1, 26-1, 18-1, 10-1,  2-1,
    60-1, 52-1, 44-1, 36-1, 28-1, 20-1, 12-1,  4-1,
    62-1, 54-1, 46-1, 38-1, 30-1, 22-1, 14-1,  6-1,
    64-1, 56-1, 48-1, 40-1, 32-1, 24-1, 16-1,  8-1,
    57-1, 49-1, 41-1, 33-1, 25-1, 17-1,  9-1,  1-1,
    59-1, 51-1, 43-1, 35-1, 27-1, 19-1, 11-1,  3-1,
    61-1, 53-1, 45-1, 37-1, 29-1, 21-1, 13-1,  5-1,
    63-1, 55-1, 47-1, 39-1, 31-1, 23-1, 15-1,  7-1 
    };

    const unsigned char IP_1[] = {
    40-1, 8-1, 48-1, 16-1, 56-1, 24-1, 64-1, 32-1,
    39-1, 7-1, 47-1, 15-1, 55-1, 23-1, 63-1, 31-1,
    38-1, 6-1, 46-1, 14-1, 54-1, 22-1, 62-1, 30-1,
    37-1, 5-1, 45-1, 13-1, 53-1, 21-1, 61-1, 29-1,
    36-1, 4-1, 44-1, 12-1, 52-1, 20-1, 60-1, 28-1,
    35-1, 3-1, 43-1, 11-1, 51-1, 19-1, 59-1, 27-1,
    34-1, 2-1, 42-1, 10-1, 50-1, 18-1, 58-1, 26-1,
    33-1, 1-1, 41-1,  9-1, 49-1, 17-1, 57-1, 25-1 
    };

    const unsigned char E[] = {
    32-1,  1-1,  2-1,  3-1,  4-1,  5-1,
     4-1,  5-1,  6-1,  7-1,  8-1,  9-1,
     8-1,  9-1, 10-1, 11-1, 12-1, 13-1,
    12-1, 13-1, 14-1, 15-1, 16-1, 17-1,
    16-1, 17-1, 18-1, 19-1, 20-1, 21-1,
    20-1, 21-1, 22-1, 23-1, 24-1, 25-1,
    24-1, 25-1, 26-1, 27-1, 28-1, 29-1,
    28-1, 29-1, 30-1, 31-1, 32-1,  1-1 };

    const unsigned char P[] = {
        16-1,  7-1, 20-1, 21-1,
        29-1, 12-1, 28-1, 17-1,
         1-1, 15-1, 23-1, 26-1,
         5-1, 18-1, 31-1, 10-1,
         2-1,  8-1, 24-1, 14-1,
        32-1, 27-1,  3-1,  9-1,
        19-1, 13-1, 30-1,  6-1,
        22-1, 11-1,  4-1, 25-1 
    };

    const unsigned char S[] = {
    //S1
    14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7,
    0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,
    4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0,
    15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13,

    //S2
    15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10,
    3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,
    0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15,
    13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9,

    //S3
    10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8,
    13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,
    13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7,
    1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12,

    //S4
    7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15,
    13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,
    10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4,
    3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14,

    //S5
    2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9,
    14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,
    4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14,
    11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3,

    //S6
    12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11,
    10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,
    9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6,
    4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13,

    //S7
    4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1,
    13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,
    1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2,
    6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12,

    //S8
    13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7,
    1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,
    7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8,
    2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11};

    Byte8_Bit64(FRK, sour);

    for (i=0; i<64; i++)
      LR[i] = FRK[IP[i]];

    if(flag)  subkey += 720;

    for (m=0; m<16; m++) 
    {
        if(m%2)
        {
            R0 = LR;
            L0 = LR+32; 
        }
        else
        {
            L0 = LR;
            R0 = LR+32;
        }
        for (i=0; i<48; i++)
            FRK[i] = R0[E[i]];

        for( i=0;i<48;i++)
            FRK[i] ^= *subkey++;
        // 8 6bit data 
        if(flag) subkey-=96; // point to next subkey 

        for (i=0; i<8; i++) 
        {
            PS1 = FRK[i*6]*2 + FRK[i*6+5];
            PS2 = 0;
            for (j=1; j<5; j++) 
            PS2 += FRK[i*6+j] * ( 1<<(4-j) );
            Q[i] = S[(int)64*i + (int)16*PS1 + PS2];
        }

        T = FRK+32;
        for (i=0; i<8; i++) 
        {
            for (j=0; j<4; j++) 
            {
                tmp = Q[i];
                T[i*4+3-j] = tmp>>j & 0x01;
            }
        }
        W = FRK;
        for (i=0; i<32; i++) *W++ = T[ P[i] ];
        W = FRK;
        for (i=0; i<32; i++) *L0++ ^= *W++;
    }
    L0 = R0+32;
    for(i=0;i<32;i++)
    {
        j=*L0;
        *L0++=*R0;
        *R0++=j;
    }

    for (i=0; i<64; i++) 
        FRK[i] = LR[ IP_1[i] ];

    for (i=0; i<8; i++) 
    {
      for (j=0, dest[i]=0; j<8; j++)
          dest[i] += FRK[i*8+j]* ( 1<<(7-j) );
    }
}

void DESencrypt(unsigned char *subkey,unsigned char *dest,unsigned char *sour)
{
     DEScrypt(subkey,dest,sour,0);
}
 
void DESdecrypt(unsigned char *subkey,unsigned char *dest,unsigned char *sour)
{
     DEScrypt(subkey,dest,sour,1);
}

void DESsubkey(unsigned char *subkey,unsigned char *key)
{
    register unsigned char i, j;

    unsigned char arKEY[64],arC0[30], arD0[30];
    const unsigned char arPC1[] = {
        57, 49, 41, 33, 25, 17,  9,  1,
        58, 50, 42, 34, 26, 18, 10,  2,
        59, 51, 43, 35, 27, 19, 11,  3,
        60, 52, 44, 36, 63, 55, 47, 39,
        31, 23, 15,  7, 62, 54, 46, 38,
        30, 22, 14,  6, 61, 53, 45, 37,
        29, 21, 13,  5, 28, 20, 12,  4
    };
 
    const unsigned char arPC2[] = {
         14, 17, 11, 24,  1,  5,
          3, 28, 15,  6, 21, 10,
         23, 19, 12,  4, 26,  8,
         16,  7, 27, 20, 13,  2,
         41, 52, 31, 37, 47, 55,
         30, 40, 51, 45, 33, 48,
         44, 49, 39, 56, 34, 53,
         46, 42, 50, 36, 29, 32     
    };

    unsigned char arLS[] = {1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};
    unsigned char  *KEY;
    unsigned char  *C0;
    unsigned char  *D0;
    unsigned char  *PC1;
    unsigned char  *PC2;
    unsigned char  *LS;
 
    KEY = (unsigned char *)arKEY;
    C0  = (unsigned char *)arC0;
    D0  = (unsigned char *)arD0;
    PC1 = (unsigned char *)arPC1;
    PC2 = (unsigned char *)arPC2;
    LS  = (unsigned char *)arLS;
 
    Byte8_Bit64(KEY, key);
    for(i=0; i<28; i++) C0[i] = KEY[PC1[i]-1];
    for(i=0; i<28; i++) D0[i] = KEY[PC1[i+28]-1];

    for (i=0; i<16; i++) 
    {
        C0[28] = C0[0];  C0[29] = C0[1];
        D0[28] = D0[0];  D0[29] = D0[1];
        for (j=0; j<28; j++) 
        {
            C0[j] = C0[j+LS[i]];
            D0[j] = D0[j+LS[i]];
        }
        for (j=0; j<56; j++)
        {
            if (j<28 )
            {
                KEY[j] = C0[j];
            }
            else
            {
                KEY[j] = D0[j-28];
            }
        }
        for ( j=0; j<48; j++)
            subkey[i*48+j] = KEY[PC2[j]-1];
    }
}

unsigned long Single_DES(char DESType,unsigned char *SingleDESKey,unsigned int SourDataLen,unsigned char *SourData,unsigned char *DestData)
{
    unsigned char SubKey[801];
    unsigned char Cbuf[16+1],Ctemp[16+1];
    unsigned int  iMidLen,i;
    memset(SubKey,0,800);
    memset(Cbuf,0,16);
    memset(Ctemp,0,16);

    DESsubkey(SubKey,SingleDESKey);

    iMidLen = SourDataLen;
    if ((SourDataLen%8)!=0)
    {  
        SourData[SourDataLen] = (unsigned char)0x80;
        iMidLen++;
        for (i=0; i<(8 - SourDataLen%8 - 1);i++)
        {
            SourData[SourDataLen+i+1] = (unsigned char)0x00;
            iMidLen++;
        }
    }

    for(i=0;i<iMidLen/8;i++)
    {
        memcpy(Cbuf,SourData+i*8,8);
        if (DESType == 0x01)
        {
            DESencrypt(SubKey,Ctemp,Cbuf); 
        }
        else
        {
            DESdecrypt(SubKey,Ctemp,Cbuf); 
        }
        memcpy(DestData+i*8,Ctemp,8);
    }
    return iMidLen;
}

unsigned long Triple_DES(char DESType,unsigned char *TripleDESKey,unsigned int SourDataLen,unsigned char *SourData,unsigned char *DestData)
{
    unsigned char SubKeyLeft[800+1],SubKeyRight[800+1];
    unsigned char Cbuf[16+1],Ctemp[16+1];
    unsigned int  iMidLen,i;

    memset(SubKeyLeft,0,800);
    memset(SubKeyRight,0,800);
    memset(Cbuf,0,16);
    memset(Ctemp,0,16);

    DESsubkey(SubKeyLeft,TripleDESKey); 
    DESsubkey(SubKeyRight,TripleDESKey+8);

    iMidLen = SourDataLen;
    if ((SourDataLen%8)!=0)
    {  
        SourData[SourDataLen] = (unsigned char)0x80;
        iMidLen++;
        for (i=0; i<(8 - SourDataLen%8 - 1);i++)
        {
            SourData[SourDataLen+i+1] = (unsigned char)0x00;
            iMidLen++;
        }
    }

    for(i=0;i<iMidLen/8;i++)
    {
        memcpy(Cbuf,SourData+i*8,8);
        if (DESType == 0x01)
        {
            DESencrypt(SubKeyLeft,Ctemp,Cbuf); 
            DESdecrypt(SubKeyRight,Cbuf,Ctemp);
            DESencrypt(SubKeyLeft,Ctemp,Cbuf);
        }
        else
        {
            DESdecrypt(SubKeyLeft,Ctemp,Cbuf);
            DESencrypt(SubKeyRight,Cbuf,Ctemp);
            DESdecrypt(SubKeyLeft,Ctemp,Cbuf);
        }
        memcpy(DestData+i*8,Ctemp,8);
    }
    return iMidLen;
}
//////////////////////////////////////////////////////////////////////////
#if 0   // 表在flash，节省ram
static const unsigned long s_au32Crc32ValTbl[] = 
{ 
    0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
    0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988, 0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
    0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
    0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
    0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172, 0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
    0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
    0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
    0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924, 0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
    0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
    0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
    0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e, 0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
    0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
    0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
    0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0, 0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
    0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
    0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
    0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a, 0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
    0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
    0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
    0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc, 0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
    0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
    0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
    0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236, 0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
    0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
    0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
    0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38, 0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
    0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
    0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
    0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2, 0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
    0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
    0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
    0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94, 0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
}; 
void Crc32TableGen (void )
{
}
#else   // 表在ram，节省flash
static unsigned long s_au32Crc32ValTbl[256];
void Crc32TableGen( void )
{
    int i, j;
    unsigned long c, poly;          /* terms of polynomial defining this crc (except x^32): */
    static const unsigned char p[] = {0,1,2,4,5,7,8,10,11,12,16,22,23,26};            /* make exclusive-or pattern from polynomial (0xedb88320L) */
    poly = 0L;
    for(i = 0; i < sizeof(p)/sizeof(unsigned char); i++)
    {
        poly |= 1L << (31 - p[i]);
    }
    for(i = 0; i < 256; i++)
    {
        c = (unsigned long)i;
        for(j = 0; j < 8; j++)
        {
            c = ( c & 1 ) ? poly ^ ( c >> 1 ) : ( c >> 1 );
        }
        s_au32Crc32ValTbl[i] = c;
    }

    return;
}
#endif

// 分段计算CRC32，第一段ui32Crc32Ori应为0xffffffff，最后一段返回结果应取反(^0xffffffff)
unsigned long Crc32( unsigned long ui32Crc32Ori, const unsigned char * paui8Src, unsigned long ui32Len )
{ 
    while(0 != (ui32Len--))
    {
        ui32Crc32Ori = (ui32Crc32Ori >> 8) ^ s_au32Crc32ValTbl[(ui32Crc32Ori & 0xFF) ^ *paui8Src++];
    }

    return ui32Crc32Ori;
}

#define IMG_BDT_ADDR    0x20
#define IMG_CRC_ADDR    0x24
#define IMG_LEN_ADDR    0x28

int main(int argc, char* argv[])
{
    FILE *srcFile;
    FILE *desFile;
    int   iFileLen;
    unsigned long u32Crc32;
    unsigned long u32BoardType;
    unsigned char au8Buf[128*1024];

    if( argc != 3 )
    {
        printf("Parameter error !!!\n");
        return -1;
    }

    Crc32TableGen();

    // 打开并读取源文件
    srcFile = fopen( argv[1], "rb" );
    if( srcFile == NULL )
    {
        printf("Src File Open Fail !!!\n");
        return -2;
	}
    memset( au8Buf, 0xff,sizeof(au8Buf) );
    iFileLen = fread( au8Buf, 1, sizeof(au8Buf), srcFile );
    if( iFileLen == sizeof(au8Buf) )
    {
        printf("Src File is too large !!!\n");
        fclose( srcFile );
        return -3;
    }
    // 2k对齐
    iFileLen = (iFileLen+2047)/2048*2048;

    // 填充板子类型
    u32BoardType = *(unsigned long *)(au8Buf+IMG_BDT_ADDR);
    printf("\n\nu32BoardType : %d\n", u32BoardType );

    // 计算CRC32，CRC32和文件长度放在IMG_CRC_ADDR
    // 先计算IMG_CRC_ADDR之前的
    u32Crc32 = Crc32( 0xffffffff, au8Buf,                IMG_CRC_ADDR              );
    // 然后计算长度之后的
    u32Crc32 = Crc32( u32Crc32,   au8Buf+IMG_LEN_ADDR+4, iFileLen-(IMG_LEN_ADDR+4) );
    u32Crc32 ^= 0xffffffff;

    printf("iFileLen     : %.8x\n", iFileLen );
    printf("u32Crc32     : %.8x\n", u32Crc32 );
    // 填充CRC32和长度
    memcpy( au8Buf+IMG_CRC_ADDR, &u32Crc32,     4 );
    memcpy( au8Buf+IMG_LEN_ADDR, &iFileLen,     4 );
    // 加密
    Single_DES( 1, (unsigned char*)"xy3dg12xy3dg12xy", iFileLen, au8Buf, au8Buf );

    // 打开目标文件
    desFile = fopen( argv[2], "wb" );
    if( desFile == NULL )
    {
        printf("Des File Open Fail !!!\n");
        fclose( srcFile );
        return -4;
	}
    fwrite( au8Buf, 1, iFileLen, desFile );

    // 关闭文件
    fclose( srcFile );
    fclose( desFile );

    printf("%s Single DES Done !!!\n", argv[1]);

    // 将加密的文件解密
    // 打开并读取源文件
    srcFile = fopen( argv[2], "rb" );
    if( srcFile == NULL )
    {
        printf("Src File Open Fail !!!\n");
        return -2;
	}
    memset( au8Buf, 0xff,sizeof(au8Buf) );
    iFileLen = fread( au8Buf, 1, sizeof(au8Buf), srcFile );
    if( iFileLen == sizeof(au8Buf) )
    {
        printf("Src File is too large !!!\n");
        fclose( srcFile );
        return -3;
    }

    // 解密，为源文件添加CRC和长度，方便生产
    Single_DES( 0, (unsigned char*)"xy3dg12xy3dg12xy", iFileLen, au8Buf, au8Buf );

    // 打开目标文件
    desFile = fopen( argv[1], "wb" );
    if( desFile == NULL )
    {
        printf("Des File Open Fail !!!\n");
        fclose( srcFile );
        return -4;
	}
    fwrite( au8Buf, 1, iFileLen, desFile );

    // 关闭文件
    fclose( srcFile );
    fclose( desFile );

    printf("%s Single DeDES Done !!!\n\n", argv[1]);

	return 0;
}
