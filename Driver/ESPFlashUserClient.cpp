#include "ESPFlashUserClient.h"
#include <DriverKit/IOUserClient.h>
#include <DriverKit/IOLib.h>

// Selector zero reports IPC protocol version only. No USB traffic.
kern_return_t ESPFlashUserClient::ExternalMethod(
    uint64_t selector, IOUserClientMethodArguments *arguments,
    const IOUserClientMethodDispatch *, OSObject *, void *)
{
    if (selector != 0) return kIOReturnUnsupported;
    if (!arguments || arguments->scalarInputCount != 0 ||
        arguments->scalarOutputCount != 1 || !arguments->scalarOutput ||
        arguments->structureInput || arguments->structureInputDescriptor ||
        arguments->structureOutputDescriptor || arguments->structureOutputMaximumSize != 0) {
        return kIOReturnBadArgument;
    }
    arguments->scalarOutput[0] = 1;
    arguments->scalarOutputCount = 1;
    return kIOReturnSuccess;
}
