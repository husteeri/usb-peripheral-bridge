#include "spi.h"


SPIBridge::SPIBridge()
{
    csPin = SS;

    clockHz = 1000000;

    spiMode = SPI_MODE0;

    bitOrder = MSBFIRST;
}


void SPIBridge::begin()
{
    /*
        For the safety of AVR SPI master mode
        the SS should be OUTPUT.
    */

    pinMode(
        SS,
        OUTPUT
    );

    digitalWrite(
        SS,
        HIGH
    );


    SPI.begin();


    pinMode(
        csPin,
        OUTPUT
    );

    digitalWrite(
        csPin,
        HIGH
    );
}


bool SPIBridge::configure(
    uint8_t cs,
    uint32_t clock,
    uint8_t mode,
    bool lsbFirst
)
{
    if(mode > 3)
        return false;


    /*
        Arduino UNO and MEGA:

        0..13  digital pins
        14..19 analog pins
    */

    if(cs > 19)
        return false;


    if(clock == 0)
        return false;


    csPin = cs;

    clockHz = clock;

    spiMode =
        SPI_MODE0 + mode;

    bitOrder =
        lsbFirst
        ? LSBFIRST
        : MSBFIRST;


    pinMode(
        csPin,
        OUTPUT
    );

    digitalWrite(
        csPin,
        HIGH
    );


    return true;
}


bool SPIBridge::write(
    const uint8_t* data,
    uint8_t length
)
{
    if(length > MAX_PAYLOAD_SIZE)
        return false;


    SPISettings settings(
        clockHz,
        bitOrder,
        spiMode
    );


    SPI.beginTransaction(
        settings
    );


    digitalWrite(
        csPin,
        LOW
    );


    for(uint8_t i = 0;
        i < length;
        i++)
    {
        SPI.transfer(
            data[i]
        );
    }


    digitalWrite(
        csPin,
        HIGH
    );


    SPI.endTransaction();


    return true;
}


bool SPIBridge::read(
    uint8_t* data,
    uint8_t length
)
{
    if(length > MAX_PAYLOAD_SIZE)
        return false;


    SPISettings settings(
        clockHz,
        bitOrder,
        spiMode
    );


    SPI.beginTransaction(
        settings
    );


    digitalWrite(
        csPin,
        LOW
    );


    for(uint8_t i = 0;
        i < length;
        i++)
    {
        data[i] =
            SPI.transfer(0x00);
    }


    digitalWrite(
        csPin,
        HIGH
    );


    SPI.endTransaction();


    return true;
}


bool SPIBridge::transfer(
    uint8_t* data,
    uint8_t length
)
{
    if(length > MAX_PAYLOAD_SIZE)
        return false;


    SPISettings settings(
        clockHz,
        bitOrder,
        spiMode
    );


    SPI.beginTransaction(
        settings
    );


    digitalWrite(
        csPin,
        LOW
    );


    /*
        Full duplex SPI.

        Overwrite the transmitted byte location in-place with the received byte.
        This removes the need for a dedicated RX buffer.
    */

    for(uint8_t i = 0;
        i < length;
        i++)
    {
        data[i] =
            SPI.transfer(
                data[i]
            );
    }


    digitalWrite(
        csPin,
        HIGH
    );


    SPI.endTransaction();


    return true;
}