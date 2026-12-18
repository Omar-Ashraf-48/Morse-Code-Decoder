#include "display.h"

uint8_t frameBuffer[128][8];

const uint8_t font[27][7] = {
    {0x04, 0x0a, 0x11, 0x11, 0x1f, 0x11, 0x11,},   // 0x41, A
    {0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e,},   // 0x42, B
    {0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e,},   // 0x43, C
    {0x1e, 0x09, 0x09, 0x09, 0x09, 0x09, 0x1e,},   // 0x44, D
    {0x1f, 0x10, 0x10, 0x1c, 0x10, 0x10, 0x1f,},   // 0x45, E
    {0x1f, 0x10, 0x10, 0x1f, 0x10, 0x10, 0x10,},   // 0x46, F
    {0x0e, 0x11, 0x10, 0x10, 0x13, 0x11, 0x0f,},   // 0x37, G
    {0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11,},   // 0x48, H
    {0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e,},   // 0x49, I
    {0x1f, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0c,},   // 0x4a, J
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11,},   // 0x4b, K
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f,},   // 0x4c, L
    {0x11, 0x1b, 0x15, 0x11, 0x11, 0x11, 0x11,},   // 0x4d, M
    {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11,},   // 0x4e, N
    {0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e,},   // 0x4f, O
    {0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10,},   // 0x50, P
    {0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d,},   // 0x51, Q
    {0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11,},   // 0x52, R
    {0x0e, 0x11, 0x10, 0x0e, 0x01, 0x11, 0x0e,},   // 0x53, S
    {0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04,},   // 0x54, T
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e,},   // 0x55, U
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04,},   // 0x56, V
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11,},   // 0x57, W
    {0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11,},   // 0x58, X
    {0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04,},   // 0x59, Y
    {0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f,},   // 0x5a, Z
    {0x00, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,}    // 0x5a, Space
};

void displayInit () {
    // refer to RM0008 page:
    // -774 on CR2
    // -781 on CCR
    // -782 on TRISE
    // -772 on CR1
    I2C_CR2      = 0x08U;    // FREQ set, must be the same as APB clock, which is 8MHz default
    I2C_CCR      = 0x28U;    // set CCR, to make around 100kHz clock
    I2C_TRISE    = 0x09U;    // configure maximum rise time
    I2C_CR1     |= 0x01U;    // enable prepheral, this should happen after configuring it

    startCondition(0x3C, 0); // send the START condition and slave address
    send(0x00U); // control byte
    send(0x8DU); // charge pump setting
    send(0x14U); // charge pump enable
    send(0xAFU); // display ON
    send(0xA4U); // takes whats in the RAM
    send(0x20U); // start byte for adressing mode
    send(0x02U); // vertical adressing mode
    send(0x21U); // setting the column pointer
    send(0x00U); // column start pointer
    send(127U); // column end pointer
    send(0xA1U); // remap segments
    send(0xC8U); // remap COM
    send(0x22U); // start byte for page adress
    send(0x00U); // page start
    send(7U); // page end
    startCondition(0x3C, 0);
    send(0x40U); // data byte
}

// For further information on the sending and timing
//refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter
void send (const uint8_t data) {
    //refer to RM0008 page 777 on DR
    I2C_DR = data; // data to send should be loaded into the data register
    
    //refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter and read more about TxE
    while (!(I2C_SR1 & (1U << 7U))) {} // wait for TxE
}

// For further information on the sending and timing
//refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter
void startCondition (uint8_t address, uint8_t read_write_bit) {
    volatile uint32_t temp;

    I2C_CR1 |= (1 << 8U);      // start condition
    while (!(I2C_SR1 & 1U)) {} // wait for the start condition to be sent

    temp = I2C_SR1;

    send((address << 1) | read_write_bit); // send the actual address and R/W# bit (this )
    while (!(I2C_SR1 & 2U)) {}             // wait for ADDR

    //Clear ADDR, it involves a read in SR1 followed by a read in SR2
    temp = I2C_SR1;
    temp = I2C_SR2;

    while (!(I2C_SR1 & (1U << 7U))) {} // wait for TxE
}

// For further information on the sending and timing
//refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter
void stopCondition () {
    while (!(I2C_SR1 & (1U << 2U))) {} // wait for BTF
    I2C_CR1 |= (1 << 9U);              // stop condition
}

void clearDisplay () {
    for (int x = 0; x < 128; x++) {
        for (int y = 0; y < 8; y++) {
            frameBuffer[x][y] = 0x00U;
        }
    }
}


void drawPixel (uint8_t x, uint8_t y) {
    if (x > 127 || x < 0 || y > 63 || y < 0) { return; }
    uint8_t page = y / 8;
    frameBuffer[x][page] |= (1 << (y%8));
}

void updateDisplay () {
    for (uint8_t page = 0; page < 8; page++) {
        //update page address here....
        startCondition(0x3C, 0);
        send(0x00U);
        send(0xB0 | page);
        
        startCondition(0x3C, 0);
        send(0x40U);
        for (uint8_t x = 0; x < 128; x++) {
            send(frameBuffer[x][page]);
        }
    }

    stopCondition();         // send the STOP condition
}

void fillRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for (uint8_t i = 0; i < w; i++) {
        for (uint8_t j = 0; j < h; j++) {
            drawPixel(x+i, y+j);
        }
    }
}

void drawRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for (uint8_t i = 0; i < w; i++) {
        drawPixel(x+i, y);
        drawPixel(x+i, y+h);
    }

    for (uint8_t i = 0; i < h; i++) {
        drawPixel(x, y+i);
        drawPixel(x+w, y+i);
    }

    drawPixel(x+w, y+h);
}

void drawCircle (uint8_t x, uint8_t y, uint8_t r) {
    for (uint8_t i = 0; i < r*2; i++) {
        for (uint8_t j = 0; j < r*2; j++) {
            if ((i*i)+(j*j) < (r*r) + r && (i*i)+(j*j) > (r*r) - r) {
                drawPixel(x+i, y+j);
                drawPixel(x-i, y+j);
                drawPixel(x+i, y-j);
                drawPixel(x-i, y-j);
            }
        }
    }
}

void fillCircle (uint8_t x, uint8_t y, uint8_t r) {
    for (uint8_t i = 0; i < r*2; i++) {
        for (uint8_t j = 0; j < r*2; j++) {
            if ((i*i)+(j*j) < (r*r)) {
                drawPixel(x+i, y+j);
                drawPixel(x-i, y+j);
                drawPixel(x+i, y-j);
                drawPixel(x-i, y-j);
            }
        }
    }
}

void drawChar (const char charecter, const uint8_t x, const uint8_t y) {
    for (int i = 0; i <= 7; i++) {
        for (int j = 0; j < 7; j++) {
            if ((font[((uint8_t)charecter) - 0x41][j] & (1U << i))){
                drawPixel(x+(8-i), y+j);
            }
        }
    }
}
