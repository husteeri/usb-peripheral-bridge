#ifndef USBI2C_PROTOCOL_H
#define USBI2C_PROTOCOL_H

#include <Arduino.h>


#define PROTOCOL_VERSION 1


#define PACKET_SOF_0 0x55
#define PACKET_SOF_1 0xAA


#if defined(__AVR_ATmega2560__)
    #define MAX_PAYLOAD_SIZE 256
#else
    #define MAX_PAYLOAD_SIZE 64
#endif


#define HEADER_SIZE 7
#define CRC_SIZE 2



#define FLAG_RESPONSE 0x01
#define FLAG_EVENT    0x02
#define FLAG_ERROR    0x04



// serial.h
enum class PortType {
    HARDWAREPORT,
    SOFTWAREPORT
};




enum Command : uint8_t
{
    CMD_PING = 0x01,
    CMD_GET_INFO = 0x02,
    CMD_GET_STATS = 0x03,
    CMD_RESET = 0x04,

    CMD_SET_CLOCK = 0x10,
    CMD_RESET_BUS = 0x11,
    CMD_SCAN = 0x12,

    CMD_I2C_WRITE = 0x20,
    CMD_I2C_READ = 0x21,
    CMD_I2C_WRITE_READ = 0x22,


    CMD_SPI_CONFIG    = 0x50,
    CMD_SPI_WRITE     = 0x51,
    CMD_SPI_READ      = 0x52,
    CMD_SPI_TRANSFER  = 0x53,

    CMD_SERIAL_CONFIG    = 0x70,
    CMD_SERIAL_WRITE     = 0x71,
    CMD_SERIAL_READ      = 0x72,
    CMD_SERIAL_TRANSFER  = 0x73


};



enum Status : uint8_t
{
    STATUS_OK = 0,

    STATUS_BUSY,

    STATUS_CRC_ERROR,

    STATUS_BAD_LENGTH,

    STATUS_UNKNOWN_COMMAND,

    STATUS_DEVICE_ERROR,

    STATUS_DEVICE_TIMEOUT
};



struct PacketHeader
{
    uint8_t version;

    uint8_t command;

    uint8_t flags;

    uint16_t sequence;

    uint16_t length;
};



struct Packet
{
    uint8_t sof0;

    uint8_t sof1;


    PacketHeader header;

    uint16_t crc;
};


#endif
