#include "crc16.h"


uint16_t CRC16::update(
    uint16_t crc,
    uint8_t data
)
{
    crc ^= ((uint16_t)data << 8);

    for (uint8_t i = 0; i < 8; i++)
    {
        if (crc & 0x8000)
        {
            crc = (crc << 1) ^ 0x1021;
        }
        else
        {
            crc <<= 1;
        }
    }

    return crc;
}


uint16_t CRC16::calculate(
    const uint8_t* data,
    uint16_t length
)
{
    uint16_t crc = 0xFFFF;

    while (length--)
    {
        crc = update(crc, *data++);
    }

    return crc;
}
