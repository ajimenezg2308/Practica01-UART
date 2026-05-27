#include <msp430.h>

int main(void)
{
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT

  P3SEL |= BIT3+BIT4;
  UCA0CTL1 |= UCSWRST;
  UCA0CTL0 |= UCPEN | UCPAR;                // Bit de paridad
  UCA0CTL1 |= UCSSEL_2;
  UCA0BR0 = 9;
  UCA0BR1 = 0;
  UCA0MCTL |= UCBRS_1 + UCBRF_0;
  UCA0CTL1 &= ~UCSWRST;
  UCA0IE |= UCRXIE;

  __bis_SR_register(LPM0_bits + GIE);
  __no_operation();
}

// Echo back RXed character, confirm TX buffer is ready first
#if defined(__TI_COMPILER_VERSION__) || defined(__IAR_SYSTEMS_ICC__)
#pragma vector=USCI_A0_VECTOR
__interrupt void USCI_A0_ISR(void)
#elif defined(__GNUC__)
void __attribute__ ((interrupt(USCI_A0_VECTOR))) USCI_A0_ISR (void)
#else
#error Compiler not supported!
#endif
{
  switch(__even_in_range(UCA0IV,4))
  {
  case 0:break;
  case 2:
    while (!(UCA0IFG&UCTXIFG));
    UCA0TXBUF = UCA0RXBUF;
    break;
  case 4:break;
  default: break;
  }
}
