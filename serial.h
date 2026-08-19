#ifndef USBI2C_SERIAL_H
#define USBI2C_SERIAL_H

#include <Arduino.h>
#include <SoftwareSerial.h>

#include "protocol.h"


#define SERIAL_RX_BUFFER_SIZE MAX_PAYLOAD_SIZE


class SerialBridge
{

public:
    SerialBridge() {
    rxHead = 0;
    rxTail = 0;
    RecvTime = 1000*10/9600;
    }


    void begin(Stream& anySerial, PortType anyType);


    bool configure(
        uint32_t baudrate
    );


    bool write(
        const uint8_t* data,
        size_t length
    );


    uint8_t read(
        uint8_t* data,
        uint8_t length
    );

    uint8_t readByteTime();


    uint8_t available();


    void update();


private:

    PortType portType = PortType::HARDWAREPORT;

    Stream* serialPort = nullptr; // pointer for a serial port

    uint32_t baudrate;
    unsigned long RecvTime;     //time it takes for sending/receiving one byte


    uint8_t rxBuffer[
        SERIAL_RX_BUFFER_SIZE
    ];

    volatile uint8_t rxHead;
    volatile uint8_t rxTail;


    void pushRx(
        uint8_t data
    );


    bool popRx(
        uint8_t& data
    );
};

#endif
