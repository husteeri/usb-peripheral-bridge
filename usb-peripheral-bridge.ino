#include <Arduino.h>
#include <Wire.h>



#include "protocol.h"
#include "packet.h"
#include "dispatcher.h"
#include "ringbuffer.h"





/*
    USB buffer
*/


uint8_t usbRxMemory[MAX_PAYLOAD_SIZE+11];

uint8_t usbTxMemory[MAX_PAYLOAD_SIZE+11];



RingBuffer usbRx(
    usbRxMemory,
    sizeof(usbRxMemory)
);


RingBuffer usbTx(
    usbTxMemory,
    sizeof(usbTxMemory)
);




PacketParser parser;


CommandDispatcher dispatcher;

uint8_t transactionBuffer[
    MAX_PAYLOAD_SIZE
];



Packet request;

Packet response;



uint16_t sequenceCounter = 0;






//--------------------------------------------------



void setup()
{

    /*
        USB Serial

        In case of UNO this is the hardware UART.
        
    */

    Serial.begin(115200);



    /*
        I2C initialization
    */

    Wire.begin();

#if defined(__AVR_ATmega2560__)
    dispatcher.begin(Serial1, PortType::HARDWAREPORT);
#else
    SoftwareSerial swSerial = new SoftwareSerial(3, 2);
    dispatcher.begin(swSerial, PortType::SOFTWAREPORT);
#endif

    parser.begin(
        transactionBuffer
    );

}



//--------------------------------------------------


void loop()
{

 
    //    1.
    //    loading USB RX into the FIFO
    


    while(Serial.available())
    {

        uint8_t b =
            Serial.read();

        usbRx.push(b);

    }




    
    //    2.
    //    Running the Packet parser
    


    uint8_t b;


    while(
        usbRx.pop(b)
    )
    {

        if(parser.feed(b))
        {

            request =
                parser.getPacket();



            
            //    processing
            


            dispatcher.process(
                request,
                transactionBuffer,
                response
            );



            
            //    sending response
            


            sendPacket(response, 
                transactionBuffer);



            parser.reset();

        }

    }




    
    //    3.
    //    emptying TX FIFO    


    while(
        usbTx.pop(b)
    )
    {

        Serial.write(b);

    }

}



//--------------------------------------------------

void sendPacket(
    const Packet& packet,
        const uint8_t* buffer
)
{

    Serial.write(
        packet.sof0
    );

    Serial.write(
        packet.sof1
    );


    Serial.write(
        packet.header.version
    );

    Serial.write(
        packet.header.command
    );

    Serial.write(
        packet.header.flags
    );


    Serial.write(
        packet.header.sequence & 0xff
    );

    Serial.write(
        packet.header.sequence >> 8
    );


    Serial.write(
        packet.header.length & 0xff
    );

    Serial.write(
        packet.header.length >> 8
    );


    for(uint16_t i=0;
        i<packet.header.length;
        i++)
    {
        Serial.write(
            buffer[i]
        );
    }


    Serial.write(
        packet.crc & 0xff
    );

    Serial.write(
        packet.crc >> 8
    );
}


