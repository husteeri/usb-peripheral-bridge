#include "ringbuffer.h"



RingBuffer::RingBuffer(
    uint8_t* buffer,
    uint16_t size
)
{

    this->buffer = buffer;

    this->size = size;


    head = 0;

    tail = 0;

}




bool RingBuffer::push(uint8_t value)
{

    uint16_t next =
        (head + 1) % size;


    /*
        Ha a következő pozíció
        utoléri a tail-t,
        akkor tele van.
    */

    if(next == tail)
    {
        return false;
    }



    buffer[head] = value;


    head = next;


    return true;
}




bool RingBuffer::pop(uint8_t& value)
{

    if(head == tail)
    {
        return false;
    }


    value = buffer[tail];


    tail =
        (tail + 1) % size;


    return true;

}





bool RingBuffer::available() const
{
    return head != tail;
}





uint16_t RingBuffer::availableCount() const
{

    if(head >= tail)
    {
        return head - tail;
    }


    return size - tail + head;

}





uint16_t RingBuffer::freeSpace() const
{
    return size - 1 - availableCount();
}





void RingBuffer::clear()
{
    head = 0;
    tail = 0;
}
