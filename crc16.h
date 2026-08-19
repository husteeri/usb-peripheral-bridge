#ifndef USBI2C_CRC16_H
#define USBI2C_CRC16_H

#include <Arduino.h>


class CRC16
{

public:

    static uint16_t calculate(
        const uint8_t* data,
        uint16_t length
    );


    static uint16_t update(
        uint16_t crc,
        uint8_t data
    );

};


#endif
