#include "ESPFlashUserClient.h"
#include "ESPFlashUSB.h"
#include <DriverKit/IOUserClient.h>
#include <DriverKit/IOLib.h>
#include <DriverKit/OSData.h>

struct ESPFlashUserClient_IVars { ESPFlashUSB *owner; };

bool ESPFlashUserClient::init() {
    if (!IOUserClient::init()) return false;
    ivars = IONewZero(ESPFlashUserClient_IVars, 1);
    return ivars != nullptr;
}
void ESPFlashUserClient::free() {
    if (ivars) {
        if (ivars->owner) ivars->owner->release();
        IOSafeDeleteNULL(ivars, ESPFlashUserClient_IVars, 1);
    }
    IOUserClient::free();
}
kern_return_t IMPL(ESPFlashUserClient, Start) {
    auto status = Start(provider, SUPERDISPATCH);
    if (status != kIOReturnSuccess) return status;
    ivars->owner = OSDynamicCast(ESPFlashUSB, provider);
    if (!ivars->owner) return kIOReturnBadArgument;
    ivars->owner->retain();
    return kIOReturnSuccess;
}

kern_return_t ESPFlashUserClient::ExternalMethod(
    uint64_t selector, IOUserClientMethodArguments *arguments,
    const IOUserClientMethodDispatch *, OSObject *, void *)
{
    if (!arguments || arguments->scalarInputCount != 0 ||
        arguments->structureInput || arguments->structureInputDescriptor ||
        arguments->structureOutputDescriptor) return kIOReturnBadArgument;
    if (selector == 0) {
        if (arguments->scalarOutputCount != 1 || !arguments->scalarOutput ||
            arguments->structureOutputMaximumSize != 0) return kIOReturnBadArgument;
        arguments->scalarOutput[0] = 2;
        arguments->scalarOutputCount = 1;
        return kIOReturnSuccess;
    }
    if (selector != 1) return kIOReturnUnsupported;
    if (arguments->scalarOutputCount != 0 || arguments->structureOutputMaximumSize != 512)
        return kIOReturnBadArgument;
    if (!ivars || !ivars->owner) return kIOReturnNotReady;
    uint8_t reply[512] = {};
    uint32_t length = sizeof(reply);
    auto status = ivars->owner->SyncROM(reply, &length);
    if (status != kIOReturnSuccess) return status;
    if (!length || length > sizeof(reply)) return kIOReturnIOError;
    arguments->structureOutput = OSData::withBytes(reply, length);
    return arguments->structureOutput ? kIOReturnSuccess : kIOReturnNoMemory;
}
