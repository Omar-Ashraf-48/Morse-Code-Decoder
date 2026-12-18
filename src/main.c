
/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

NOTE:
connect VDD (3.3V) and GND to the display, connect PB6 to SCK and PB7 to SDA
*/

#include <stdint.h>
#include "display.h"

//defining starting addresses for the used registers refer to RM0008 page 50-52
#define RCC  0x40021000UL
#define RCC_APB2ENR (*(volatile uint32_t*)(RCC + 0x18))
#define RCC_APB1ENR (*(volatile uint32_t*)(RCC + 0x1C))

#define IOPA 0x40010800UL
#define IOPA_CRL (*(volatile uint32_t*) (IOPA))
#define IOPA_IDR (*(volatile uint32_t*) (IOPA + 0x08UL))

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
#define TIM4_SR (*(volatile uint32_t*) (TIM4+0x10UL)) 

#define NVIC_ISER0 (*(volatile uint32_t*)0xE000E100UL)

#define EXTI 0x40010400UL
#define EXTI_IMR (*(volatile uint32_t*) EXTI)
#define EXTI_RTSR (*(volatile uint32_t*) (EXTI+0x08UL))
#define EXTI_FTSR (*(volatile uint32_t*) (EXTI+0x0CUL))
#define EXTI_PR   (*(volatile uint32_t*) (EXTI + 0x14))

#define IOPB 0x40010C00UL
#define IOPB_CRL    (*(volatile uint32_t*) (IOPB))
#define IOPB_CRH    (*(volatile uint32_t*) (IOPB + 0x04UL))

#define AFIO 0x40010000UL
#define AFIO_EXTICR1   (*(volatile uint32_t*) (AFIO + 0x8UL))

volatile uint8_t currentCode = 0;
volatile uint8_t code = 0; // as bits: empty = 00, dot = 01, dash = 10
volatile uint8_t currentWordIndex = 0;
volatile unsigned char wordBuffer[26] = {};

void SysTick_Handler ( void ) {
    static uint8_t history = 0;
    static uint8_t  ticks   = 0;
    static uint8_t pressed = 0;

    if (history == 0xFFU && !pressed) { // rising edge
        IOPC_BSRR = (1U << 29);

        TIM3_CNT = 0;
        TIM2_CR1 |= 1U;// enables TIM2
        code &= ~(3U << (6 - (currentCode*2)));
        code |=  (1U << (6 - (currentCode*2)));

        TIM4_CR1 |= 1U;
        pressed = 1;
    } else if (history == 0x00U && pressed) { // falling edge
        IOPC_BSRR = (1U << 13);

        TIM2_CNT = 0; // reset the counter
        TIM2_CR1 &= ~(1U);// disables TIM2
        currentCode = (currentCode == 3) ? 0 : currentCode+1;

        TIM4_CR1 &= ~(1U);
        pressed = 0;
    }

    ticks = (ticks < 7) ? ticks+1 : 0 ;
    history = (IOPA_IDR & 1U) ? history|(1U << (7 - ticks)) : history&~(1U << (7 - ticks)) ;
}

void TIM2_IRQHandler ( void ) {
    TIM2_SR &= ~(1U << 0);
    code &= ~(3U << (6 - (currentCode*2)));
    code |=  (2U << (6 - (currentCode*2)));
}

void addLetter (const char charecter) {
    wordBuffer[currentWordIndex] = charecter;
    currentWordIndex++;
    code = 0;
    currentCode = 0;
}

void buttonUpdate ( void ) {

}

void letters ( void ) {
    //IOPC_BSRR = (1U << 29);
    TIM3_SR &= ~(1U << 0);
    if (code == 0x00U) {
        return;
    } else if (code == 0b01100000U) {
        addLetter('A');
    } else if (code == 0b10010101U) {
        addLetter('B');
    } else if (code == 0b10011001U) {
        addLetter('C');
    } else if (code == 0b10010100U) {
        addLetter('D');
    } else if (code == 0b01000000U) {
        addLetter('E');
    } else if (code == 0b01011001U) {
        addLetter('F');
    } else if (code == 0b10100100U) {
        addLetter('G');
    } else if (code == 0b01010101U) {
        addLetter('H');
    } else if (code == 0b01010000U) {
        addLetter('I');
    } else if (code == 0b01101010U) {
        addLetter('J');
    } else if (code == 0b10011000U) {
        addLetter('K');
    } else if (code == 0b01100101U) {
        addLetter('L');
    } else if (code == 0b10100000U) {
        addLetter('M');
    } else if (code == 0b10010000U) {
        addLetter('N');
    } else if (code == 0b10101000U) {
        addLetter('O');
    } else if (code == 0b01101001U) {
        addLetter('P');
    } else if (code == 0b10100110U) {
        addLetter('Q');
    } else if (code == 0b01100100U) {
        addLetter('R');
    } else if (code == 0b01010100U) {
        addLetter('S');
    } else if (code == 0b10000000U) {
        addLetter('T');
    } else if (code == 0b01011000U) {
        addLetter('U');
    } else if (code == 0b01010110U) {
        addLetter('V');
    } else if (code == 0b01101000U) {
        addLetter('W');
    } else if (code == 0b10010110U) {
        addLetter('X');
    } else if (code == 0b10011010U) {
        addLetter('Y');
    } else if (code == 0b10100101U) {
        addLetter('Z');
    } else if (code == 0b10101010U) {
        addLetter('Z'+1);
    } else if (code == 0b01100110U) {
        wordBuffer[currentWordIndex-1] = (char)('Z'+1);
        currentWordIndex--;
        code = 0;
        currentCode = 0;
    }
}

int main () {
    //refer to RM0008 page 112 on APB2ENR
    RCC_APB2ENR |= 1U;             // enabling AFIO
    RCC_APB2ENR |= (1U << 2);       // enabling IOPA
    RCC_APB2ENR |= (1U << 3);       // enabling IOPB
    RCC_APB2ENR |= (1U << 4);       // enabling IOPC
    
    //refer to RM0008 page 115 on APB1ENR
    RCC_APB1ENR |= (1U << 21U);    // enabling I2C1
    RCC_APB1ENR |= (1U << 0U);    // enabling TIM2
    RCC_APB1ENR |= (1U << 1);    // enabling TIM3
    RCC_APB1ENR |= (1U << 2);    // enabling TIM4

    NVIC_ISER0 |= (1U << 28); // enable TIM2_IRQHandler

    SYST_CVR = 0;
    SYST_RVR = 79999U;
    SYST_CSR |= (1U << 2);
    SYST_CSR |= (1U << 1);
    SYST_CSR |= (1U << 0);
    
    IOPA_CRL    &= ~(0xFU  << 0);
    IOPA_CRL    |=  (0x8U  << 0);

    // the default I2C pins is PB6 as SCK and PB7 as SDA
    //refer to RM0008 page 181 on I2C1 alternate function remapping
    //refer to RM0008 page 171 on configuration register low (GPIOx_CRL) (x=A..G)
    IOPB_CRL    &= ~(0xFFU << 24);  // clear configuration for PB6 and 7
    IOPB_CRL    |=  (0xEEU << 24);  // configure PB6 and 7 as open drain alternate function

    //configure PB8 to AFIO output push/pull
    IOPB_CRH    &= ~(0xFU << 4);  
    IOPB_CRH    |=  (10U << 4); 

    IOPC_CRH    &= ~(0xFU << 20); 
    IOPC_CRH    |=  (0x2U << 20);
    IOPC_BSRR = (1U << 13);

    TIM2_DIER |= 1U; // enable timer update and capture/compare interrupt
    TIM2_ARR  = 0x03E8U; // 1000
    TIM2_PSC  = 2500U;
    TIM2_CR1 |= 1U;
    TIM2_CNT = 0;
    TIM2_CR1 &= ~(1U);
    
    TIM3_ARR  = 7990U;
    TIM3_PSC  = 900U;
    TIM3_SR &= ~(1U << 0);
    TIM3_CR1 |= 1U;// enables TIM3
    
    TIM4_PSC = 7; // 1098 in decimal
    TIM4_ARR = 999; // 65535 in decimal
    TIM4_CCR4 = 500;  // selecting a near 20% duty cycle

    TIM4_CCMR2 = 0x6000;       // CH4: PWM mode 1, no preload
    TIM4_CCER  = 1u << 12;     // enable CH4

    TIM4_CR1 |= (1U);

    TIM4_CR1 &= ~(1U);

    // We didn't configure the system clock, so it will default to HSI
    // which is an internal oscilator of around 8MHz, and we'll configure I2C
    // to work in SM mode in which the SCK is around 100 kHz

    displayInit();

    code = 0;

    for (int i = 0; i < 26; i++) {
        wordBuffer[i] = (char)50;
    }

    while (1) {
        clearDisplay();

        drawRect(0, 0, 127, 63);

        for (int i = 0 ; i < 4; i++) {
            if (code & (1U << 6-(i*2))) {
                fillCircle((i+1)*12, 50, 3);
            } else if (code & (2U << 6-(i*2))) {
                fillRect((i)*12+8, 48, 8, 4);
            }
        }

        for (int i = 0; i < 26; i++) {
            if (((uint8_t)wordBuffer[i]) == 50) continue;
            drawChar(wordBuffer[i], i*7, 5);
        }

        if (TIM3_SR & 1U) {
            letters();
        }

        updateDisplay();
    }
}


void SystemInit ( void ) {}
