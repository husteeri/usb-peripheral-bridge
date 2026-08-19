#include "dispatcher.h"

#include "packet.h"


void CommandDispatcher::begin(Stream& anySerial, PortType anyType) 
{
    spi.begin();
    serial.begin(anySerial, anyType);
}


bool CommandDispatcher::process(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    switch(request.header.command)
    {

        case CMD_PING:

            cmdPing(
                request,
                buffer,
                response
            );

        break;



        case CMD_GET_INFO:

            cmdGetInfo(
                request,
                buffer,
                response
            );

        break;



        // ------------ I2C ------------ 

        case CMD_SET_CLOCK:

            cmdSetClock(
                request,
                buffer,
                response
            );

        break;



        case CMD_I2C_WRITE:

            cmdWrite(
                request,
                buffer,
                response
            );

        break;



        case CMD_I2C_READ:

            cmdRead(
                request,
                buffer,
                response
            );

        break;



        case CMD_I2C_WRITE_READ:

            cmdWriteRead(
                request,
                buffer,
                response
            );

        break;



        case CMD_SCAN:

            cmdScan(
                request,
                buffer,
                response
            );

        break;


        // ------------ SPI ------------ 

        case CMD_SPI_CONFIG:

            cmdSPIConfig(
                request,
                buffer,
                response
            );

        break;


        case CMD_SPI_WRITE:

            cmdSPIWrite(
                request,
                buffer,
                response
            );

        break;


        case CMD_SPI_READ:

            cmdSPIRead(
                request,
                buffer,
                response
            );

        break;


        case CMD_SPI_TRANSFER:

            cmdSPITransfer(
                request,
                buffer,
                response
            );

        break;


        // ------------ SoftwareSerial ------------ 
        case CMD_SERIAL_CONFIG:

            cmdSerialConfig(
                request,
                buffer,
                response
            );

        break;


        case CMD_SERIAL_WRITE:

            cmdSerialWrite(
                request,
                buffer,
                response
            );

        break;


        case CMD_SERIAL_READ:

            cmdSerialRead(
                request,
                buffer,
                response
            );

        break;


        case CMD_SERIAL_TRANSFER:

            cmdSerialTransfer(
                request,
                buffer,
                response
            );

        break;


        default:

            makeStatusResponse(
                buffer,
                response,
                request.header.command,
                request.header.sequence,
                STATUS_UNKNOWN_COMMAND
            );

        break;

    }


    return true;
}






void CommandDispatcher::makeStatusResponse(
    uint8_t* buffer,
    Packet& response,
    uint8_t command,
    uint16_t seq,
    Status status
)
{

    buffer[0] = status;


    PacketBuilder::build(
        response,
        command,
        FLAG_RESPONSE,
        seq,
        buffer,
        1
    );

}






void CommandDispatcher::cmdPing(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    buffer[0]='O';
    buffer[1]='K';


    PacketBuilder::build(
        response,
        CMD_PING,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        2
    );

}






void CommandDispatcher::cmdGetInfo(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    uint8_t index=0;


    buffer[index++] = PROTOCOL_VERSION;


    buffer[index++] = MAX_PAYLOAD_SIZE;


    /*
        Feature flag:

        bit0 master
        bit1 scan
    */


    buffer[index++] =
        0x03;



    /*
        Wire buffer size on AVR
    */

    buffer[index++] =
        32;




    /*
        MCU azonosító
    */

    buffer[index++] =
        'A';

    buffer[index++] =
        'V';

    buffer[index++] =
        'R';

        



    PacketBuilder::build(
        response,
        CMD_GET_INFO,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        index
    );

}





// ------------ I2C ------------ 

void CommandDispatcher::cmdSetClock(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    if(request.header.length != 4)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SET_CLOCK,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }



    uint32_t clock =
        buffer[0]
        |
        ((uint32_t)buffer[1]<<8)
        |
        ((uint32_t)buffer[2]<<16)
        |
        ((uint32_t)buffer[3]<<24);



    Wire.setClock(clock);



    makeStatusResponse(
        buffer,
        response,
        CMD_SET_CLOCK,
        request.header.sequence,
        STATUS_OK
    );

}


void CommandDispatcher::cmdWrite(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    if(request.header.length < 3)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_I2C_WRITE,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }



    uint8_t address = buffer[0];

    uint8_t stop =        buffer[1];

    uint8_t len =        buffer[2];

    if(len > 32 ||
       len + 3 != request.header.length)
    {

        makeStatusResponse(
            buffer,
            response,
            CMD_I2C_WRITE,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }




    Wire.beginTransmission(address);



    for(uint8_t i=0;i<len;i++)
    {
        Wire.write(
            buffer[3+i]
        );
    }



    uint8_t result =
        Wire.endTransmission(stop);



    makeStatusResponse(
        buffer,
        response,
        CMD_I2C_WRITE,
        request.header.sequence,
        (Status)result
    );

}


void CommandDispatcher::cmdRead(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    /*
        Payload:

        byte 0:
            address

        byte 1:
            length

        byte 2:
            stop
    */


    if(request.header.length != 3)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_I2C_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }



    uint8_t address =
        buffer[0];


    uint8_t length =
        buffer[1];


    uint8_t stop =
        buffer[2];



    /*
        AVR Wire limit
    */

    if(length > 32)
    {
        length = 32;
    }



    uint8_t count =
        Wire.requestFrom(
            address,
            length,

            stop
        );



    uint8_t index = 0;



    /*
        first byte is status
    */

    buffer[index++] =
        STATUS_OK;



    while(Wire.available()
          &&
          index < MAX_PAYLOAD_SIZE)
    {

        buffer[index++] =
            Wire.read();

    }



    PacketBuilder::build(
        response,
        CMD_I2C_READ,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        index
    );

}


void CommandDispatcher::cmdWriteRead(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    /*
        Payload:

        byte 0:
            address

        byte 1:
            tx length

        byte 2:
            rx length

        byte 3:
            stop

        byte 4...
            tx data

    */


    if(request.header.length < 4)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_I2C_WRITE_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }



    uint8_t address =
        buffer[0];


    uint8_t txLength =
        buffer[1];


    uint8_t rxLength =
        buffer[2];


    uint8_t stop =
        buffer[3];



    if(txLength > 32)
        txLength = 32;


    if(rxLength > 32)
        rxLength = 32;



    if(request.header.length !=
       (4 + txLength))
    {

        makeStatusResponse(
            buffer,
            response,
            CMD_I2C_WRITE_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }



    /*
        WRITE part
    */

    Wire.beginTransmission(address);



    for(uint8_t i=0;i<txLength;i++)
    {

        Wire.write(
            buffer[4+i]
        );

    }



    uint8_t result =
        Wire.endTransmission(false);



    if(result != 0)
    {

        makeStatusResponse(
            buffer,
            response,
            CMD_I2C_WRITE_READ,
            request.header.sequence,
            STATUS_DEVICE_ERROR
        );

        return;
    }




    /*
        READ part
    */

    uint8_t received =
        Wire.requestFrom(
            address,
            rxLength,
            stop
        );


    uint8_t index=0;


    buffer[index++] =
        STATUS_OK;



    while(Wire.available()
          &&
          index < MAX_PAYLOAD_SIZE)
    {

        buffer[index++] =
            Wire.read();

    }



    PacketBuilder::build(
        response,
        CMD_I2C_WRITE_READ,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        index
    );

}


void CommandDispatcher::cmdScan(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{

    uint8_t devices[32];

    uint8_t count=0;



    for(uint8_t address=1;
        address<127;
        address++)
    {

        Wire.beginTransmission(address);


        uint8_t error =
            Wire.endTransmission();



        if(error == 0)
        {

            if(count < 32)
            {
                devices[count++] =
                    address;
            }

        }

    }



    PacketBuilder::build(
        response,
        CMD_SCAN,
        FLAG_RESPONSE,
        request.header.sequence,
        devices,
        count
    );

}



// ------------ SPI ------------ 
void CommandDispatcher::cmdSPIConfig(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length != 7)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_CONFIG,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    uint8_t cs =
        buffer[0];


    uint8_t mode =
        buffer[1];


    bool lsbFirst =
        buffer[2] != 0;


    uint32_t clock =
        ((uint32_t)buffer[3])
        |
        ((uint32_t)buffer[4] << 8)
        |
        ((uint32_t)buffer[5] << 16)
        |
        ((uint32_t)buffer[6] << 24);


    bool ok =
        spi.configure(
            cs,
            clock,
            mode,
            lsbFirst
        );


    makeStatusResponse(
        buffer,
        response,
        CMD_SPI_CONFIG,
        request.header.sequence,
        ok
            ? STATUS_OK
            : STATUS_BAD_LENGTH
    );
}


void CommandDispatcher::cmdSPIWrite(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length >
       MAX_PAYLOAD_SIZE)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_WRITE,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    bool ok =
        spi.write(
            buffer,
            request.header.length
        );


    makeStatusResponse(
        buffer,
        response,
        CMD_SPI_WRITE,
        request.header.sequence,
        ok
            ? STATUS_OK
            : STATUS_DEVICE_ERROR
    );
}


void CommandDispatcher::cmdSPIRead(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length != 1)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    uint8_t length =
        buffer[0];


    if(length > MAX_PAYLOAD_SIZE)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    if(!spi.read(
        buffer,
        length
    ))
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_READ,
            request.header.sequence,
            STATUS_DEVICE_ERROR
        );

        return;
    }


    PacketBuilder::build(
        response,
        CMD_SPI_READ,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        length
    );
}


void CommandDispatcher::cmdSPITransfer(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length >
       MAX_PAYLOAD_SIZE)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_TRANSFER,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }



    if(!spi.transfer(
        buffer,
        request.header.length
    ))
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SPI_TRANSFER,
            request.header.sequence,
            STATUS_DEVICE_ERROR
        );

        return;
    }


    PacketBuilder::build(
        response,
        CMD_SPI_TRANSFER,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        request.header.length
    );
}


// ------------ Serial ------------ 

void CommandDispatcher::cmdSerialConfig(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length != 4)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_CONFIG,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }

    uint32_t baudrate =
        ((uint32_t)buffer[0])
        |
        ((uint32_t)buffer[1] << 8)
        |
        ((uint32_t)buffer[2] << 16)
        |
        ((uint32_t)buffer[3] << 24);


    bool ok =
        serial.configure(
            baudrate
        );



    makeStatusResponse(
        buffer,
        response,
        CMD_SERIAL_CONFIG,
        request.header.sequence,
        ok ? STATUS_OK : STATUS_BAD_LENGTH
    );
}

void CommandDispatcher::cmdSerialWrite(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length >
       MAX_PAYLOAD_SIZE)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_WRITE,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    bool ok =
        serial.write(
            buffer,
            request.header.length
        );

    makeStatusResponse(
        buffer,
        response,
        CMD_SERIAL_WRITE,
        request.header.sequence,
        ok ? STATUS_OK : STATUS_DEVICE_ERROR
    );
}

void CommandDispatcher::cmdSerialRead(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length != 1)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    uint8_t length =
        buffer[0];


    if(length > MAX_PAYLOAD_SIZE)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_READ,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    serial.update();


    uint8_t count =
        serial.read(
            buffer,
            length
        );

    PacketBuilder::build(
        response,
        CMD_SERIAL_READ,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        count
    );
}

void CommandDispatcher::cmdSerialTransfer(
    const Packet& request,
    uint8_t* buffer,
    Packet& response
)
{
    if(request.header.length < 1)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_TRANSFER,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    uint8_t rxLength =
        buffer[0];


    uint8_t txLength =
        request.header.length - 1;


    if(rxLength > MAX_PAYLOAD_SIZE)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_TRANSFER,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    if(txLength > MAX_PAYLOAD_SIZE - 1)
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_TRANSFER,
            request.header.sequence,
            STATUS_BAD_LENGTH
        );

        return;
    }


    /*
        TX
    */

    if(!serial.write(
        &buffer[1],
        txLength
    ))
    {
        makeStatusResponse(
            buffer,
            response,
            CMD_SERIAL_TRANSFER,
            request.header.sequence,
            STATUS_DEVICE_ERROR
        );

        return;
    }


    /*
        Refresh the RX buffer
    */


    /*
        RX
    */
    uint8_t count = 0;
    delay(((txLength < 64) ? txLength : 64) * serial.readByteTime() + 1); //time for emptying the TX buffer (for hardware UART)
    unsigned long startTime = millis();
    while((count < rxLength) && (millis() - startTime < 500)){ 
        delay(serial.readByteTime()+1);
        serial.update();
        count +=
            serial.read(
                buffer,
                (rxLength-count)
            );
    }


    PacketBuilder::build(
        response,
        CMD_SERIAL_TRANSFER,
        FLAG_RESPONSE,
        request.header.sequence,
        buffer,
        count
    );
}

void CommandDispatcher::update()
{
    serial.update();
}


