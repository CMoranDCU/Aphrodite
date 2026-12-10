#include "../../Kernel/Headers/despair_stdint.h"

typedef enum _USBInterfaceType
{
    //USB 1.0
    USB_INTERFACE_TYPE_UHCI = 0x00,
    USB_INTERFACE_TYPE_OHCI = 0x10,

    //USB 2.0
    USB_INTERFACE_TYPE_EHCI = 0x20,
    
    //USB 3.0
    USB_INTERFACE_TYPE_XHCI = 0x30,

    USB_INTERFACE_TYPE_UDEF = 0x80,
} USBInterfaceType;

typedef struct _USBHostDescriptor
{
    uint8_t Interface;
    uint8_t* HostAddress;
    uint8_t* HostAddressUpper;

    void* Capability;
    void* Command;

    void* Doorbell;

    void* Runtime;
} USBHostDescriptor;

typedef USBHostDescriptor usb_host;

usb_host USBgetHost();
void USBtrolling(usb_host Host);