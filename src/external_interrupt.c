/**
 * @file external_interrupt.c
 * @author jma
 * @date 2026-11-18
 * @brief External Interrupt 0 (INT0 on PD2) - counts presses on a push button
 *
 * To get exactly one count per press, the interrupt switches between the two edges:
 *   Falling edge (press)   -> count + 1, next interrupt on the rising edge
 *   Rising edge  (release) -> not counted, next interrupt on the falling edge again
 * Edges that come less than BUTTON_DEBOUNCE_MS after the last valid edge are
 * contact bounce and are ignored.
 */
#include "external_interrupt/external_interrupt.h"
#include "timer/timer.h"

#include <avr/io.h>
#include <avr/interrupt.h>

static volatile uint16_t PressCount = 0;          // Total number of valid presses
static volatile uint8_t  NewPressFlag = 0;        // Set by the ISR, cleared by ExternalInterrupt0_GetNewCount()
static volatile uint8_t  WaitingForRisingEdge = 0;
static volatile uint16_t LastValidEdgeTime = 0;   // Timer 0 milliseconds at the last valid edge

// Selects which edge on INT0 generates the next interrupt.
// The datasheet recommends disabling INT0 while ISC0 is changed, and then clearing
// INTF0, because changing ISC0 can itself set the interrupt flag.
static void SelectEdge(uint8_t RisingEdge)
{
    EIMSK &= ~(1 << INT0);              // Disable INT0

    if (RisingEdge)
    {
        EICRA |= (1 << ISC01) | (1 << ISC00);   // ISC0 = 11: rising edge
    }
    else
    {
        EICRA |= (1 << ISC01);                   // ISC0 = 10: falling edge
        EICRA &= ~(1 << ISC00);
    }

    EIFR = (1 << INTF0);                // Clear the flag by writing 1 (only INTF0 is affected)
    EIMSK |= (1 << INT0);               // Enable INT0 again
}

void ExternalInterrupt0_Init(void)
{
    DDRD  &= ~(1 << DDD2);              // PD2 as input
    PORTD |=  (1 << PORTD2);            // Internal pull-up, so PD2 is high when the button is not pressed

    WaitingForRisingEdge = 0;
    SelectEdge(0);                      // First interrupt on the falling edge (press)
}

uint8_t ExternalInterrupt0_GetNewCount(uint16_t *Count)
{
    if (!NewPressFlag)
    {
        return 0;
    }

    // PressCount is 16 bit, so interrupts are disabled while it is read
    uint8_t SavedSREG = SREG;
    cli();
    *Count = PressCount;
    NewPressFlag = 0;
    SREG = SavedSREG;
    return 1;
}

ISR(INT0_vect)
{
    uint16_t Now = Timer0_GetMilliseconds();

    // Contact bounce: ignore edges too close to the last valid edge.
    // The subtraction is done in uint16_t, so it also works when the counter wraps around.
    if ((uint16_t)(Now - LastValidEdgeTime) < BUTTON_DEBOUNCE_MS)
    {
        return;
    }
    LastValidEdgeTime = Now;

    if (!WaitingForRisingEdge)
    {
        // Falling edge: the button has been pressed -> count it
        PressCount++;
        NewPressFlag = 1;
        WaitingForRisingEdge = 1;
        SelectEdge(1);
    }
    else
    {
        // Rising edge: the button has been released -> not counted
        WaitingForRisingEdge = 0;
        SelectEdge(0);
    }
}
