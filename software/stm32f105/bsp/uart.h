
#ifndef UART_H
#define UART_H

//////////////////////////////////////////////////////////////////////////
int  UartOpen( uint32 u32UartNum, uint32 u32Baudrate, void (*pfnCallback)( uint32 u32UartNum ) );
int  UartClose( uint32 u32UartNum );
int  UartWrite( uint32 u32UartNum, void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut );
int  UartRead ( uint32 u32UartNum, void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut );
int  UartReadWait( uint32 u32UartNum, void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut );
void USARTx_ISR( uint32 u32UartNum );

#endif  // #ifndef UART_H
