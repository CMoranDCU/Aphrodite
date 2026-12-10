#include "Headers/USB.h"
#include "Headers/PCI.h"
#include "Headers/VGA.h"

#include "../Kernel/Headers/despair_stdlib.h"
#include "../Kernel/Headers/despair_string.h"

#define USB_BAR_ADDRESS1    (uint8_t)0x00
#define USB_BAR_ADDRESS2    (uint8_t)0x04

#define USB_RING_ADDRESS    (size_t)0x500000
#define USB_DEVICE_ADDRESS  (size_t)0x600000

#define XHCI_INTERRUPT_ENABLE_BIT   (1 << 2)
#define XHCI_RUNNING_BIT            (1 << 0)

#define XHCI_STOPPING_WAIT(x)       while(x->CommandRegister & 1 || !(x->StatusRegister & 1))
#define XHCI_RUNNING_WAIT(x)        while(!(x->CommandRegister & 1) || x->StatusRegister & 1)

typedef struct _XHCICapabilitiesDescriptor
{
    uint8_t CapabilitiesLength;
    uint8_t Reserved1;
    uint16_t InterfaceVersion;

    //Structural Params 1
    uint32_t StructuralParams1;
    /*
    uint32_t MaxDeviceSlots:8;
    uint32_t MaxInterrupts:11;
    uint32_t Reserved2:5;
    uint32_t PortCount:8;
    */

    //Structural Params 2
    uint32_t StructuralParams2;
    /*
    uint32_t IST:4;
    uint32_t ERSTMax:4;
    uint32_t Reserved3:13;
    uint32_t MaxScratchpadBuffersUpper:5;
    uint32_t ScratchpadRestore:1;
    uint32_t MaxScratchpadBuffersLower:5;
    */
    //Structural Params 3
    uint32_t StructuralParams3;
    /*
    uint32_t U1DeviceExitLatency:8;
    uint32_t Reserved4:8;
    uint32_t U2DeviceExitLatency:16;
    */

    //Capabilities Params 1
    uint32_t CapabilitiesParameter1;

    uint32_t DoorbellOffset;

    uint32_t RuntimeRegisterSpaceOffset;

    uint32_t CapabilitiesParameter2;
} XHCICapabilitiesDescriptor;

typedef volatile struct _XHCICommandDescriptor2
{
    //USB Command
    uint32_t isRunning:1;
    
    uint32_t HardReset:1;
    uint32_t InterrupterEnable:1;
    uint32_t ErrorEnable:1;

    uint32_t Reserved1:3;

    uint32_t LightReset:1;
    
    uint32_t SaveControllerState:1;
    uint32_t RestoreControllerState:1;
    
    uint32_t EnableWrapEvent:1;
    uint32_t EnableU3MFINDEXStop:1;
    
    uint32_t Reserved2:1;
    
    uint32_t CEMEnable:1;
    
    uint32_t ExtendedTBCEnable:1;
    uint32_t ExtendedTBCStatusEnable:1;
    
    uint32_t VTIOEnable:1;
    
    uint32_t Reserved3:15;

    //USB Status
    uint32_t isHalted:1;
    uint32_t Reserved4:1;

    uint32_t HostSystemError:1;
    
    uint32_t EventInterrupt:1;
    uint32_t hasPortChanged:1;
    
    uint32_t Reserved5:3;

    uint32_t SaveStateStatus:1;
    uint32_t RestoreStateStatus:1;
    uint32_t StateError:1;

    uint32_t isControllerNotReady:1;
    uint32_t HostControllerError:1;

    uint32_t Reserved6:19;

    //Page Size
    uint32_t PageSize;

    uint8_t Reserved69[0x14 - 0x08];

    uint32_t DeviceNotificationControl;
    uint32_t CommandRingControl;

    uint8_t Reserved2412[0x30 - 0x18];

    uint32_t DeviceContextBaseAddressArrayPointer;

    //Configure
    uint32_t TotalDeviceSlotsEnabled:8;
    
    uint32_t U3EntryEnabled:1;
    uint32_t ConfigurationInformationEnabled:1;

    uint32_t Reserved7:22;
} XHCICommandDescriptor2;

typedef volatile struct _XHCICommandDescriptor
{
    uint32_t CommandRegister;
    uint32_t StatusRegister;
    uint32_t PageSizeRegister;
    
    uint32_t Reserved1[2];
    
    uint32_t DeviceNotificationControlRegister;

    uint32_t CommandRingControlRegisterLower;
    uint32_t CommandRingControlRegisterUpper;

    uint32_t Reserved2[4];

    uint32_t DeviceContextBaseAddressArrayPointerRegisterLower;
    uint32_t DeviceContextBaseAddressArrayPointerRegisterUpper;

    uint32_t ConfigureRegister;
} XHCICommandDescriptor;

typedef volatile struct _XHCIPortDescriptor
{
    uint32_t StatusAndControl;
    uint32_t PMStatusAndControl;
    uint32_t LinkInfo;
    uint32_t LPMControlRegister;
} XHCIPortDescriptor;

typedef volatile uint32_t XHCIDoorbellDescriptor;

typedef volatile struct _XHCIDeviceContextDescriptor
{
    uint32_t SlotContext[8];
    uint32_t EndPointContext[31][8];
} XHCIDeviceContextDescriptor;  

typedef volatile struct _XHCITRBDescriptor
{
    uint8_t* DataBufferUpper;
    uint8_t* DataBufferLower;
    uint32_t TRBTransferLength;
    uint32_t TRBType;
} XHCITRBDescriptor;

usb_host USBgetHost()
{
    usb_host Host = { USB_INTERFACE_TYPE_UDEF, NULL, NULL, NULL, NULL, NULL };

    for(uint8_t BusCount = 0; BusCount < PCI_BUS_MAX; BusCount++)
        for(uint8_t DeviceCount = 0; DeviceCount < PCI_DEVICE_MAX; DeviceCount++)
        {
            uint16_t VendorID = PCIcheckVendor(BusCount, DeviceCount);
            if(VendorID == PCI_INVALID_VENDOR) continue;
            
            uint16_t ClassID = PCIcheckClass(BusCount, DeviceCount);
            uint8_t ClassCode = (uint8_t)((ClassID >> 8) & 0xFF);
            uint8_t SubClass = (uint8_t)(ClassID & 0xFF);

            //0x0C Classcode => Serial Bus Controller
            //0x03 SubClass => USB Controller
            if(ClassCode != 0x0C || SubClass != 0x03) continue;

            VGAprintf("Valid Vendor for xHCI - Bus: %d Device: %d \n", BusCount, DeviceCount);

            uint8_t Interface = PCIcheckPROGIF(BusCount, DeviceCount);
            Host.Interface = Interface;

            Host.HostAddress = (uint8_t*)PCIgetBAR(BusCount, DeviceCount, USB_BAR_ADDRESS1);
            Host.HostAddressUpper = (uint8_t*)PCIgetBAR(BusCount, DeviceCount, USB_BAR_ADDRESS2);
            
            uint8_t CapabilitiesSize = *Host.HostAddress;

            Host.Capability = (void*)Host.HostAddress;
            Host.Command = (void*)(Host.HostAddress + CapabilitiesSize);

            Host.Doorbell = (void*)(Host.HostAddress + *((uint32_t*)(Host.HostAddress + 0x14)));
            Host.Runtime =  (void*)(Host.HostAddress + *((uint32_t*)(Host.HostAddress + 0x18)));

            //Enabling Bus Mastering, Memory Access and IO Access
            uint16_t CommandBuffer = PCIgetCommandBuffer(BusCount, DeviceCount);
            CommandBuffer |= 0b111;
            PCIwriteCommandBuffer(BusCount, DeviceCount, CommandBuffer);
            return Host;
        }

    return Host;
}

static uint8_t XHCIrebaseController(XHCICommandDescriptor* Command, size_t DeviceContextAddress, size_t CommandRingAddress)
{
    //Making sure neither are NULL.
    if(!DeviceContextAddress || !CommandRingAddress) return 1;

    //Stopping execution.
    Command->CommandRegister &= ~1;
    XHCI_STOPPING_WAIT(Command);    

    Command->DeviceContextBaseAddressArrayPointerRegisterLower = (DeviceContextAddress & 0xFFFFFF80);
    Command->DeviceContextBaseAddressArrayPointerRegisterUpper = 0;

    memset_s((int8_t*)Command->DeviceContextBaseAddressArrayPointerRegisterLower, 0, 0x400);

    Command->CommandRingControlRegisterLower |= (1 << 1);
    while(Command->CommandRingControlRegisterLower & (1 << 3));

    Command->CommandRingControlRegisterLower = (CommandRingAddress & 0xFFFFFF80);
    Command->CommandRingControlRegisterUpper = 0;

    //Starting execution.
    Command->CommandRegister |= 1;
    XHCI_RUNNING_WAIT(Command);

    if(Command->CommandRingControlRegisterLower != (CommandRingAddress & 0xFFFFFF80) 
    || Command->DeviceContextBaseAddressArrayPointerRegisterLower != (DeviceContextAddress & 0xFFFFFF80)) return 1;
    
    return 0;
}

static void XHCIenableDeviceSlots(XHCICommandDescriptor* Command, XHCICapabilitiesDescriptor* Capabilities)
{
    uint8_t MaxDeviceSlots = (uint8_t)(Capabilities->CapabilitiesParameter1 & 0xFF);
    
    Command->ConfigureRegister &= ~UINT8_MAX;
    while(Command->ConfigureRegister & UINT8_MAX);

    Command->ConfigureRegister |= MaxDeviceSlots;
    while(!(Command->ConfigureRegister & UINT8_MAX));
    return;
}

//TRB Issuing
typedef volatile struct _XHCITRBNOOP
{
    uint32_t Reserved1;
    uint32_t Reserved2;
    uint32_t Reserved3;

    uint32_t Flags;
} XHCITRBNOOP;

void USBqueueCommand(usb_host Host, void* Command, size_t CommandSize)
{
    XHCICommandDescriptor* CommandDescriptor = (XHCICommandDescriptor*)Host.Command;
    int8_t* CommandRing = (int8_t*)CommandDescriptor->CommandRingControlRegisterLower;
    
    memcpy_s(Command, CommandRing, CommandSize);
    return;
}

void USBexecuteCommands(usb_host Host, size_t StreamID)
{
    volatile int32_t* DoorbellLocation = (volatile int32_t*)Host.Doorbell;
    DoorbellLocation[0] = ((StreamID & 0xFFFF) << 16);
    return;
}

void USBtrolling(usb_host Host)
{
    XHCICapabilitiesDescriptor* Cap = (XHCICapabilitiesDescriptor*)Host.Capability;
    VGAprintf("Cap: %x \n", *((uint32_t*)(Host.HostAddress + 4)));

    XHCICommandDescriptor* Command = (XHCICommandDescriptor*)Host.Command;
    if(XHCIrebaseController(Command, USB_DEVICE_ADDRESS, USB_RING_ADDRESS)) return;

    VGAprintf("Context Address: %x, Command Ring Address: %x \n", Command->DeviceContextBaseAddressArrayPointerRegisterLower, Command->CommandRingControlRegisterLower);    
    XHCIPortDescriptor* Ports = (XHCIPortDescriptor*)(Host.Command + 0x0400);

    for(uint32_t x = 0; x < (Command->ConfigureRegister & 0xFF); x++)
    {
        if(!(Ports[x].StatusAndControl & 1)) continue;

        VGAprintf("Device Connected!\n");
        XHCIDeviceContextDescriptor* Context = (XHCIDeviceContextDescriptor*)Command->DeviceContextBaseAddressArrayPointerRegisterLower;
        Context += x;

        VGAprintf("Context Value: %x \n", Context->SlotContext[0]);

        USBqueueCommand(Host, NULL, 0);
        //XHCIDoorbellDescriptor* Doorbell = (XHCIDoorbellDescriptor*)Host.Doorbell; 
        //VGAprintf("Doorbell Value: %x Context Value: %x \n", *Doorbell, Context->LowerLocation);
    }


    return;
}