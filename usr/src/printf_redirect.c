#include <stdio.h>
#include <stdint.h>
#include "usart.h"
 
#pragma import(__use_no_semihosting)   

#ifndef PRINTF_REDIRECT_ENABLE
#define PRINTF_REDIRECT_ENABLE 0
#endif

#ifndef PRINTF_REDIRECT_UART
#define PRINTF_REDIRECT_UART huart3
#endif

 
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
#if PRINTF_REDIRECT_ENABLE
    HAL_UART_Transmit(&PRINTF_REDIRECT_UART, (uint8_t *)&ch, 1, 0xFFFF);
#else
    (void)f;
#endif
    // if (ch == '\n') {
    //     ch = '\r';
    //     HAL_UART_Transmit(&PRINTF_REDIRECT_UART, (uint8_t *)&ch, 1, 0xFFFF);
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
