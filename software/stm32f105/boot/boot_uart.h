
#ifndef UART_H
#define UART_H

//////////////////////////////////////////////////////////////////////////
int  UartOpen( uint32 u32Baudrate );
int  UartWrite( void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut );
int  UartRead ( void *pvBuf, uint32 u32BufLen, uint32 u32TimeOut );

#endif  // #ifndef UART_H
