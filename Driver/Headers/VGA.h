#include "../../Kernel/Headers/despair_stdint.h"

#define VGA_TEXTMODE        0x13
#define VGA_VIDEOMODE       0x03

#define VGA_TYPE_AHCI       VGA_VENDOR_INTEL

uint8_t VGAhasController(uint8_t DisplayMode);
uint8_t VGAisEnabled(void);
void VGAsetVideoMode(uint8_t DisplayMode);

void VGAprintf(int8_t* String, ...);