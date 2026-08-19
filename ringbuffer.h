#ifndef USBI2C_RINGBUFFER_H
#define USBI2C_RINGBUFFER_H

#include <Arduino.h>


/*
    Simple circular buffer.

    Size must always be a power of 2,
    for the speed of modulo operation.
*/


class RingBuffer
{

public:


    RingBuffer(
        uint8_t* buffer,
        uint16_t size
    );


    bool push(uint8_t value);


    bool pop(uint8_t& value);


    bool available() const;


    uint16_t availableCount() const;


    uint16_t freeSpace() const;


    void clear();



private:


    uint8_t* buffer;


    uint16_t size;


    volatile uint16_t head;


    volatile uint16_t tail;


};


#endif
