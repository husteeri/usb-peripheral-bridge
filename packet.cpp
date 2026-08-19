#include "packet.h"

#include "crc16.h"


static uint16_t packetCRC(
    const PacketHeader& h,
    const uint8_t* payload
)
{
    uint16_t crc = 0xFFFF;

    crc = CRC16::update(crc, h.version);
    crc = CRC16::update(crc, h.command);
    crc = CRC16::update(crc, h.flags);

    crc = CRC16::update(crc, (uint8_t)(h.sequence & 0xFF));
    crc = CRC16::update(crc, (uint8_t)(h.sequence >> 8));

    crc = CRC16::update(crc, (uint8_t)(h.length & 0xFF));
    crc = CRC16::update(crc, (uint8_t)(h.length >> 8));

    for (uint16_t i = 0; i < h.length; i++)
    {
        crc = CRC16::update(crc, payload[i]);
    }



    return crc;
}




PacketParser::PacketParser()
{
    payloadBuffer = nullptr;
    reset();
}


void PacketParser::begin(
    uint8_t* buffer
)
{
    payloadBuffer = buffer;

    reset();
}

void PacketParser::reset()
{

    state = WAIT_SOF1;

    headerIndex = 0;

    payloadIndex = 0;

    crcReceived = 0;

    packetReady = false;

}



bool PacketParser::feed(uint8_t data)
{

    switch(state)
    {

        case WAIT_SOF1:
        
            if(data == PACKET_SOF_0)
            {
                state = WAIT_SOF2;
            }

        break;



        case WAIT_SOF2:

            if(data == PACKET_SOF_1)
            {

                packet.sof0 = PACKET_SOF_0;
                packet.sof1 = PACKET_SOF_1;

                headerIndex = 0;

                state = READ_HEADER;

            }
            else
            {
                state = WAIT_SOF1;
            }

        break;



        case READ_HEADER:
        {
            uint8_t* header =
                (uint8_t*)&packet.header;


            header[headerIndex++] = data;

            if(headerIndex >= sizeof(PacketHeader))
            {

                payloadIndex = 0;


                if(packet.header.length >
                   MAX_PAYLOAD_SIZE)
                {
                    reset();
                    break;
                }


                if(packet.header.length == 0)
                {
                    state = READ_CRC_LOW;
                }
                else
                {
                    state = READ_PAYLOAD;
                }

            }

        }
        break;




        case READ_PAYLOAD:
            payloadBuffer[payloadIndex++] = data;

            if(payloadIndex >= packet.header.length)
            {
                state = READ_CRC_LOW;
            }

        break;




        case READ_CRC_LOW:
            crcReceived = data;

            state = READ_CRC_HIGH;

        break;




        case READ_CRC_HIGH:
            crcReceived |=
                ((uint16_t)data << 8);

            if(validateCRC())
            {
                packet.crc = crcReceived;
                packetReady = true;
            }
            else
            {
                reset();
            }
            

        break;

    }

    return packetReady;
}




const Packet& PacketParser::getPacket() const
{
    return packet;
}

uint8_t* PacketParser::getPayload()
{
    return payloadBuffer;
}



bool PacketParser::validateCRC()
{

    uint16_t crc;


    /*
        CRC is on header + payload part
    */


    crc = CRC16::calculate(
        (uint8_t*)&packet.header,
        sizeof(PacketHeader)
    );

    for(uint16_t i = 0;
        i < packet.header.length;
        i++)
    {

        crc =
            CRC16::update(
                crc,
                payloadBuffer[i]
            );

    }

    return crc == crcReceived;

}





uint16_t PacketBuilder::build(
    Packet& packet,
    uint8_t command,
    uint8_t flags,
    uint16_t sequence,
    const uint8_t* payload,
    uint16_t length
)
{

    if(length > MAX_PAYLOAD_SIZE)
    {
        length = MAX_PAYLOAD_SIZE;
    }



    packet.sof0 = PACKET_SOF_0;

    packet.sof1 = PACKET_SOF_1;



    packet.header.version =
        PROTOCOL_VERSION;


    packet.header.command =
        command;


    packet.header.flags =
        flags;


    packet.header.sequence =
        sequence;


    packet.header.length =
        length;


    uint16_t crc =
        CRC16::calculate(
            (uint8_t*)&packet.header,
            sizeof(PacketHeader)
        );



    for(uint16_t i=0;i<length;i++)
    {
        crc =
            CRC16::update(
                crc,
                payload[i]
            );
    }



    packet.crc = crc;



    return
        sizeof(PacketHeader)
        +
        length
        +
        CRC_SIZE;
}
