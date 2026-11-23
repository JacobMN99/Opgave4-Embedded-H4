/*
 * uart.c
 *
 * Created: 15-01-2018 09:44:48
 *  Author: ltpe
 */


#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "ProjectDefines.h"
#include "uart/uart.h"

// Ring buffer for characters received on one UART.
// The interrupt writes at Head, the main loop reads at Tail. The indexes are 8 bit,
// so they are read/written in one instruction and can be shared safely between the ISR and main.
typedef struct
{
	volatile char    Data[UART_RX_BUFFER_SIZE];
	volatile uint8_t Head;
	volatile uint8_t Tail;
} RxRingBuffer_t;

static RxRingBuffer_t Uart0_RxBuffer;
static RxRingBuffer_t Uart1_RxBuffer;

// Functions that the receive interrupts call with each received character (NULL = none)
static Function_Pointer_With_One_CharPointer_Parameter Uart0_Callback_Function_Pointer = NULL;
static Function_Pointer_With_One_CharPointer_Parameter Uart1_Callback_Function_Pointer = NULL;

// Called from a receive interrupt: puts the character in the ring buffer.
// If the buffer is full, the character is discarded.
static void RxBuffer_Put(RxRingBuffer_t *Buffer, char ch)
{
	uint8_t NextHead = (Buffer->Head + 1) & (UART_RX_BUFFER_SIZE - 1);
	if (NextHead != Buffer->Tail)
	{
		Buffer->Data[Buffer->Head] = ch;
		Buffer->Head = NextHead;
	}
}

// Called from the main loop: fetches the oldest character from the ring buffer.
// Returns 1 if there was a character, otherwise 0.
static uint8_t RxBuffer_Get(RxRingBuffer_t *Buffer, char *ch)
{
	if (Buffer->Head == Buffer->Tail)
	{
		return 0; // The buffer is empty
	}
	*ch = Buffer->Data[Buffer->Tail];
	Buffer->Tail = (Buffer->Tail + 1) & (UART_RX_BUFFER_SIZE - 1);
	return 1;
}

// =====================================================================
// UART0  (TXD0 = PD1, RXD0 = PD0 -> mEDBG)
// =====================================================================

 void Uart0_Init(void)
 {
	 // Set baud rate
	 UBRR0L = (unsigned char)(MyUBRR & 0xff);
	 UBRR0H = (unsigned char)(MyUBRR>>8);
	 #ifdef UART_NORMAL_MODE
	 UCSR0A = 0x00;
	 #else
	 UCSR0A = 1<<U2X0; // Set *2 mode
	 #endif
	 UCSR0B = (1<<RXEN0) | (1<<TXEN0);  //0x18 , enable receive and transmit
	 UCSR0C =  (1<<UCSZ01) | (1<<UCSZ00); // 8 data bit 1 stop bit
	 __init_stdout(uart_putch); // printf() writes via uart_putch (UART0)
	 __init_stdin(uart_getch);  // scanf() reads via uart_getch (UART0)
 }

 void Enable_UART_Receive_Interrupt(void)
 {
	 UCSR0B |= (1 << RXCIE0); // Enable the USART Recieve Complete interrupt (USART_RXC)
 }

 void Disable_UART_Receive_Interupt(void)
 {
	UCSR0B &= ~(1 << RXCIE0); // Disable the USART Recieve Complete interrupt (USART_RXC)
 }

 void Uart0_PutChar(char ch)
 {
	 while( !(UCSR0A & (1<<UDRE0))) ; // Wait until the transmit register is empty
	 UDR0 = ch;
 }

 int uart_getch(FILE* stream)
 {
	 while( !(UCSR0A & (1<<RXC0)))  ; // do nothing but wait
	 return( UDR0);
 }

 int uart_putch(char ch, FILE* stream)
 {
	 Uart0_PutChar(ch);
	 return 0;
 }

 uint8_t Uart0_GetReceivedChar(char *ch)
 {
	 return RxBuffer_Get(&Uart0_RxBuffer, ch);
 }

 ISR(USART0_RX_vect)
 {
	 char ReceivedByte = UDR0;
	 if (Uart0_Callback_Function_Pointer != NULL)
	 {
		 Uart0_Callback_Function_Pointer(&ReceivedByte); // e.g. ConvertToUpperCase() in main.c
	 }

	 // The main loop sends the character back on UART0
	 RxBuffer_Put(&Uart0_RxBuffer, ReceivedByte);
 }

void SetupUARTFunctionCallbackPointer(Function_Pointer_With_One_CharPointer_Parameter
                                      Function_To_Callback)
{
	Uart0_Callback_Function_Pointer = Function_To_Callback;
}

// =====================================================================
// UART1  (TXD1 = PB3, RXD1 = PB4 -> CP2102)
// =====================================================================

void Uart1_Init(void)
{
	UBRR1L = (unsigned char)(MyUBRR & 0xff);
	UBRR1H = (unsigned char)(MyUBRR>>8);
	#ifdef UART_NORMAL_MODE
	UCSR1A = 0x00;
	#else
	UCSR1A = 1<<U2X1; // Set *2 mode
	#endif
	UCSR1B = (1<<RXEN1) | (1<<TXEN1);     // Enable receive and transmit
	UCSR1C = (1<<UCSZ11) | (1<<UCSZ10);   // 8 data bit 1 stop bit
}

void Enable_UART1_Receive_Interrupt(void)
{
	UCSR1B |= (1 << RXCIE1); // Enable the USART1 Receive Complete interrupt
}

void Disable_UART1_Receive_Interrupt(void)
{
	UCSR1B &= ~(1 << RXCIE1); // Disable the USART1 Receive Complete interrupt
}

void Uart1_PutChar(char ch)
{
	while( !(UCSR1A & (1<<UDRE1))) ; // Wait until the transmit register is empty
	UDR1 = ch;
}

void Uart1_PutString(const char *str)
{
	while (*str != '\0')
	{
		Uart1_PutChar(*str++);
	}
}

uint8_t Uart1_GetReceivedChar(char *ch)
{
	return RxBuffer_Get(&Uart1_RxBuffer, ch);
}

ISR(USART1_RX_vect)
{
	char ReceivedByte = UDR1;
	if (Uart1_Callback_Function_Pointer != NULL)
	{
		Uart1_Callback_Function_Pointer(&ReceivedByte); // e.g. ConvertToLowerCase() in main.c
	}

	// The main loop sends the character back on UART1
	RxBuffer_Put(&Uart1_RxBuffer, ReceivedByte);
}

void SetupUART1FunctionCallbackPointer(Function_Pointer_With_One_CharPointer_Parameter
                                       Function_To_Callback)
{
	Uart1_Callback_Function_Pointer = Function_To_Callback;
}
