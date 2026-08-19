#ifndef USBI2C_DISPATCHER_H
#define USBI2C_DISPATCHER_H

#include <Arduino.h>
#include "protocol.h"


#include <Wire.h>
#include "spi.h"
#include "serial.h"





class CommandDispatcher
{

public:


    CommandDispatcher() : serialPort(serialPort) {  
        sequence = 0;
        spi.begin();
    };


    void begin(Stream& serial2, PortType anyType);
    /*
        Packet processing

        true:
            finished response

    */
    bool process(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );

    void update();


private:

    uint16_t sequence;
    SPIBridge spi;
    SerialBridge serial;


    Stream* serialPort = nullptr; // Pointer to serial port. Not used in the class locally, only forwarded to SerialBridge object


    void makeStatusResponse(
        uint8_t* buffer,
        Packet& response,
        uint8_t command,
        uint16_t seq,
        Status status
    );


    void cmdPing(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdGetInfo(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSetClock(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdWrite(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdRead(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdWriteRead(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdScan(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );








    void cmdSPIConfig(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSPIWrite(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSPIRead(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSPITransfer(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );







    void cmdSerialConfig(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSerialWrite(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSerialRead(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );


    void cmdSerialTransfer(
        const Packet& request,
        uint8_t* buffer,
        Packet& response
    );

};


#endif
