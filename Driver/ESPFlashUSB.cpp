#include "ESPFlashUSB.h"
#include <DriverKit/IOUserClient.h>
#include <DriverKit/IOLib.h>
#include <DriverKit/IOBufferMemoryDescriptor.h>
#include <string.h>
#include <USBDriverKit/USBDriverKit.h>
#include <os/log.h>

struct ESPFlashUSB_IVars {
    IOLock *lock;
    IOUSBHostInterface *interface;
    bool busy;
};

bool ESPFlashUSB::init()
{
    if (!IOService::init()) return false;
    ivars = IONewZero(ESPFlashUSB_IVars, 1);
    if (!ivars) return false;
    ivars->lock = IOLockAlloc();
    return ivars->lock != nullptr;
}

void ESPFlashUSB::free()
{
    if (ivars) {
        if (ivars->interface) ivars->interface->release();
        if (ivars->lock) IOLockFree(ivars->lock);
        IOSafeDeleteNULL(ivars, ESPFlashUSB_IVars, 1);
    }
    IOService::free();
}

kern_return_t IMPL(ESPFlashUSB, Stop)
{
    IOLockLock(ivars->lock);
    auto *usb = ivars->interface;
    ivars->interface = nullptr;
    IOLockUnlock(ivars->lock);
    if (usb) usb->release();
    return Stop(provider, SUPERDISPATCH);
}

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
    IOLockLock(ivars->lock);
    usb->retain();
    ivars->interface = usb;
    IOLockUnlock(ivars->lock);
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

// This is the only operation that writes USB bytes. The packet is fixed in
// the driver; the app cannot supply arbitrary commands or flash addresses.
kern_return_t ESPFlashUSB::SyncROM(void *reply, uint32_t *length)
{
    if (!reply || !length || *length != 512) return kIOReturnBadArgument;
    *length = 0;
    IOLockLock(ivars->lock);
    if (!ivars->interface || ivars->busy) {
        IOLockUnlock(ivars->lock);
        return kIOReturnNotReady;
    }
    auto *usb = ivars->interface;
    usb->retain();
    ivars->busy = true;
    IOLockUnlock(ivars->lock);

    IOUSBHostPipe *in = nullptr, *out = nullptr;
    IOBufferMemoryDescriptor *rx = nullptr, *tx = nullptr;
    IOAddressSegment rxRange{}, txRange{};
    uint32_t transferred = 0;
    uint8_t packet[46] = {0xC0, 0, 8, 36, 0, 0, 0, 0, 0, 7, 7, 0x12, 0x20};
    memset(packet + 13, 0x55, 32);
    packet[45] = 0xC0;
    auto *bytes = static_cast<uint8_t *>(reply);

    kern_return_t status = usb->Open(this, 0, nullptr);
    const bool opened = status == kIOReturnSuccess;
    if (opened) {
        do {
            status = usb->CopyPipe(0x81, &in);
            if (status != kIOReturnSuccess || !in) break;
            status = usb->CopyPipe(0x01, &out);
            if (status != kIOReturnSuccess || !out) break;
            status = usb->CreateIOBuffer(kIOMemoryDirectionIn, 64, &rx);
            if (status != kIOReturnSuccess || !rx) break;
            status = usb->CreateIOBuffer(kIOMemoryDirectionOut, sizeof(packet), &tx);
            if (status != kIOReturnSuccess || !tx) break;
            status = rx->GetAddressRange(&rxRange);
            if (status != kIOReturnSuccess || rxRange.length < 64 || !rxRange.address) break;
            status = tx->GetAddressRange(&txRange);
            if (status != kIOReturnSuccess || txRange.length < sizeof(packet) || !txRange.address) break;

            // Drain old input until an idle timeout, with a hard read limit.
            bool idle = false;
            for (unsigned n = 0; n < 16; ++n) {
                transferred = 0;
                status = in->IO(rx, 64, &transferred, 50);
                if (status == kIOReturnTimeout) { idle = true; break; }
                if (status != kIOReturnSuccess) break;
                if (transferred == 0) { idle = true; break; }
            }
            if (!idle) { if (status == kIOReturnSuccess) status = kIOReturnBusy; break; }

            memcpy(reinterpret_cast<void *>(txRange.address), packet, sizeof(packet));
            transferred = 0;
            status = out->IO(tx, sizeof(packet), &transferred, 500);
            if (status != kIOReturnSuccess) break;
            if (transferred != sizeof(packet)) { status = kIOReturnIOError; break; }

            for (unsigned n = 0; n < 8; ++n) {
                transferred = 0;
                status = in->IO(rx, 64, &transferred, n == 0 ? 500 : 100);
                if (transferred > 64) { status = kIOReturnOverrun; break; }
                if (status != kIOReturnSuccess && status != kIOReturnTimeout) break;
                if (transferred) {
                    memcpy(bytes + *length, reinterpret_cast<const void *>(rxRange.address), transferred);
                    *length += transferred;
                }
                if (status == kIOReturnTimeout || !transferred) break;
            }
            if (*length && (status == kIOReturnTimeout || status == kIOReturnSuccess)) {
                status = kIOReturnSuccess;
            }
        } while (false);
        if (status == kIOReturnSuccess && !*length) status = kIOReturnNotReadable;
    }

    if (tx) tx->release();
    if (rx) rx->release();
    if (out) out->release();
    if (in) in->release();
    if (opened) usb->Close(this, 0);
    usb->release();
    IOLockLock(ivars->lock);
    ivars->busy = false;
    IOLockUnlock(ivars->lock);
    return status;
}
