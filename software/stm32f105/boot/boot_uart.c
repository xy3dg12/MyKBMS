
#include "include/wttc_types.h"
#include "stm32f10x.h"

//////////////////////////////////////////////////////////////////////////
#define RXQ_SIZE        (1*1024)
typedef struct
{
    volatile int rx_head;
    volatile int rx_tail;
    volatile int rx_drop;
    unsigned char rxq[RXQ_SIZE];
} UART_BUF;


static UART_BUF uart_buffer[1];

#define DATA_IN_RXQ(i)  ( ( RXQ_SIZE + uart_buffer[i].rx_tail - \
                                uart_buffer[i].rx_head ) % RXQ_SIZE )

static int rxq_copy_out(int u_num, char *buf, int len )
{
    int semi_cnt, i;
    unsigned char *p;

    i = DATA_IN_RXQ(u_num);
    if( len > i )               /* calc actual nr of bytes to read */
        len = i;

    if( uart_buffer[u_num].rx_head + len < RXQ_SIZE )
        semi_cnt = len;                 /* enough bytes to be read */
    else
        semi_cnt = RXQ_SIZE - uart_buffer[u_num].rx_head;   /* circle buffer, round to the beginning */

    for( i=0,p = uart_buffer[u_num].rxq + uart_buffer[u_num].rx_head;i<semi_cnt;i++ )   /* read out the first half */
        buf[i] = *p++;

    for( p = uart_buffer[u_num].rxq;i<len;i++ )         /* if more data needed, read from beginning */
        buf[i] = *p++;

    uart_buffer[u_num].rx_head = ( uart_buffer[u_num].rx_head + len ) % RXQ_SIZE;   /* modify the head pointer */

    return len;
}

static int rxq_copy_in( int u_num, char *buf, int len )
{
    int semi_cnt, i;
    unsigned char *p;

    i = DATA_IN_RXQ(u_num);
    if( i + len >= RXQ_SIZE )   /* calc nr of byte space to be used */
        len = RXQ_SIZE - i - 1;

    if( uart_buffer[u_num].rx_tail + len <= RXQ_SIZE )
        semi_cnt = len;         /* enough space */
    else
        semi_cnt = RXQ_SIZE - uart_buffer[u_num].rx_tail;   /* circle buffer, round to the beginning */

    for( i=0,p = uart_buffer[u_num].rxq + uart_buffer[u_num].rx_tail;i<semi_cnt;i++ )   /* copy the first half */
        *p++ = buf[i];

    for( p = uart_buffer[u_num].rxq;i<len;i++ )         /* if more data, copy to the beginning */
        *p++ = buf[i];

    uart_buffer[u_num].rx_tail = ( uart_buffer[u_num].rx_tail + len ) % RXQ_SIZE;   /* modify the tail pointer */

    return len;
}

//////////////////////////////////////////////////////////////////////////
void USART3_ISR( void )
{
    int  i, len;
    char b[32];

    while(1)
    {
        i = 0;
        while( USART_GetFlagStatus( USART3, USART_FLAG_RXNE ) == SET )
        {
            b[i++] = USART_ReceiveData( USART3 );
        }

        if( i == 0 )
            break;

        len = rxq_copy_in(0, b, i );
        uart_buffer[0].rx_drop += i - len;
    }
}

//////////////////////////////////////////////////////////////////////////
int  UartOpen( uint32 u32Baudrate )
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;  

    // enable usart clk
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd( RCC_APB1Periph_USART3, ENABLE );

    /* Configure USART Tx and Rx as alternate function push-pull */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init( GPIOB, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init( GPIOB, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = u32Baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No ;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init( USART3, &USART_InitStructure );

    // 打开UART3接收中断
    NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;  
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;  
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  
    NVIC_Init(&NVIC_InitStructure);  

    // 允许uart3接收中断
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);

    /* Enable USART */
    USART_Cmd( USART3, ENABLE );

    return 0;
}

int  UartWrite( void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut )
{
    int i;
    uint8 *pu8Buf = pvBuf;

    for( i=0; i<u32BufLen; i++ )
    {
        while( 1 )
        {
            if( USART_GetFlagStatus( USART3, USART_FLAG_TXE ) == SET )
            {
                break;
            }
        }

        USART_SendData( USART3, *pu8Buf );
        pu8Buf++;
    }
    return 0;
}

int  UartRead ( void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut )
{
    int i;
    uint8 *pu8Buf = pvBuf;

    for( i=0; i<u32BufLen; i++ )
    {
        while( 1 )
        {
            if( DATA_IN_RXQ(0) )
            {
                break;
            }
        }

        rxq_copy_out( 0, (char *)pu8Buf, 1 );
        pu8Buf++;
    }
    
    return i;
}
