
#include "include/wttc_types.h"
#include "stm32f10x.h"
#include "ucos_ii.h"

//////////////////////////////////////////////////////////////////////////
static bool abUartTxBusy[5];

static void (*s_apfnRxCallBack[5])( uint32 u32UartNum );

//////////////////////////////////////////////////////////////////////////
#define TXQ_SIZE    512
#define RXQ_SIZE    512
typedef struct
{
    volatile int rx_head;
    volatile int rx_tail;
    volatile int rx_drop;
    volatile int tx_head;
    volatile int tx_tail;
    unsigned char rxq[RXQ_SIZE];
    unsigned char txq[TXQ_SIZE];
} UART_BUF;

UART_BUF uart_buffer[5];

/*========= Rx queue management ========*/

#define DATA_IN_RXQ(i)  ( ( RXQ_SIZE + uart_buffer[i].rx_tail - \
                                uart_buffer[i].rx_head ) % RXQ_SIZE )


static int rxq_copy_out(int u_num, unsigned char *buf, int len )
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

static int rxq_copy_in( int u_num, unsigned char *buf, int len )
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

/*========= Tx queue management ========*/

#define DATA_IN_TXQ(i)  ( ( TXQ_SIZE + uart_buffer[i].tx_tail - \
                            uart_buffer[i].tx_head ) % TXQ_SIZE )

static int txq_copy_out( int u_num, unsigned char *buf, int len )
{
    int semi_cnt, i;
    unsigned char *p;

    i = DATA_IN_TXQ(u_num);
    if( len > i )               /* calc actual nr of bytes to read */
        len = i;

    if( uart_buffer[u_num].tx_head + len < TXQ_SIZE )
        semi_cnt = len;                 /* enough bytes to be read */
    else
        semi_cnt = TXQ_SIZE - uart_buffer[u_num].tx_head;   /* circle buffer, round to the beginning */

    for( i=0,p = uart_buffer[u_num].txq + uart_buffer[u_num].tx_head;i<semi_cnt;i++ )   /* read out the first half */
        buf[i] = *p++;

    for( p = uart_buffer[u_num].txq;i<len;i++ )         /* if more data needed, read from beginning */
        buf[i] = *p++;

    uart_buffer[u_num].tx_head = ( uart_buffer[u_num].tx_head + len ) % TXQ_SIZE;   /* modify the head pointer */

    return len;
}

static int txq_copy_in( int u_num, unsigned char *buf, int len )
{
    int semi_cnt, i;
    unsigned char *p;

    i = DATA_IN_TXQ(u_num);
    if( i + len >= TXQ_SIZE )   /* calc nr of byte space to be used */
        len = TXQ_SIZE - i - 1;

    if( uart_buffer[u_num].tx_tail + len <= TXQ_SIZE )
        semi_cnt = len;         /* enough space */
    else
        semi_cnt = TXQ_SIZE - uart_buffer[u_num].tx_tail;   /* circle buffer, round to the beginning */

    for( i=0,p = uart_buffer[u_num].txq + uart_buffer[u_num].tx_tail;i<semi_cnt;i++ )   /* copy the first half */
        *p++ = buf[i];

    for( p = uart_buffer[u_num].txq;i<len;i++ )         /* if more data, copy to the beginning */
        *p++ = buf[i];

    uart_buffer[u_num].tx_tail = ( uart_buffer[u_num].tx_tail + len ) % TXQ_SIZE;   /* modify the tail pointer */

    return len;
}

//////////////////////////////////////////////////////////////////////////
void USARTx_ISR( uint32 u32UartNum )
{
    int  i, iCopyLen;
    uint32 u32UartBufNum = u32UartNum - 1;
    unsigned char b[32];
    USART_TypeDef *pstUSARTx;

    switch( u32UartNum )
    {
    case 1:
        pstUSARTx = USART1;
        break;

    case 2:
        pstUSARTx = USART2;
        break;

    case 3:
        pstUSARTx = USART3;
        break;

    case 4:
        pstUSARTx = UART4;
        break;

    case 5:
        pstUSARTx = UART5;
        break;

    default:
        return;
        break;
    }

    if( USART_GetITStatus( pstUSARTx, USART_IT_RXNE ) == SET )
    {
        while(1)
        {
            i = 0;
            while( USART_GetFlagStatus( pstUSARTx, USART_FLAG_RXNE ) == SET )
            {
                b[i++] = USART_ReceiveData( pstUSARTx );
            }

            if( i == 0 )
                break;

            iCopyLen = rxq_copy_in( u32UartBufNum, b, i );
            uart_buffer[u32UartBufNum].rx_drop += i - iCopyLen;
        }

        if( s_apfnRxCallBack[u32UartBufNum] != NULL )
        {
            (*s_apfnRxCallBack[u32UartBufNum])( u32UartNum );
        }
    }
    if( USART_GetITStatus( pstUSARTx, USART_IT_ORE_RX ) == SET )
    {
        USART_ReceiveData( pstUSARTx );
    }

    if( USART_GetITStatus( pstUSARTx, USART_IT_TXE ) == SET )
    {
        iCopyLen = txq_copy_out( u32UartBufNum, b, 1 );
        if( iCopyLen != 0 )
        {
            USART_SendData( pstUSARTx, b[0] );
        }
        else
        {
            abUartTxBusy[u32UartBufNum] = FALSE;
            USART_ITConfig(pstUSARTx, USART_IT_TXE, DISABLE);
        }
    }
}

//////////////////////////////////////////////////////////////////////////
int  UartOpen( uint32 u32UartNum, uint32 u32Baudrate, void (*pfnCallback)( uint32 u32UartNum ) )
{
    uint8 au8Buf[16];
    uint32 u32UartBufNum = u32UartNum-1;

    GPIO_TypeDef  *pstGPIOx_TX;
    GPIO_TypeDef  *pstGPIOx_RX;
    USART_TypeDef *pstUSARTx;

    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef  GPIO_InitStructure_TX;
    GPIO_InitTypeDef  GPIO_InitStructure_RX;
    NVIC_InitTypeDef  NVIC_InitStructure;

    s_apfnRxCallBack[u32UartBufNum] = pfnCallback;
    abUartTxBusy    [u32UartBufNum] = FALSE;
    while( rxq_copy_out( u32UartBufNum, au8Buf, sizeof(au8Buf) ) );
    while( txq_copy_out( u32UartBufNum, au8Buf, sizeof(au8Buf) ) );

    // 配置GPIO
    GPIO_InitStructure_TX.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure_TX.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure_RX.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure_RX.GPIO_Mode  = GPIO_Mode_IPU;
    // 配置UART
    USART_InitStructure.USART_BaudRate            = u32Baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No ;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    // 配置中断
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;  
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  

    // 配置不同UART
    switch( u32UartNum )
    {
    case 1:
        pstGPIOx_TX                      = GPIOA;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_9;
        pstGPIOx_RX                      = GPIOA;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_10;
        pstUSARTx = USART1;
        NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;  
        RCC_APB2PeriphClockCmd( RCC_APB2Periph_USART1, ENABLE );
        break;

    case 2:
        pstGPIOx_TX                      = GPIOA;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_2;
        pstGPIOx_RX                      = GPIOA;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_3;
        pstUSARTx = USART2;
        NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_USART2, ENABLE );
        break;

    case 3:
        pstGPIOx_TX                      = GPIOB;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_10;
        pstGPIOx_RX                      = GPIOB;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_11;
        pstUSARTx = USART3;
        NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_USART3, ENABLE );
        break;

    case 4:
        pstGPIOx_TX                      = GPIOC;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_10;
        pstGPIOx_RX                      = GPIOC;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_11;
        pstUSARTx = UART4;
        NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_UART4, ENABLE );
        break;

    case 5:
        pstGPIOx_TX                      = GPIOC;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_12;
        pstGPIOx_RX                      = GPIOD;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_2;
        pstUSARTx = UART5;
        NVIC_InitStructure.NVIC_IRQChannel = UART5_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_UART5, ENABLE );
        break;

    default:
        return -1;
        break;
    }

    // 初始化GPIO
    GPIO_Init( pstGPIOx_TX, &GPIO_InitStructure_TX);
    GPIO_Init( pstGPIOx_RX, &GPIO_InitStructure_RX);
    // 初始化UART
    USART_Init( pstUSARTx, &USART_InitStructure );
    // 初始化NVIC
    NVIC_Init(&NVIC_InitStructure);  
    // 允许接收中断
    USART_ITConfig(pstUSARTx, USART_IT_RXNE, ENABLE);
    /* Enable USART */
    USART_Cmd( pstUSARTx, ENABLE );

    return 0;
}

int  UartClose( uint32 u32UartNum )
{
    uint8 au8Buf[16];
    uint32 u32UartBufNum = u32UartNum-1;

    USART_TypeDef *pstUSARTx;
    GPIO_TypeDef  *pstGPIOx_TX;
    GPIO_TypeDef  *pstGPIOx_RX;

    GPIO_InitTypeDef  GPIO_InitStructure_TX;
    GPIO_InitTypeDef  GPIO_InitStructure_RX;
    NVIC_InitTypeDef  NVIC_InitStructure;

    // 配置GPIO
    GPIO_InitStructure_TX.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure_TX.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure_RX.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure_RX.GPIO_Mode  = GPIO_Mode_IPU;
    // 配置中断
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;  
    NVIC_InitStructure.NVIC_IRQChannelCmd = DISABLE;  

    // 配置不同UART
    switch( u32UartNum )
    {
    case 1:
        pstGPIOx_TX                      = GPIOA;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_9;
        pstGPIOx_RX                      = GPIOA;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_10;
        pstUSARTx = USART1;
        NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;  
        RCC_APB2PeriphClockCmd( RCC_APB2Periph_USART1, DISABLE );
        break;

    case 2:
        pstGPIOx_TX                      = GPIOA;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_2;
        pstGPIOx_RX                      = GPIOA;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_3;
        pstUSARTx = USART2;
        NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_USART2, DISABLE );
        break;

    case 3:
        pstGPIOx_TX                      = GPIOB;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_10;
        pstGPIOx_RX                      = GPIOB;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_11;
        pstUSARTx = USART3;
        NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_USART3, DISABLE );
        break;

    case 4:
        pstGPIOx_TX                      = GPIOC;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_10;
        pstGPIOx_RX                      = GPIOC;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_11;
        pstUSARTx = UART4;
        NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_UART4, DISABLE );
        break;

    case 5:
        pstGPIOx_TX                      = GPIOC;
        GPIO_InitStructure_TX.GPIO_Pin   = GPIO_Pin_12;
        pstGPIOx_RX                      = GPIOD;
        GPIO_InitStructure_RX.GPIO_Pin   = GPIO_Pin_2;
        pstUSARTx = UART5;
        NVIC_InitStructure.NVIC_IRQChannel = UART5_IRQn;  
        RCC_APB1PeriphClockCmd( RCC_APB1Periph_UART5, DISABLE );
        break;

    default:
        return -1;
        break;
    }

    // 初始化GPIO
    GPIO_Init( pstGPIOx_TX, &GPIO_InitStructure_TX);
    GPIO_Init( pstGPIOx_RX, &GPIO_InitStructure_RX);
    // 初始化NVIC
    NVIC_Init(&NVIC_InitStructure);  
    // 允许接收中断
    USART_ITConfig(pstUSARTx, USART_IT_RXNE, DISABLE);
    /* DISABLE USART */
    USART_Cmd( pstUSARTx, DISABLE );

    s_apfnRxCallBack[u32UartBufNum] = NULL;
    abUartTxBusy    [u32UartBufNum] = FALSE;
    while( rxq_copy_out( u32UartBufNum, au8Buf, sizeof(au8Buf) ) );
    while( txq_copy_out( u32UartBufNum, au8Buf, sizeof(au8Buf) ) );

    return 0;
}

int  UartWrite( uint32 u32UartNum, void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut )
{
    int   iCopyLen;
    uint32 u32UartBufNum = u32UartNum - 1;
    USART_TypeDef *pstUSARTx;
    OS_CPU_SR  cpu_sr;

    switch( u32UartNum )
    {
    case 1:
        pstUSARTx = USART1;
        break;

    case 2:
        pstUSARTx = USART2;
        break;

    case 3:
        pstUSARTx = USART3;
        break;

    case 4:
        pstUSARTx = UART4;
        break;

    case 5:
        pstUSARTx = UART5;
        break;

    default:
        return -1;
        break;
    }

	iCopyLen = txq_copy_in( u32UartBufNum, pvBuf, u32BufLen );

    OS_ENTER_CRITICAL();
    if( FALSE == abUartTxBusy[u32UartBufNum] )
    {
        USART_ITConfig(pstUSARTx, USART_IT_TXE, ENABLE);
        abUartTxBusy[u32UartBufNum] = TRUE;
    }
    OS_EXIT_CRITICAL();

    return iCopyLen;
}

int  UartRead ( uint32 u32UartNum, void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut )
{
    return rxq_copy_out( u32UartNum-1, pvBuf, u32BufLen );
}

int  UartReadWait( uint32 u32UartNum, void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut )
{
    int iRdLen;
    uint8 *pu8Buf = pvBuf;

    while( u32BufLen != 0 )
    {
        iRdLen = rxq_copy_out( u32UartNum-1, pu8Buf, u32BufLen );
        pu8Buf    += iRdLen;
        u32BufLen -= iRdLen;
    }

    return 0;
}
