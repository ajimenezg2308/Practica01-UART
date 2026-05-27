#include <msp430.h>

#define BUFFER_SIZE 100        // Aumentado para sentencias GPS NMEA
char rxBuffer[BUFFER_SIZE];
unsigned int rxIndex = 0;
volatile int sentenciaLista = 0;

void enviarTexto(char* cadena) {
    unsigned int i = 0;
    while(cadena[i] != '\0') {
        while (!(UCA0IFG & UCTXIFG));
        UCA0TXBUF = cadena[i++];
    }
}

int main(void) {
    WDTCTL = WDTPW + WDTHOLD;

    P3SEL |= BIT3 + BIT4;
    UCA0CTL1 |= UCSWRST;

    // Configuración para GPS NEO-6M: 9600 baudios, 8 bits, Sin paridad, 1 Bit de Stop
    // Nota: Se quita UCSPB porque los GPS estándar usan 1 bit de parada
    UCA0CTL0 = 0;
    UCA0CTL1 |= UCSSEL_2;     // SMCLK (~1.048 MHz)
    UCA0BR0 = 109;            // Calculado para 9600 baudios
    UCA0BR1 = 0;
    UCA0MCTL = UCBRS_2;       // Modulación para 9600

    UCA0CTL1 &= ~UCSWRST;
    UCA0IE |= UCRXIE;

    // Temporizador para detectar fin de ráfaga GPS (Condición por temporizador)
    TA0CCTL0 = CCIE;
    TA0CCR0 = 65000;          // Timeout más largo para ráfagas GPS
    TA0CTL = TASSEL_2 + MC_0 + ID_3;

    __bis_SR_register(GIE);

    while(1) {
        if (sentenciaLista) {
            enviarTexto("\nGPS Data: ");
            unsigned int j;
            for(j = 0; j < rxIndex; j++) {
                while (!(UCA0IFG & UCTXIFG));
                UCA0TXBUF = rxBuffer[j];
            }
            rxIndex = 0;
            sentenciaLista = 0;
        }
    }
}

#pragma vector=USCI_A0_VECTOR
__interrupt void USCI_A0_ISR(void) {
    if (__even_in_range(UCA0IV, 4) == 2) {
        char dato = UCA0RXBUF;

        TA0R = 0;             // Reiniciar timer con cada byte
        TA0CTL |= MC_1;

        // 1. Condición: Salto de línea (El GPS termina cada frase con \n)
        if (dato == '\n') {
            sentenciaLista = 1;
            TA0CTL &= ~MC_3;
        }
        // 2. Condición: Desbordamiento de buffer
        else if (rxIndex >= (BUFFER_SIZE - 1)) {
            sentenciaLista = 1;
            TA0CTL &= ~MC_3;
        }
        else {
            rxBuffer[rxIndex++] = dato;
        }
    }
}

// 3. Condición: Finalización por Temporizador
#pragma vector=TIMER0_A0_VECTOR
__interrupt void Timer_A_ISR(void) {
    TA0CTL &= ~MC_3;
    if (rxIndex > 0) {
        sentenciaLista = 1;
    }
}
