/**
 * @file external_interrupt.h
 * @author jma
 * @date 2026-11-18
 * @brief External Interrupt 0 (INT0 on PD2) - counts presses on a push button
 *
 * The button connects PD2 to GND when pressed. PD2 is pulled up to 5 V
 * (external resistor and/or the internal pull-up), so a press gives a falling edge
 * and a release gives a rising edge.
 */
#ifndef EXTERNAL_INTERRUPT_H
#define EXTERNAL_INTERRUPT_H

#include <stdint.h>

// Edges closer together than this (in ms) are treated as contact bounce and ignored
#define BUTTON_DEBOUNCE_MS 30

// Sets up PD2 as input with pull-up and enables INT0 on the falling edge.
// Requires Timer0_Init_1ms() for the debounce time.
void ExternalInterrupt0_Init(void);

// Returns 1 if the button has been pressed since the last call, and puts the
// total number of presses in *Count. Returns 0 if there is no new press.
uint8_t ExternalInterrupt0_GetNewCount(uint16_t *Count);

#endif // EXTERNAL_INTERRUPT_H
