#include "Headers/CMOS.h"
#include "../Assembly/Assembly.h"

#define CMOS_IOPORT         0x70
#define CMOS_READPORT       0x71

#define CMOS_STATUS_A       0x0A
#define CMOS_STATUS_B       0x0B

#define CMOS_REGISTER_RTC   0x00
#define CMOS_RTC_SIZE       0x0D

#define CMOS_RTC_SECONDS    0x00
#define CMOS_RTC_MINUTES    0x02
#define CMOS_RTC_HOURS      0x04
#define CMOS_RTC_DAY        0x06

#define CMOS_RTC_MONTH      0x08
#define CMOS_RTC_YEAR       0x09

#define CMOS_DEFAULT_YEAR   2000

static uint8_t isUpdating()
{
    ASM_OUTB(CMOS_IOPORT, CMOS_STATUS_A);
    uint8_t Status = ASM_INB(CMOS_READPORT);
    if(Status & (1 << 7)) return 1;
    return 0;
}

uint8_t CMOSgetSecond()
{
    while(isUpdating());

    uint8_t Time = 0;
    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_SECONDS);

    Time = ASM_INB(CMOS_READPORT);
    return (((Time >> 4) * 10) + (Time & 0xF));
}

uint8_t CMOSgetMinute()
{
    while(isUpdating());

    uint8_t Time = 0;
    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_MINUTES);

    Time = ASM_INB(CMOS_READPORT);
    return (((Time >> 4) * 10) + (Time & 0xF));
}

uint8_t CMOSgetHour()
{
    while(isUpdating());

    uint8_t Time = 0;
    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_HOURS);

    Time = ASM_INB(CMOS_READPORT);
    return (((Time >> 4) * 10) + (Time & 0xF));
}

uint32_t CMOSgetTime()
{
    uint32_t Time = 0;

    //Reading Seconds. (Stall until it is done updating.)
    while(isUpdating());

    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_SECONDS);
    Time = (uint32_t)ASM_INB(CMOS_READPORT);
    
    //Reading Minutes.
    while(isUpdating());

    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_MINUTES);
    Time = (uint32_t)(ASM_INB(CMOS_READPORT) << 8);
    
    //Reading Hours.
    while(isUpdating());

    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_HOURS);
    Time = (uint32_t)(ASM_INB(CMOS_READPORT) << 16);

    //Reading Day.
    while(isUpdating());

    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_DAY);
    Time = (uint32_t)(ASM_INB(CMOS_READPORT) << 24);
    
    return Time;
}

uint16_t CMOSgetYear()
{
    uint16_t Year = 0;
    while(isUpdating());

    ASM_OUTB(CMOS_IOPORT, CMOS_RTC_YEAR);
    Year = (uint16_t)ASM_INB(CMOS_READPORT);
    
    return (((Year >> 4) * 10) + (Year & 0xF)) + CMOS_DEFAULT_YEAR;
}