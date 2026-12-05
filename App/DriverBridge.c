#include "DriverBridge.h"
#include <IOKit/IOKitLib.h>
#include <mach/mach.h>

int espflash_probe(uint64_t *version, int32_t *osStatus) {
    if (!version || !osStatus) return 4;
    *version = 0;
    *osStatus = 0;
    io_service_t service = IOServiceGetMatchingService(0,
        IOServiceNameMatching("ESPFlashUSB"));
    if (service == IO_OBJECT_NULL) return 1;

    io_connect_t connection = IO_OBJECT_NULL;
    kern_return_t status = IOServiceOpen(service, mach_task_self_, 0, &connection);
    IOObjectRelease(service);
    *osStatus = status;
    if (status != KERN_SUCCESS || connection == IO_OBJECT_NULL) return 2;

    uint64_t result = 0;
    uint32_t count = 1;
    status = IOConnectCallScalarMethod(connection, 0, NULL, 0, &result, &count);
    IOServiceClose(connection);
    *osStatus = status;
    if (status != KERN_SUCCESS) return 3;
    if (count != 1 || result != 1) return 4;
    *version = result;
    return 0;
}
