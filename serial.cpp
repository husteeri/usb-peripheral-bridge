#include "serial.h"


void SerialBridge::begin(Stream& anySerial, PortType anyType)
{
    serialPort = &anySerial;
    portType = anyType;
    configure(9600);
}


bool SerialBridge::configure(
    uint32_t newBaudrate
)
{
    if (!serialPort) return false;

    rxHead = 0;
    rxTail = 0;

    RecvTime = 1000*10/newBaudrate;

    if (portType == PortType::HARDWAREPORT) {
        static_cast<HardwareSerial*>(serialPort)->begin(newBaudrate);
        return true;
    } 
    else if (portType == PortType::SOFTWAREPORT) {
        static_cast<SoftwareSerial*>(serialPort)->begin(newBaudrate);
        return true;
    }

    return false;

}


uint8_t SerialBridge::readByteTime(
)
{
    return RecvTime;
}


void SerialBridge::pushRx(
    uint8_t data
)
{
    uint8_t next =
        (rxHead + 1)
        % SERIAL_RX_BUFFER_SIZE;


    /*
        If  buffer is full we discard the new byte.
    */

    if(next == rxTail)
        return;


    rxBuffer[rxHead] =
        data;


    rxHead =
        next;
}

bool SerialBridge::popRx(
    uint8_t& data
)
{
    if(rxHead == rxTail)
        return false;


    data =
        rxBuffer[rxTail];


    rxTail =
        (rxTail + 1)
        % SERIAL_RX_BUFFER_SIZE;


    return true;
}

void SerialBridge::update()
{
    uint8_t i=0;
    while(
        serialPort->available() && (i < 500)
    )
    {
        uint8_t data =
            serialPort->read();

        pushRx(
            data
        );

        i++;
    }
}


uint8_t SerialBridge::available()
{
    if(rxHead >= rxTail)
    {
        return rxHead - rxTail;
    }


    return
        SERIAL_RX_BUFFER_SIZE
        - rxTail
        + rxHead;
}


bool SerialBridge::write(
    const uint8_t* data,
    size_t length
)
{
    if(serialPort->write(
        data,
        length
    ) != length)
    {
        return false;
    }


    return true;
}


uint8_t SerialBridge::read(
    uint8_t* data,
    uint8_t length
)
{
    uint8_t count = 0;

    while(
        (count < length) 
    )
    {
        uint8_t value;


        if(!popRx(value))
            break;


        data[count++] =
            value;

    }
    return count;
}

