#include <msp430.h>

#define BUFFER_SIZE 15
char rxBuffer[BUFFER_SIZE];
unsigned int rxIndex = 0;      // Cambio a unsigned para corregir ULP 14.1
volatile int procesarCadena = 0;

// Función para transmitir una cadena
void transmitirCadena(char* cadena) {
    unsigned int i = 0;        // Declaración fuera para evitar error #20/#29
    while(cadena[i] != '\0') {
        while (!(UCA0IFG & UCTXIFG));
        UCA0TXBUF = cadena[i++];
    }
}

int main(void) {
    WDTCTL = WDTPW + WDTHOLD;

    P3SEL |= BIT3+BIT4;
    UCA0CTL1 |= UCSWRST;
    UCA0CTL0 |= UCSPB;        // 2 bits de parada [1], [3]
    UCA0CTL1 |= UCSSEL_2;     // SMCLK
    UCA0BR0 = 9;              // 115200 baudios [1], [3]
    UCA0BR1 = 0;
    UCA0MCTL |= UCBRS_1 + UCBRF_0;
    UCA0CTL1 &= ~UCSWRST;
    UCA0IE |= UCRXIE;

    // Configuración de Temporizador (Condición de inactividad) [2]
    TA0CCTL0 = CCIE;
    TA0CCR0 = 50000;
    TA0CTL = TASSEL_2 + MC_0 + ID_3;

    __bis_SR_register(GIE);

    while(1) {
        transmitirCadena("MSP_LISTO ");
        __delay_cycles(100000);

        if (procesarCadena) {
            unsigned int j;    // Declaración explícita para corregir error en el for
            transmitirCadena("\nRecibido: ");
            for(j = 0; j < rxIndex; j++) {
                while (!(UCA0IFG & UCTXIFG));
                UCA0TXBUF = rxBuffer[j];
            }
            rxIndex = 0;
            procesarCadena = 0;
        }
    }
}

#pragma vector=USCI_A0_VECTOR
__interrupt void USCI_A0_ISR(void) {
    switch(__even_in_range(UCA0IV, 4)) {
        case 2:
        {   // CORRECCIÓN: Se agregan llaves para permitir la declaración 'char dato'
            char dato = UCA0RXBUF;

            TA0R = 0; // Reiniciar timer
            TA0CTL |= MC_1;

            if (dato == '\n') { // Condición 1: Salto de línea [2]
                procesarCadena = 1;
                TA0CTL &= ~MC_3;
            }
            else if (rxIndex >= BUFFER_SIZE) { // Condición 2: Desbordamiento [2]
                procesarCadena = 1;
                TA0CTL &= ~MC_3;
            }
            else {
                rxBuffer[rxIndex++] = dato;
            }
        }
        break;
        default: break;
    }
}

#pragma vector=TIMER0_A0_VECTOR
__interrupt void Timer_A_ISR(void) {
    TA0CTL &= ~MC_3;
    if (rxIndex > 0) {
        procesarCadena = 1; // Condición 3: Temporizador [2]
    }
}
