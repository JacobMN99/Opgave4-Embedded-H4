
# My_Project

Embedded C-projekt til **ATmega328PB** (16 MHz), bygget med XC8 i MPLAB for VS Code og debugget via mEDBG.

Opgavebeskrivelsen ligger i [res/Embedded Opgave 4.pdf](res/Embedded%20Opgave%204.pdf), og beskrivelsen af løsningen (software og hardware) i [res/Opgave4_Beskrivelse.pdf](res/Opgave4_Beskrivelse.pdf).

## Hvad programmet gør

| Krav | Løsning |
|------|---------|
| 1–2. Eksternt interrupt på PD2, ét interrupt pr. tryk | INT0 starter på nedadgående flanke. Ved tryk tælles der op, og INT0 skiftes til opadgående flanke. Ved slip skiftes tilbage uden at tælle. Kanter inden for 30 ms af den sidste gyldige kant er prel og ignoreres (Timer 0 giver et 1 ms tick). |
| 3. Antal interrupts på UART0 og UART1 | `Eksterne interrupts: N` sendes på begge UART'er. |
| 4. Antal interrupts i displayet | SSD1306 128x64 på I2C (TWI0, adresse 0x3C). Tallet vises med store cifre. |
| 5. Timer-interrupt hvert sekund | Timer 1 toggler LED'en på PB2 og sender `Sekunder efter opstart: N` på UART1. |
| 6. UART0 → store bogstaver | Modtage-interruptet laver a–z (og æ, ø, å i Latin-1) om til store bogstaver, og tegnene sendes retur på UART0. |
| 7. UART1 → små bogstaver | Modtage-interruptet laver A–Z (og Æ, Ø, Å) om til små bogstaver, og tegnene sendes retur på UART1. |

## Tilslutning

| Ben på ATmega328PB | Forbindes til |
|--------------------|---------------|
| PD2 (D2) | Trykknap til GND. Pull-up til 5 V (ekstern modstand som i opgaven, ellers bruges den interne) |
| PC4 / PC5 (SDA0 / SCL0) | Display SDA / SCL via Kramer-printet |
| PB3 (TXD1) | CP2102 RXD |
| PB4 (RXD1) | CP2102 TXD |
| GND | CP2102 GND |
| PB0, PB1, PB2 | LED'erne på Kramer-printet (PB2 blinker hvert sekund) |
| PD0 / PD1 | Optaget af UART0 til mEDBG – tilslut intet |

Terminal på både mEDBG- og CP2102-porten: 9600 baud, 8N1, intet handshake.

## Structure

| Path                          | Purpose                                                                                                                             |
|-------------------------------|-------------------------------------------------------------------------------------------------------------------------------------|
| src                           | C source files (.c): main.c and modules (timer.c, uart.c, external_interrupt.c, twi.c, ssd1306.c)                                  |
| include                       | Header files (.h): module interfaces and project-wide defines (ProjectDefines.h). Added as include directory.                       |
| _build                        | The [CMake build tree](https://cmake.org/cmake/help/latest/manual/cmake.1.html#introduction-to-cmake-buildsystems), can be deleted. |
| cmake                         | Generated [CMake](https://cmake.org/) files. May be deleted if user.cmake has not been added                                        |
| .vscode                       | See [VSCode](https://code.visualstudio.com/docs/getstarted/settings)                                                                |
| .vscode\settings.json         | Workspace specific settings                                                                                                         |
| .vscode\My_Project.mplab.json | The MPLAB project file, should not be deleted                                                                                       |
| out                           | Final build artifacts                                                                                                               |
| res                           | Ressourcer, bl.a. opgavebeskrivelsen som PDF                                                                                        |
