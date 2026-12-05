#include "ESPFlashUSB.h"
#include <DriverKit/IOUserClient.h>
#include <DriverKit/IOLib.h>
#include <USBDriverKit/USBDriverKit.h>
#include <os/log.h>

kern_return_t IMPL(ESPFlashUSB, Start)
{
    kern_return_t status = Start(provider, SUPERDISPATCH);
    if (status != kIOReturnSuccess) return status;

    auto *usb = OSDynamicCast(IOUSBHostInterface, provider);
    if (!usb) {
        Stop(provider, SUPERDISPATCH);
        return kIOReturnNoDevice;
    }

    status = usb->Open(this, 0, nullptr);
    if (status != kIOReturnSuccess) {
        os_log(OS_LOG_DEFAULT, "ESPFlashUSB: open failed: 0x%x", status);
        Stop(provider, SUPERDISPATCH);
        return status;
    }

    // Serial data interface 1 only. Never open JTAG interface 2.
    IOUSBHostPipe *serialIn = nullptr;
    IOUSBHostPipe *serialOut = nullptr;
    status = usb->CopyPipe(0x81, &serialIn);
    if (status == kIOReturnSuccess && serialIn) {
        status = usb->CopyPipe(0x01, &serialOut);
    }
    const bool ready = status == kIOReturnSuccess && serialIn && serialOut;
    if (serialIn) serialIn->release();
    if (serialOut) serialOut->release();
    usb->Close(this, 0);

    if (!ready) {
        os_log(OS_LOG_DEFAULT, "ESPFlashUSB: expected serial pipes unavailable: 0x%x", status);
        Stop(provider, SUPERDISPATCH);
        return status == kIOReturnSuccess ? kIOReturnNoDevice : status;
    }

    // Register only after successfully opening the interface and finding both pipes.
    // No data was sent; no reset, line state, flash, or register commands are issued.
    os_log(OS_LOG_DEFAULT, "ESPFlashUSB: serial interface probe passed; no data transfers");
    RegisterService();
    return kIOReturnSuccess;
}

kern_return_t IMPL(ESPFlashUSB, NewUserClient)
{
    if (type != 0 || !userClient) return kIOReturnBadArgument;
    *userClient = nullptr;
    IOService *service = nullptr;
    kern_return_t status = Create(this, "UserClientProperties", &service);
    if (status != kIOReturnSuccess || !service) {
        return status == kIOReturnSuccess ? kIOReturnError : status;
    }
    auto *client = OSDynamicCast(IOUserClient, service);
    if (!client) {
        service->release();
        return kIOReturnError;
    }
    *userClient = client;
    return kIOReturnSuccess;
}
