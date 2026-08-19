#ifndef USBI2C_PACKET_H
#define USBI2C_PACKET_H

#include <Arduino.h>

#include "protocol.h"


class PacketParser
{
public:

    PacketParser();

    void begin(
        uint8_t* buffer
    );

    void reset();

    bool feed(
        uint8_t data
    );

    const Packet& getPacket() const;

    uint8_t* getPayload();


private:

    Packet packet;

    uint8_t* payloadBuffer;

    uint8_t headerIndex;

    uint16_t payloadIndex;

    uint16_t crcReceived;

    bool packetReady;


    enum State
    {
        WAIT_SOF1,
        WAIT_SOF2,
        READ_HEADER,
        READ_PAYLOAD,
        READ_CRC_LOW,
        READ_CRC_HIGH
    };

    State state;


    bool validateCRC();
};


class PacketBuilder
{
public:

    static uint16_t build(
        Packet& packet,
        uint8_t command,
        uint8_t flags,
        uint16_t sequence,
        const uint8_t* payload,
        uint16_t length
    );
};

#endif
