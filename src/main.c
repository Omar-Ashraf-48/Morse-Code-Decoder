
/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

What you need:
-STM32F1xx (the used one was STM32F103C8T6)
-passive 2/4 pin SPST push button/switch (used here was a push button)
-passive low power speaker
-any generic transistor (MOSFET or BJT) (the used one was 2N7000)
-4.7K ohm resistor (if you will use a BJT), for transistor base
-1K ohm external pull down resistor (totally optional but recommended)
-10K resistor

Setup:
-connect VDD (3.3V) and GND to the display, connect PB6 to SCK and PB7 to SDA
-connect a passive push button between VDD and PA0
-transistor drain/collector to speaker terminal 1
-speaker terminal 2 to 3.3V
-transistor source/emitter to GND
-PB9 to the gate of the mosfet or through a 4.7K to the base of bjt
-optional: 10K resistor goes between gate and source (the pin would pull it low, but we need to insure that no charge is saved there)
*/

#include <stdint.h>
#include "display.h"

//defining starting addresses for the used registers refer to RM0008 page 50-52
//and DUI0552 page 129 on Nested Vectored Interrupt Controller
#define RCC  0x40021000UL
#define RCC_APB2ENR (*(volatile uint32_t*)(RCC + 0x18))
#define RCC_APB1ENR (*(volatile uint32_t*)(RCC + 0x1C))

#define IOPA 0x40010800UL
#define IOPA_CRL (*(volatile uint32_t*) (IOPA))
#define IOPA_IDR (*(volatile uint32_t*) (IOPA + 0x08UL))
#define IOPA_ODR (*(volatile uint32_t*) (IOPA + 0x0CUL))

#define IOPB 0x40010C00UL
#define IOPB_CRL    (*(volatile uint32_t*) (IOPB))
#define IOPB_CRH    (*(volatile uint32_t*) (IOPB + 0x04UL))

#define IOPC 0x40011000UL
#define IOPC_CRH (*(volatile uint32_t*) (IOPC + 0x04UL))
#define IOPC_ODR (*(volatile uint32_t*) (IOPC + 0x0CUL))
#define IOPC_BSRR (*(volatile uint32_t*) (IOPC + 0x10UL))

#define SYST_CSR (*(volatile uint32_t*) 0xE000E010UL)
#define SYST_RVR (*(volatile uint32_t*) 0xE000E014UL)
#define SYST_CVR (*(volatile uint32_t*) 0xE000E018UL)

#define TIM2 0x40000000UL 
#define TIM2_CR1 (*(volatile uint32_t*) (TIM2+0x00UL)) 
#define TIM2_PSC (*(volatile uint32_t*) (TIM2+0x28UL)) 
#define TIM2_ARR (*(volatile uint32_t*) (TIM2+0x2CUL)) 
#define TIM2_CNT (*(volatile uint32_t*) (TIM2+0x24UL)) 
#define TIM2_CCR1 (*(volatile uint32_t*) (TIM2+0x34UL)) 
#define TIM2_DIER (*(volatile uint32_t*) (TIM2+0x0CUL)) 
#define TIM2_SR (*(volatile uint32_t*) (TIM2+0x10UL)) 

#define TIM3 0x40000400UL 
#define TIM3_CR1 (*(volatile uint32_t*) (TIM3+0x00UL)) 
#define TIM3_PSC (*(volatile uint32_t*) (TIM3+0x28UL)) 
#define TIM3_ARR (*(volatile uint32_t*) (TIM3+0x2CUL)) 
#define TIM3_CNT (*(volatile uint32_t*) (TIM3+0x24UL)) 
#define TIM3_CCR1 (*(volatile uint32_t*) (TIM3+0x34UL)) 
#define TIM3_DIER (*(volatile uint32_t*) (TIM3+0x0CUL)) 
#define TIM3_SR (*(volatile uint32_t*) (TIM3+0x10UL)) 

#define TIM4 0x40000800UL 
#define TIM4_CR1 (*(volatile uint32_t*) (TIM4+0x00UL)) 
#define TIM4_PSC (*(volatile uint32_t*) (TIM4+0x28UL)) 
#define TIM4_ARR (*(volatile uint32_t*) (TIM4+0x2CUL)) 
#define TIM4_CCR4 (*(volatile uint32_t*) (TIM4+0x40UL))
#define TIM4_CCMR2 (*(volatile uint32_t*) (TIM4+0x1CUL)) 
#define TIM4_CCER (*(volatile uint32_t*) (TIM4+0x20UL)) 

#define NVIC_ISER0 (*(volatile uint32_t*)0xE000E100UL)

#define AFIO 0x40010000UL
#define AFIO_EXTICR1   (*(volatile uint32_t*) (AFIO + 0x8UL))

typedef enum {
    EMPTY =  0b01100000U,
    A     =  0b01100000U,
    B     =  0b10010101U,
    C     =  0b10011001U,
    D     =  0b10010100U,
    E     =  0b01000000U,
    F     =  0b01011001U,
    G     =  0b10100100U,
    H     =  0b01010101U,
    I     =  0b01010000U,
    J     =  0b01101010U,
    K     =  0b10011000U,
    L     =  0b01100101U,
    M     =  0b10100000U,
    N     =  0b10010000U,
    O     =  0b10101000U,
    P     =  0b01101001U,
    Q     =  0b10100110U,
    R     =  0b01100100U,
    S     =  0b01010100U,
    T     =  0b10000000U,
    U     =  0b01011000U,
    V     =  0b01010110U,
    W     =  0b01101000U,
    X     =  0b10010110U,
    Y     =  0b10011010U,
    Z     =  0b10100101U,
    SPACE =  0b10101010U,
    DELETE=  0b01100110U
} letterLookUpTable_e;

volatile uint8_t currentCode = 0;
volatile uint8_t code = 0; // as bits: empty = 00, dot = 01, dash = 10
volatile uint8_t currentWordIndex = 0;
volatile unsigned char wordBuffer[26] = {};

void SysTick_Handler ( void ) {
    static uint8_t history = 0, ticks = 0, pressed = 0;

    // this is to avoid checking the sent code
    // while the debouncing process is running
    if (IOPA_IDR & 1U) {
        TIM3_CNT = 0; // reset Timer 3 counter
    }

    if (history == 0xFFU && !pressed) { // rising edge
        IOPC_BSRR = (1U << 29); // turn the on chip LED on

        TIM2_CR1 |= 1U;// enables TIM2

        //push the current input code into it's suitable position, depending on 
        //how many codes is in already, max is 4 inputs
        code &= ~(3U << (6 - (currentCode*2)));
        code |=  (1U << (6 - (currentCode*2)));

        TIM4_CR1 |= 1U; // enables Timer 4 for PWM to turn the speaker on
        pressed = 1;
    } else if (history == 0x00U && pressed) { // falling edge
        IOPC_BSRR = (1U << 13);

        TIM2_CNT = 0; // reset the counter
        TIM2_CR1 &= ~(1U);// disables TIM2
        currentCode = (currentCode == 3) ? 0 : currentCode+1; // we increase the amount of codes input on falling edge

        TIM4_CR1 &= ~(1U); // disable Timer4 
        pressed = 0;
    }

    ticks = (ticks < 7) ? ticks+1 : 0 ; // amounts of times the function was called rounded

    // Very simple software button debounce:
    //we push the read value as a bit into the int
    //all the bits should be set (logic high) to consider it as a rising edge
    //all the bits should be reset (logic low) to consider it as a falling edge
    history = (IOPA_IDR & 1U) ? history|(1U << (7 - ticks)) : history&~(1U << (7 - ticks)) ;
}

void TIM2_IRQHandler ( void ) {
    //reset the update event (it has to be reset by software)
    TIM2_SR &= ~(1U << 0);

    //change the current input for a dot to a dash if
    //the button was pressed for too long
    code &= ~(3U << (6 - (currentCode*2)));
    code |=  (2U << (6 - (currentCode*2)));
}

void addLetter (const char charecter) {
    if (charecter == '#') return; // simple guard to detect a fault or a delete statment

    //push the current letter into the word buffer
    wordBuffer[currentWordIndex] = charecter;
    currentWordIndex++;
    code = 0;
    currentCode = 0;
}

char decodeLetter ( letterLookUpTable_e letter ) {
    switch (code) {
        case A:
            return 'A';
        case B:
            return 'B';
        case C:
            return 'C';
        case D:
            return 'D';
        case E:
            return 'E';
        case F:
            return 'F';
        case G:
            return 'G';
        case H:
            return 'H';
        case I:
            return 'I';
        case J:
            return 'J';
        case K:
            return 'K';
        case L:
            return 'L';
        case M:
            return 'M';
        case N:
            return 'N';
        case O:
            return 'O';
        case P:
            return 'P';
        case Q:
            return 'Q';
        case R:
            return 'R';
        case S:
            return 'S';
        case T:
            return 'T';
        case U:
            return 'U';
        case V:
            return 'V';
        case W:
            return 'W';
        case X:
            return 'X';
        case Y:
            return 'Y';
        case Z:
            return 'Z';
        case SPACE:
            return ('Z'+1);
        case DELETE:
            if (currentWordIndex == 0) break;
wordBuffer[currentWordIndex-1] = (char)('Z'+1);
            currentWordIndex--;
            code = 0;
            currentCode = 0;

            return '#';
        default:
            return '#';
    }
}

void checkLetters ( void ) {
    TIM3_SR &= ~(1U << 0); // disable Timer 3
    addLetter(decodeLetter(code)); // send the letter code that should be displayed
}

int main () {
    //refer to RM0008 page 112 on APB2ENR
    RCC_APB2ENR |= 1U;              // enabling AFIO
    RCC_APB2ENR |= (1U << 2);       // enabling IOPA
    RCC_APB2ENR |= (1U << 3);       // enabling IOPB
    RCC_APB2ENR |= (1U << 4);       // enabling IOPC
    
    //refer to RM0008 page 115 on APB1ENR
    RCC_APB1ENR |= (1U << 21U);     // enabling I2C1
    RCC_APB1ENR |= (1U << 0U);      // enabling TIM2
    RCC_APB1ENR |= (1U << 1);       // enabling TIM3
    RCC_APB1ENR |= (1U << 2);       // enabling TIM4

    //refer to DUI0552 page 130 for the register itself
    //and RM0008 page 204 for the position of each interrupt handler
    NVIC_ISER0 |= (1U << 28); // enable TIM2_IRQHandler

    
    // Configure PA0 as an input pull down
    IOPA_CRL    &= ~(0xFU  << 0);
    IOPA_CRL    |=  (0x8U  << 0);
    IOPA_ODR    &= ~(1U   << 0);

    // the default I2C pins is PB6 as SCK and PB7 as SDA
    //refer to RM0008 page 181 on I2C1 alternate function remapping
    //refer to RM0008 page 171 on configuration register low (GPIOx_CRL) (x=A..G)
    IOPB_CRL    &= ~(0xFFU << 24);  // clear configuration for PB6 and 7
    IOPB_CRL    |=  (0xEEU << 24);  // configure PB6 and 7 as open drain alternate function

    //configure PB9 to AFIO output push/pull
    IOPB_CRH    &= ~(0xFU << 4);  
    IOPB_CRH    |=  (10U << 4); 

    // configure PC13 as push/pull output and turn it off
    IOPC_CRH    &= ~(0xFU << 20); 
    IOPC_CRH    |=  (0x2U << 20);
    IOPC_BSRR    =  ( 1U  << 13);

    // TIM2 is responsable for switching a dot to a dash.
    // configure Timer 2 for a frequency of 
    // around 4Hz 
    TIM2_ARR   = 1000U;
    TIM2_PSC   = 1997U;
    TIM2_CR1  &= ~(1U);
    TIM2_DIER |=   1U;  // enable timer update interrupt
    TIM2_CR1  |=   1U;
    TIM2_CNT   =   0U;
    TIM2_CR1  &= ~(1U);
    
    // TIM3 is responsable for word timout
    // we configure it for a frequency of around 1Hz
    TIM3_ARR  = 7990U;     // remember: Fout = (CLK)/((ARR+1) * (PSC + 1))
    TIM3_PSC  = 1000U;     
    TIM3_SR &= ~(1U << 0); // make sure its update event flag is at reset
    TIM3_CR1 |= 1U;        // enables TIM3
    
    // TIM4 is responsable for PWM the speaker
    TIM4_PSC = 7;              // 1098 in decimal
    TIM4_ARR = 999;            // 65535 in decimal
    TIM4_CCR4 = 500;           // selecting a near 50% duty cycle
    TIM4_CCMR2 = 0x6000;       // CH4: PWM mode 1, no preload
    TIM4_CCER  = (1U << 12);   // enable CH4
    
    // configure the systick timer
    // for a frequency of around 100Hz
    // remember frequncy out = SysCLK/RVR, SysCLK is 8MHz(default)
    SYST_CVR = 0;          // reset the counter
    SYST_RVR = 79999U;     // RVR = SysCLK/Fout
    SYST_CSR |= (1U << 2); // set the clock source to processor clock
    SYST_CSR |= (1U << 1); // enable systick exception (aka interrupt)
    SYST_CSR |= (1U << 0); // enable systick counter

    displayInit();

    //reset code and wordbuffer to their reset values (0 and 50)
    code = 0;
    for (int i = 0; i < 26; i++) {
        wordBuffer[i] = (char)50;
    }

    while (1) {
        clearDisplay();

        // screen boarder
        drawRect(0, 0, 127, 63);

        // display the right symbol for the right stored code
        for (int i = 0 ; i < 4; i++) {
            if (code & (1U << 6-(i*2))) {
                fillCircle((i+1)*12, 50, 3);
            } else if (code & (2U << 6-(i*2))) {
                fillRect((i)*12+8, 48, 8, 4);
            }
        }

        // display the right letter from the buffer
        for (int i = 0; i < 26; i++) {
            if (((uint8_t)wordBuffer[i]) == 50) continue;
            drawChar(wordBuffer[i], i*7, 5);
        }

        // check for the word timout to push the new letter
        if (TIM3_SR & 1U) {
            checkLetters();
        }

        updateDisplay();
    }
}


void SystemInit ( void ) {} // just an empty SystemInit for now
