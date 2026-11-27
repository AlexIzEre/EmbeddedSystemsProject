#include <xc.h> // PIC18F45K22 register definitions
#include <stdbool.h>
#define _XTAL_FREQ 8000000UL // Actual external crystal: 8 MHz
#pragma config FOSC = HSMP // External HS crystal, 4-16 MHz
#pragma config PLLCFG = OFF // No 4x PLL
#pragma config PRICLKEN = ON // Primary oscillator enabled
#pragma config FCMEN = OFF // No fail-safe monitor
#pragma config IESO = OFF // No automatic oscillator switching
#pragma config PWRTEN = OFF // Power-up timer disabled
#pragma config BOREN = OFF // Brown-out reset disabled
#pragma config WDTEN = OFF // Watchdog disabled
#pragma config PBADEN = OFF // PORTB digital on reset
#pragma config MCLRE = INTMCLR // MCLR pin configured as RE3 input
#pragma config LVP = OFF // Low-voltage programming disabled
// Segment lookup table brought forward from Week 4.
const unsigned char seg_code[10] = {
0x3F, 0x06, 0x5B, 0x4F, 0x66,
0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
// Confirmed on this EasyPIC: left to right is RA3, RA2, RA1, RA0.
const unsigned char digit_select[4] = {8, 4, 2, 1};

int CalcTemp (int raw, char digits[4], char position, int celsius10, int fahrenheit10);

void main(void)
{
  unsigned int raw = 0;
  unsigned int value = 1234;
  unsigned char digits[4];
  unsigned char position;
  unsigned char scans = 0;
  unsigned int celsius10 = 0; // 249 means 24.9 C
  unsigned int fahrenheit10 = 0; // 768 means 76.8 F
  
  ANSELA = 0x00; // RA0 to RA3: digital digit selects
  ANSELD = 0x00; // RD0 to RD7: digital segments
  TRISA &= 0xF0; // RA0 to RA3 are outputs
  TRISD = 0x00; // RD0 to RD7 are outputs
  LATA &= 0xF0; // Initially switch off all digits
  LATD = 0x00;
  OSCCONbits.SCS = 0; // Use the 8 MHz primary oscillator
  ANSELE = 0x02; // RE2 (AN7) is analogue
  TRISEbits.TRISE1 = 1; // RE2 is an input
  ADCON1 = 0x00; // VDD and VSS are ADC references
  ADCON2 = 0xAD; // Right result, 12 TAD, FOSC/16
  ADCON0 = 0x19; // AN7 selected, ADC enabled
  
while (1) {CalcTemp (raw, digits, position, celsius10, fahrenheit10);}
}

int CalcTemp (int raw, char digits[4], char position, int celsius10, int fahrenheit10) {
  static int value;
  static char scans;
  digits[0] = (value / 1000) % 10;
  digits[1] = (value / 100) % 10;
  digits[2] = (value / 10) % 10;
  digits[3] = value % 10;
  
  for (position = 0; position < 4; position++) {
    LATA &= 0xF0; // Switch off the previous digit
    LATD = seg_code[digits[position]];
    if (position == 2) { LATD |= 0x80; } // Decimal
    if (position == 0 && digits[0] == 0) {
      LATD = 0; // Blank the leading zero
    }
    
LATA |= digit_select[position];
    __delay_ms(2);
  }

  LATA &= 0xF0;
  scans++;
  if (scans >= 25) { // Approximately 200 ms: 25 x 8 ms
    scans = 0;
    ADCON0bits.GO = 1;
    
    while (ADCON0bits.GO == 1) { }
    raw = (unsigned int)ADRESH * 256u + ADRESL;
    celsius10 = (unsigned int)
      (((unsigned long)raw * 3300UL + 512UL) / 1024UL);  // 3300 = 3.3V | Could declare a variable to switch it.
    fahrenheit10 = (unsigned int)
      (((unsigned long)celsius10 * 9UL + 2UL) / 5UL + 320UL);
    value = celsius10; // Show Celsius x10
  }
}
