/*
 * uart.h
 *
 * Created: 15-01-2018 09:45:07
 *  Author: ltpe
 *
 * Driver for both UARTs on the ATmega328PB:
 *   UART0 (PD0 = RXD0, PD1 = TXD0) -> PC via the mEDBG virtual COM port
 *   UART1 (PB4 = RXD1, PB3 = TXD1) -> PC via the CP2102 USB-to-serial module
 */


#ifndef UART_H_
#define UART_H_

#include <stdio.h>
#include <stdint.h>
#include "ProjectDefines.h"  // F_CPU and Function_Pointer_With_One_CharPointer_Parameter
#define BAUD 9600UL

// Size of each UART receive buffer. Must be a power of 2 (2, 4, 8, ..., 128),
// because the index wraps around using "& (size - 1)".
#define UART_RX_BUFFER_SIZE 64

#define UART_NORMAL_MODE
#ifdef UART_NORMAL_MODE
#define MyUBRR (unsigned int)(F_CPU/(16*BAUD) -1)   // normal mode
#else
#define MyUBRR (unsigned int)(F_CPU/(8*BAUD) -1)   // *2 mode
#endif

// ---------- UART0 ----------
extern void Uart0_Init(void);               // 9600 baud, 8N1. printf() writes to UART0.
extern void Enable_UART_Receive_Interrupt(void);
extern void Disable_UART_Receive_Interupt(void);
extern void Uart0_PutChar(char ch);

// Fetches the next received (and converted) character from the UART0 receive buffer.
// Returns 1 if there was a character (stored in *ch), otherwise 0.
extern uint8_t Uart0_GetReceivedChar(char *ch);

// Used by printf()/scanf() (stdout/stdin = UART0)
extern int uart_getch(FILE* stream);
extern int uart_putch(char ch, FILE* stream);

// Registers a function that the UART0 receive interrupt calls with each received character
// before the character is put in the receive buffer. The function may change the character.
extern void SetupUARTFunctionCallbackPointer(Function_Pointer_With_One_CharPointer_Parameter
                                             Function_To_Callback);

// ---------- UART1 ----------
extern void Uart1_Init(void);               // 9600 baud, 8N1
extern void Enable_UART1_Receive_Interrupt(void);
extern void Disable_UART1_Receive_Interrupt(void);
extern void Uart1_PutChar(char ch);
extern void Uart1_PutString(const char *str);

// Fetches the next received (and converted) character from the UART1 receive buffer.
// Returns 1 if there was a character (stored in *ch), otherwise 0.
extern uint8_t Uart1_GetReceivedChar(char *ch);

// Same as SetupUARTFunctionCallbackPointer(), but for the UART1 receive interrupt.
extern void SetupUART1FunctionCallbackPointer(Function_Pointer_With_One_CharPointer_Parameter
                                              Function_To_Callback);

#endif /* UART_H_ */
