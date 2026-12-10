#include "../../Kernel/Headers/despair_stdint.h"

void PICinit(uint8_t MasterPIC, uint8_t SlavePIC);

void PICdisable(void);

void PICmaskAll(void);
void PICunmaskAll(void);

void PICmaskIRQ(uint8_t IRQ);
void PICunmaskIRQ(uint8_t IRQ);