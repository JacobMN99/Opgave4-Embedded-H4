/*
 * ProjectDefines.h
 *
 * Created: 15-01-2018 14:56:37
 *  Author: ltpe
 */

#ifndef PROJECTDEFINES_H_
#define PROJECTDEFINES_H_

#define F_CPU 16000000UL  // 16 MHz clock on the ATmega328PB Xplained Mini

#include <avr/io.h>
#include <avr/interrupt.h>

#if defined (_AVR_IOM168_H_) || defined (_AVR_IOM328P_H_)
#define USR0_Vect_Num USART_RX_vect

#endif

#if defined (_AVR_IOM2560_H_) || defined (_AVR_ATMEGA328PB_H_INCLUDED)
#define USR0_Vect_Num USART0_RX_vect

#endif

// The three LEDs on the Kramer board are connected to PB0, PB1 and PB2.
// PB3 and PB4 are TXD1/RXD1 (UART1), so they cannot be used for LEDs.
#define Led0Bit         PORTB0
#define Led1Bit         PORTB1
#define Led2Bit         PORTB2

// The LED that Timer 1 toggles every second
#define TimerLedBit     Led2Bit

typedef void (*Function_Pointer_With_One_CharPointer_Parameter)(char *);

#endif /* PROJECTDEFINES_H_ */
