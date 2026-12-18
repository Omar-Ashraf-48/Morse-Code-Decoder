#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

#define I2C  0x40005400UL
#define I2C_CR1     (*(volatile uint32_t*) I2C)
#define I2C_CR2     (*(volatile uint32_t*) (I2C + 0x04))
#define I2C_DR      (*(volatile uint32_t*) (I2C + 0x10))
#define I2C_SR1     (*(volatile uint32_t*) (I2C + 0x14))
#define I2C_SR2     (*(volatile uint32_t*) (I2C + 0x18))
#define I2C_CCR     (*(volatile uint32_t*) (I2C + 0x1C))
#define I2C_TRISE   (*(volatile uint32_t*) (I2C + 0x20))


void displayInit();
void send (const uint8_t data);
void startCondition (uint8_t address, uint8_t read_write_bit);
void stopCondition ();
void clearDisplay ();
void drawPixel (uint8_t x, uint8_t y);
void updateDisplay ();
void fillRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void drawRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void drawCircle (uint8_t x, uint8_t y, uint8_t r);
void fillCircle (uint8_t x, uint8_t y, uint8_t r);
void drawChar (const char charecter, const uint8_t x, const uint8_t y);

#endif
