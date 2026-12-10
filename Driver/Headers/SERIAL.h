#include "../../Kernel/Headers/despair_stdint.h"

#define SERIAL_COM1_PORT            0x03F8
#define SERIAL_COM2_PORT            0x02F8
#define SERIAL_COM3_PORT            0x03E8
#define SERIAL_COM4_PORT            0x02E8

#define SERIAL_DATABITCOUNT5    0b00
#define SERIAL_DATABITCOUNT6    0b01
#define SERIAL_DATABITCOUNT7    0b10
#define SERIAL_DATABITCOUNT8    0b11

#define SERIAL_STOPBITCOUNT1    0b0
#define SERIAL_STOPBITCOUNT2    0b1

uint8_t SERIALsetPrimaryCOM(uint16_t COM, uint16_t BaudRate, uint8_t BitCount, uint8_t StopBit);
void SERIALprintf(int8_t* String, ...);