/**
 * @file main.c
 * @author jma
 * @date 2026-11-18
 * @brief Main function - Assignment 4: External Interrupt + Display
 *
 *  - Button on PD2 (INT0): every press counts one up. The count is sent on
 *    UART0 and UART1 and shown on the SSD1306 display.
 *  - Timer 1: every second the seconds since startup are sent on UART1.
 *  - UART0: received letters are converted to upper case and sent back on UART0.
 *  - UART1: received letters are converted to lower case and sent back on UART1.
 */
#include "timer/timer.h"
#include "uart/uart.h"
#include "external_interrupt/external_interrupt.h"
#include "display/ssd1306.h"

#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>

// The difference between an upper and a lower case letter in ASCII is exactly
// bit 5 (0x20), e.g. 'A' = 0x41 and 'a' = 0x61. The same applies to the letters
// in Latin-1 / Windows-1252 (e.g. 0xC6 'Æ' and 0xE6 'æ'), which most terminal programs send.
#define Upper_Lower_Bit_Value 0x20

// Display layout (page = text line 0-7)
#define DISPLAY_TITLE_PAGE  0
#define DISPLAY_LABEL_PAGE  2
#define DISPLAY_COUNT_PAGE  4       // Large text uses page 4 and 5

// Returns 1 if the character is a lower case letter: a-z, or à-þ in Latin-1 (except ÷ = 0xF7)
static uint8_t IsLowerCaseLetter(uint8_t ch)
{
    return ((ch >= 'a' && ch <= 'z') || (ch >= 0xE0 && ch <= 0xFE && ch != 0xF7));
}

// Returns 1 if the character is an upper case letter: A-Z, or À-Þ in Latin-1 (except × = 0xD7)
static uint8_t IsUpperCaseLetter(uint8_t ch)
{
    return ((ch >= 'A' && ch <= 'Z') || (ch >= 0xC0 && ch <= 0xDE && ch != 0xD7));
}

// Called from the UART0 receive interrupt (via callback): lower case -> upper case.
// Clearing bit 5 turns a lower case letter into the upper case letter.
void ConvertToUpperCase(char *ReceivedChar)
{
    if (IsLowerCaseLetter((uint8_t)*ReceivedChar))
    {
        *ReceivedChar &= (char)~Upper_Lower_Bit_Value;
    }
}

// Called from the UART1 receive interrupt (via callback): upper case -> lower case.
// Setting bit 5 turns an upper case letter into the lower case letter.
void ConvertToLowerCase(char *ReceivedChar)
{
    if (IsUpperCaseLetter((uint8_t)*ReceivedChar))
    {
        *ReceivedChar |= Upper_Lower_Bit_Value;
    }
}

// Shows the number of external interrupts in large digits on the display
static void ShowCountOnDisplay(uint16_t Count)
{
    char Text[11];

    // Left aligned and padded with spaces to 5 characters, so a shorter
    // number overwrites all digits of the previous one.
    snprintf(Text, sizeof(Text), "%-5u", Count);
    Ssd1306_WriteStringLarge(0, DISPLAY_COUNT_PAGE, Text);
}

int main(void) {
    uint32_t SecondsSinceStartup = 0;
    uint16_t ExternalInterruptCount = 0;
    char     TextBuffer[48];
    char     ch;

    DDRB |= (1 << TimerLedBit);  // Set the LED pin (PB2) as output

    // Timer 1 gives an interrupt every second, Timer 0 every millisecond (button debounce)
    Timer1_Init_ms(1000);
    Timer0_Init_1ms();

    // UART0 (mEDBG / PC): 9600 baud, 8N1. The receive interrupt converts to upper case.
    Uart0_Init();
    SetupUARTFunctionCallbackPointer(ConvertToUpperCase);
    Enable_UART_Receive_Interrupt();

    // UART1 (CP2102 / PC): 9600 baud, 8N1. The receive interrupt converts to lower case.
    Uart1_Init();
    SetupUART1FunctionCallbackPointer(ConvertToLowerCase);
    Enable_UART1_Receive_Interrupt();

    // Button on PD2: External Interrupt 0
    ExternalInterrupt0_Init();

    // Enable global interrupts
    sei();

    printf("\r\nOpgave 4: External Interrupt + Display\r\n");
    Uart1_PutString("\r\nOpgave 4: External Interrupt + Display\r\n");

    // The display is not needed for the rest of the program, so if it does not
    // answer, a message is printed and the program continues without it.
    if (Ssd1306_Init()) {
        Ssd1306_WriteString(0, DISPLAY_TITLE_PAGE, "Opgave 4");
        Ssd1306_WriteString(0, DISPLAY_LABEL_PAGE, "Eksterne interrupts:");
        ShowCountOnDisplay(ExternalInterruptCount);
    } else {
        printf("Display ikke fundet paa I2C-adresse 0x%02X\r\n", SSD1306_I2C_ADDRESS);
        Uart1_PutString("Display ikke fundet\r\n");
    }

    while (1) {
        // 1) A new press on the button (valid External Interrupt 0)
        if (ExternalInterrupt0_GetNewCount(&ExternalInterruptCount)) {
            snprintf(TextBuffer, sizeof(TextBuffer),
                     "Eksterne interrupts: %u\r\n", ExternalInterruptCount);
            printf("%s", TextBuffer);       // UART0
            Uart1_PutString(TextBuffer);    // UART1
            ShowCountOnDisplay(ExternalInterruptCount);
        }

        // 2) The timer flag is set by the Timer 1 interrupt -> one second has passed
        if (Timer1_Flag) {
            Timer1_Flag = 0;  // Remember to reset the flag!
            SecondsSinceStartup++;

            snprintf(TextBuffer, sizeof(TextBuffer),
                     "Sekunder efter opstart: %lu\r\n",
                     (unsigned long)SecondsSinceStartup);
            Uart1_PutString(TextBuffer);
        }

        // 3) Send the converted characters back where they came from
        while (Uart0_GetReceivedChar(&ch)) {
            Uart0_PutChar(ch);
        }
        while (Uart1_GetReceivedChar(&ch)) {
            Uart1_PutChar(ch);
        }
    }
}
