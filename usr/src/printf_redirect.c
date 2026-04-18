#include <stdio.h>
#include <stdint.h>
#include "usart.h"
 
#pragma import(__use_no_semihosting)   
#define UART_HANDLE &huart3

 
int _ttywrch(int ch)   
{
    ch = ch;
    return ch;
}
             
struct __FILE
{
    int handle;
    /* Whatever you require here. If the only file you are using is */
    /* standard output using printf() for debugging, no file handling */
    /* is required. */
};
 
FILE __stdout;
void _sys_exit(int x)
{
    x = x;
}
 
int fputc(int ch, FILE *f)
{     
    HAL_UART_Transmit(UART_HANDLE, (uint8_t *)&ch, 1, 0xFFFF);
    // if (ch == '\n') {
    //     ch = '\r';
    //     HAL_UART_Transmit(UART_HANDLE, (uint8_t *)&ch, 1, 0xFFFF);
    // }

    return ch;
}
   
#if 0
int fgetc(FILE *f) 
{
    int ch;
    while (usart_flag_get(USART0, USART_FLAG_RBNE) == RESET);
    ch = usart_data_receive(USART0);
     
    return ch;
}
#endif
