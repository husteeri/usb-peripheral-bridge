# USB Peripheral Bridge Protocol Specification

## 1. Introduction

This project is a versatile USB-to-peripheral bridge developed to streamline desktop hardware testing and prototyping. It enables direct control over 5V and 3.3V logic-level devices—such as I²C, SPI, and UART components—directly from a PC using a custom binary packet protocol. By executing bus configurations and data transactions dynamically through high-level Python scripts, the bridge eliminates the need to constantly recompile and reflash Arduino firmware during device evaluation.

The final version of the bridge was migrated from an Arduino UNO to an Arduino MEGA (ATmega2560). This change was made because 
SoftwareSerial on the UNO did not operate reliably at high baud rates (115200 bps). The Arduino MEGA provides multiple hardware 
UARTs and significantly more RAM, ensuring robust and high-speed serial communications.

The UNO can still be used but only with lower baud rates. The highest recommended speed is 57600.

The bridge currently provides access to:

- I²C
- SPI
- Serial

The PC communicates with the Arduino through the Arduino's USB serial connection. A binary packet protocol is used between the PC and the Arduino.

The protocol is designed around a simple transaction model:

> At most one bridge transaction is active at any given time.

A new command is not started until the previous transaction has completed and its response has been generated.

Example python programs can be found in my other repository: https://github.com/husteeri/python-usb-examples

---

## 2. System Architecture

```text
+-------------------+
|       PC          |
| Python library    |
| Application       |
+---------+---------+
          |
          | USB / Serial
          |
+---------v---------+
|   Arduino UNO     |
|    ATmega328P     |
|                   |
| Packet parser     |
| Command dispatcher|
| Ring buffers      |
+----+---+---+------+
     |   |   |
     |   |   +-------------------------------------+
     |   +-------------------+                     |
     |                       |                     |
    I²C                     SPI                  Serial
     |                       |                     |
     +----------+------------+---------------------+
                |
          Peripheral device
```

The serial peripheral interface is an additional peripheral channel and is subject to the limitations of the software UART implementation used by the UNO.

---

# 3. Packet Format

Every bridge packet begins with a two-byte Start of Frame sequence.

```text
+--------+--------+----------------+----------+----------+
| SOF[0] | SOF[1] | Header         | Payload  | CRC16    |
+--------+--------+----------------+----------+----------+
|  0x55  |  0xAA  | 7 bytes        | variable | 2 bytes  |
+--------+--------+----------------+----------+----------+
```

The SOF is used for stream synchronization and is not included in the CRC calculation.

The packet header is:

```text
+---------+---------+-------+----------+--------+
| Version | Command | Flags | Sequence | Length |
+---------+---------+-------+----------+--------+
| 1 byte  | 1 byte  | 1 byte| 2 bytes  | 2 bytes|
+---------+---------+-------+----------+--------+
```

All multi-byte integer values are transmitted least-significant byte first (little-endian).

---

# 4. Start of Frame

The Start of Frame is:

```text
0x55 0xAA
```

## 4.1 Why 0x55 and 0xAA?

The values were deliberately selected because they have complementary alternating-bit patterns:

```text
0x55 = 01010101
0xAA = 10101010
```

This makes the sequence distinctive in a continuous serial byte stream.

The SOF has several purposes:

1. It allows the packet parser to find packet boundaries.
2. It allows the parser to recover synchronization after corrupted or incomplete data.
3. The alternating bit pattern provides frequent bit transitions.
4. It can be detected using a very small state machine, which is useful on the ATmega328P.

The SOF is a framing mechanism, not an integrity mechanism. Packet integrity is provided by CRC16.

The parser can continuously search for `55 AA`. When the sequence is found, the following byte is interpreted as the beginning of the packet header.

If packet validation fails, the parser returns to SOF-search mode and continues looking for the next valid `55 AA` sequence.

---

# 5. Protocol Version

The first header byte contains the protocol version.

Current value:

```text
PROTOCOL_VERSION = 1
```

The version allows future protocol revisions to be distinguished from the current protocol.

A device should reject or otherwise report packets using an unsupported protocol version.

---

# 6. Commands

The command numbering scheme separates the major functional areas:

```text
0x01 - 0x0F    General
0x10 - 0x1F    Configuration / bus management
0x20 - 0x2F    I²C
0x50 - 0x5F    SPI
0x70 - 0x7F    Serial
```

This leaves unused ranges available for future protocol extensions.


## 6.1 General commands

| Command | Value | Description |
|---|---:|---|
| CMD_PING | `0x01` | Test communication |
| CMD_GET_INFO | `0x02` | Retrieve bridge information |
| CMD_GET_STATS | `0x03` | Reserved/statistics |
| CMD_RESET | `0x04` | Reserved/reset |

## 6.2 Bus configuration and I²C commands

| Command | Value | Description |
|---|---:|---|
| CMD_SET_CLOCK | `0x10` | Configure I²C clock |
| CMD_RESET_BUS | `0x11` | Reset I²C bus |
| CMD_SCAN | `0x12` | Scan I²C addresses |
| CMD_I2C_WRITE | `0x20` | I²C write |
| CMD_I2C_READ | `0x21` | I²C read |
| CMD_I2C_WRITE_READ | `0x22` | Combined I²C write/read |

## 6.3 SPI commands

| Command | Value | Description |
|---|---:|---|
| CMD_SPI_CONFIG | `0x50` | Configure SPI |
| CMD_SPI_WRITE | `0x51` | SPI write |
| CMD_SPI_READ | `0x52` | SPI read |
| CMD_SPI_TRANSFER | `0x53` | SPI full-duplex transfer |

## 6.4 Serial commands

| Command | Value | Description |
|---|---:|---|
| CMD_SERIAL_CONFIG | `0x70` | Configure serial interface |
| CMD_SERIAL_WRITE | `0x71` | Write serial data |
| CMD_SERIAL_READ | `0x72` | Read serial data |
| CMD_SERIAL_TRANSFER | `0x73` | Serial transaction |

---

# 7. Flags

The packet flags field currently defines:

```text
FLAG_RESPONSE = 0x01
FLAG_EVENT    = 0x02
FLAG_ERROR    = 0x04
```

- `FLAG_RESPONSE`: response to a command sent by the PC.
- `FLAG_EVENT`: reserved for asynchronous event packets.
- `FLAG_ERROR`: indicates an error condition.

---

# 8. Sequence Number

The sequence field is a 16-bit transaction identifier.

The PC assigns a sequence number to each command. The Arduino copies it into the corresponding response.

Example:

```text
Request:
sequence = 0x1234

Response:
sequence = 0x1234
```

This allows the PC to associate a response with the command that generated it.

---

# 9. Payload Length

The `Length` field specifies the number of bytes in the payload.

The current implementation uses:

```text
MAX_PAYLOAD_SIZE = 64
```

The payload is therefore limited to 64 bytes in the current UNO implementation.

The architecture can be extended to larger buffers. However, the ATmega328P has only 2048 bytes of SRAM, so increasing packet buffers has a direct impact on application memory.

The implementation uses shared buffering to avoid allocating a full payload buffer for every `Packet` object.

---

# 10. CRC16

Each packet ends with a two-byte CRC16 value.

The CRC is calculated over:

```text
Header + Payload
```

The SOF is not included.

```text
55 AA | Header | Payload | CRC16
       <---------------->
          CRC input
```

The CRC allows the receiver to detect corruption of packet contents.

Both the Arduino and Python implementations must use the same CRC16 algorithm and byte ordering.

A CRC mismatch causes the packet to be rejected.

---

# 11. Transaction Model

The bridge uses a serialized transaction model.

Only one bridge transaction may be active at any time.

```text
PC
 |
 | Request
 v
Arduino
 |
 | Parse
 | Validate
 | Execute transaction
 | Build response
 |
 v
PC
```

The Arduino must finish the active transaction before another command is executed.

This simplifies buffer management, peripheral bus ownership, error handling, and response matching.

A long I²C, SPI or serial operation temporarily blocks other bridge commands.

---

# 12. I²C Interface

The I²C interface uses the Arduino hardware TWI peripheral through the Arduino `Wire` library.

| Signal | Arduino MEGA | Arduino UNO |
|---|---:|---:|
| SDA | D20 | A4 |
| SCL | D21 | A5 |

The bridge operates as an I²C master.

Supported operations include:

- write
- read
- combined write/read
- bus scanning
- clock configuration
- bus reset

The I²C bus requires appropriate pull-up resistors on SDA and SCL.

## 12.1 I²C clock

The PC can configure the I²C clock using `CMD_SET_CLOCK`.

The actual maximum transfer size is affected by the Arduino `Wire` implementation and by the buffering available in the current firmware.

---

# 13. SPI Interface (These commands are not tested, I have no SPI device available.)

The SPI interface uses the Arduino hardware SPI peripheral. 



| Signal | ATmega328P | Arduino MEGA/UNO |
|---|---:|---:|
| MOSI | PB3 | D11 |
| MISO | PB4 | D12 |
| SCK | PB5 | D13 |
| SS | PB2 | D10 |

The bridge operates as an SPI master.

Supported operations include:

- SPI configuration
- write
- read
- full-duplex transfer

The SPI transaction is executed atomically from the bridge perspective: the PC sends one command, the Arduino performs the complete SPI operation, and then the response is returned.

---

# 14. Serial Interface

| Signal | ATmega328P | Arduino UNO | Arduino MEGA |
|---|---:|---:|---:|
| TX | PD2 | D2 | D18 |
| RX | PD3 | D3 | D19 |


The Arduino UNO's only hardware UART is connected to the USB interface. Because the hardware UART is already used for communication with the PC, it cannot normally be used simultaneously as the external bridged serial interface. The current serial subsystem therefore uses a software-controlled serial interface. This introduces limitations compared with hardware UARTs, particularly for high-speed and full-duplex communication. The intended use includes 115200 baud, but applications requiring reliable high-speed full-duplex serial communication should preferably use a microcontroller with additional hardware UART peripherals.

---

# 15. I²C Commands

## 15.1 I²C Set clock

`CMD_SET_CLOCK`

Request payload:

```text
byte 0-3: Desired bitrate in uint32_t format, directly used by Wire.setClock()
```

The Arduino performs the corresponding `Wire` libraty function.

The response contains the resulting status code.


## 15.1 I²C Write

`CMD_I2C_WRITE`

Request payload:

```text
byte 0: I²C address
byte 1: stop flag
byte 2: data length
byte 3...: data
```

The Arduino performs the corresponding `Wire` write transaction.

The response contains the resulting status code.

## 15.2 I²C Read

`CMD_I2C_READ`

Request payload:

```text
byte 0: I²C address
byte 1: requested length
byte 2: stop flag
```

Response payload:

```text
byte 0: status
byte 1...: received data
```

## 15.3 I²C Write/Read

`CMD_I2C_WRITE_READ`

Request payload:

```text
byte 0: address
byte 1: TX length
byte 2: RX length
byte 3: stop flag
byte 4...: TX data
```

The operation consists of an I²C write followed by a repeated-start/read operation.

This is useful for register-based devices such as EEPROMs and sensors.

## 15.4 I²C Scan

`CMD_SCAN`

The Arduino tests I²C addresses from 1 through 126. Each responding address is placed into the response payload.


## 15.1 I²C Reset bus

`CMD_RESET_BUS`

Not implemented yet. Its function is to bring the internal state machine to the default state in case a transaction got stuck.


---

# 16. SPI Commands

## 16.1 SPI Configuration

`CMD_SPI_CONFIG` configures the SPI peripheral, including parameters such as clock and mode according to the current implementation.

## 16.2 SPI Write

`CMD_SPI_WRITE` transmits a block of bytes to the SPI peripheral.

## 16.3 SPI Read

`CMD_SPI_READ` clocks data from the SPI peripheral and returns the received bytes.

## 16.4 SPI Transfer

`CMD_SPI_TRANSFER` performs a full-duplex SPI transfer.

For every transmitted byte, one received byte is generated by the SPI peripheral.

```text
PC TX:       A1 B2 C3 D4
SPI MOSI:    A1 B2 C3 D4
SPI MISO:    11 22 33 44
PC RX:       11 22 33 44
```

---

# 17. Serial Commands

## 17.1 Serial Configuration

`CMD_SERIAL_CONFIG` configures the serial interface parameters, including baud rate.

The intended use includes communication with external serial devices such as RFID readers.

## 17.2 Serial Write

`CMD_SERIAL_WRITE` transmits a block of bytes to the serial peripheral.

## 17.3 Serial Read

`CMD_SERIAL_READ` reads bytes that have accumulated from the serial peripheral.

## 17.4 Serial Transfer

`CMD_SERIAL_TRANSFER` combines transmission and reception into one bridge operation.

This is useful for request/response protocols where the external device receives a command and then returns a response.

---

# 18. Status Codes

| Status | Value | Description |
|---|---:|---|
| STATUS_OK | `0x00` | Operation successful |
| STATUS_BUSY | `0x01` | Bridge is busy |
| STATUS_CRC_ERROR | `0x02` | CRC validation failed |
| STATUS_BAD_LENGTH | `0x03` | Invalid packet/command length |
| STATUS_UNKNOWN_COMMAND | `0x04` | Unsupported command |
| STATUS_DEVICE_ERROR | `0x05` | Device error |
| STATUS_DEVICE_TIMEOUT | `0x06` | Device timeout |

---

# 19. Response Packets

A response packet uses the same packet structure as a request.

The response has `FLAG_RESPONSE` set.

The response uses the same command identifier and sequence number as the corresponding request.

Example:

```text
Request:
    CMD_PING
    sequence = 42

Response:
    CMD_PING
    FLAG_RESPONSE
    sequence = 42
    payload = "OK"
```

---

# 20. Buffering

The bridge must handle different data rates between the PC and peripheral interfaces.

Data arriving from a peripheral can be buffered before transmission to the PC, and data arriving from the PC can be buffered before transmission to a peripheral.

Default transaction buffer size is 256 bytes on Arduino MEGA, and 64 bytes for the Arduino UNO.

The bridge uses shared buffering where possible. Because only one transaction is active at a time, separate full-size buffers for multiple simultaneous packets are unnecessary.

---

# 21. Packet Parser

The packet parser is implemented as a stream parser.

It does not assume that a complete packet arrives in one serial read operation. Incoming bytes are processed incrementally.

Conceptually:

```text
SEARCH_SOF
    |
    +-- 55 --> WAIT_SOF_1
                |
                +-- AA --> READ_HEADER
                |
                +-- other --> SEARCH_SOF
```

After the header has been received, the parser knows the payload length and can receive the corresponding payload and CRC.

Once the complete packet has arrived:

1. CRC is calculated.
2. CRC is compared with the received CRC.
3. The packet is accepted or rejected.
4. A valid command is passed to the dispatcher.

This allows recovery from partial packets and communication errors.

---

# 22. Memory Considerations on different Arduino boards

The Arduino MEGA provides:

```text
Flash:  256 KB
SRAM:   8 KB
EEPROM: 4 KB
```

The Arduino UNO has lower capacity:

```text
Flash:  32 KB
SRAM:   2 KB
EEPROM: 1 KB

```


The most significant limitation for large bridge transactions is SRAM.

Increasing maximum payload size therefore requires careful consideration of:

- packet buffers,
- ring buffers,
- local variables,
- Arduino library buffers,
- peripheral-specific buffers,
- stack usage.

The bridge uses a shared transaction buffer where possible.

Because only one transaction is active at a time, multiple simultaneous full-size packet buffers are unnecessary.

---

# 23. Error Handling

Errors can occur at several levels.

### Transport and framing errors

- invalid SOF
- incomplete packet
- invalid length
- CRC mismatch

### Protocol errors

- unsupported command
- invalid command payload
- unsupported protocol version

### Peripheral errors

- I²C device did not acknowledge
- I²C transaction error
- SPI configuration error
- serial interface error

The bridge should report errors using the protocol status mechanism whenever a response can be generated.

---

# 24. Example Transaction

A simple PING transaction illustrates the complete protocol.

The PC sends:

```text
55 AA
01
01
00
01 00
00 00
BB 7A
```

Conceptually:

```text
SOF       = 55 AA
Version   = 01
Command   = 01
Flags     = 00
Sequence  = 0001
Length    = 0000
CRC16     = 7ABB
```

The Arduino parses the packet, dispatches `CMD_PING`, and generates a response.

The response payload is:

```text
4F 4B
```

which is ASCII:

```text
OK
```

---

# 25. Design Goals

The protocol was designed specifically for the constraints of the Arduino UNO.

The main goals are:

- simple implementation,
- low SRAM consumption,
- deterministic transaction handling,
- robust stream synchronization,
- CRC-based error detection,
- support for multiple peripheral buses,
- simple PC-side implementation,
- easy debugging using a serial monitor,
- ability to extend the command set in future versions.

The protocol intentionally avoids unnecessary complexity such as multiple simultaneous outstanding transactions.

---

# 26. Future Extensions

Support for cheap blue chip modules.

The command ranges leave room for future additions. Potential extensions include:

- additional SPI chip-select handling,
- additional serial interfaces on other Arduino platforms,
- asynchronous events,
- bridge statistics,
- bus recovery commands,
- larger transfer sizes on MCUs with more RAM,
- support for hardware UARTs,
- additional peripheral buses.

