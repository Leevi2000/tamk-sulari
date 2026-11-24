#ifndef DIRECTUART_H
#define DIRECTUART_H

// SISÄINEN LOHKO: UART0 - rekisteriohjaus.
//
// Writes bytes straight into UART0's hardware TX FIFO register
// (bypassing Serial.print()/write()'s own driver code), to demonstrate
// direct register control of the UART peripheral. Serial.begin() (see
// main.ino) must already have configured UART0's baud rate/pins - this
// only ever touches the FIFO, never the baud/clock setup, so it can be
// safely mixed with ordinary Serial.print() calls elsewhere.
void DirectUart0WriteString(const char* text);

#endif
