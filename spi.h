#ifndef USBI2C_SPI_H
#define USBI2C_SPI_H

#include <Arduino.h>
#include <SPI.h>

#include "protocol.h"


class SPIBridge
{

public:

    SPIBridge();

    void begin();


    bool configure(
        uint8_t cs,
        uint32_t clock,
        uint8_t mode,
        bool lsbFirst
    );


    bool write(
        const uint8_t* data,
        uint8_t length
    );


    bool read(
        uint8_t* data,
        uint8_t length
    );


    bool transfer(
        uint8_t* data,
        uint8_t length
    );


private:

    uint8_t csPin;

    uint32_t clockHz;

    uint8_t spiMode;

    uint8_t bitOrder;

};

#endif