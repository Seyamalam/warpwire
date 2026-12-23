/* Warpwire macOS USB transport shim.
 *
 * Uses only Apple's IOKit user-space USB interfaces. The shim owns device
 * discovery, interface claiming, endpoint resolution, transfer timeouts, and
 * cancellation behind a small C ABI consumed by Blood. No libusb or libmtp is
 * involved at build time or run time.
 */
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/usb/IOUSBLib.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define WARPWIRE_USB_OK 0u
#define WARPWIRE_USB_ERR_NOT_FOUND 1u
#define WARPWIRE_USB_ERR_IO 2u
#define WARPWIRE_USB_ERR_TIMEOUT 3u
#define WARPWIRE_USB_ERR_STALLED 4u
#define WARPWIRE_USB_ERR_CLOSED 5u
#define WARPWIRE_USB_ERR_NO_MEMORY 6u
#define WARPWIRE_USB_ERR_EXCLUSIVE 7u
#define WARPWIRE_USB_ERR_BAD_ARGUMENT 8u

typedef struct {
    IOUSBDeviceInterface942 **device;
    IOUSBInterfaceInterface942 **interface;
    uint8_t bulk_in_pipe;
    uint8_t bulk_out_pipe;
    uint8_t interrupt_in_pipe;
    uint16_t vendor_id;
    uint16_t product_id;
    uint32_t location_id;
    uint8_t interface_number;
} WarpwireUsb;

static uint32_t map_io_error(IOReturn error) {
    switch (error) {
        case kIOReturnSuccess:
            return WARPWIRE_USB_OK;
        case kIOReturnTimeout:
            return WARPWIRE_USB_ERR_TIMEOUT;
        case kIOUSBPipeStalled:
            return WARPWIRE_USB_ERR_STALLED;
        case kIOReturnExclusiveAccess:
            return WARPWIRE_USB_ERR_EXCLUSIVE;
        case kIOReturnNoDevice:
        case kIOReturnNotOpen:
        case kIOReturnNoResources:
            return WARPWIRE_USB_ERR_CLOSED;
        case kIOReturnBadArgument:
            return WARPWIRE_USB_ERR_BAD_ARGUMENT;
        default:
            return WARPWIRE_USB_ERR_IO;
    }
}

static bool is_mtp_candidate(uint8_t cls, uint8_t subclass, uint8_t protocol) {
    /* Standard PTP/MTP still-image interface. */
    if (cls == 6u && subclass == 1u && protocol == 1u) return true;
    /* Android's MTP gadget function is vendor-specific but uses this triple. */
    if (cls == 255u && subclass == 255u && protocol == 0u) return true;
    return false;
}

typedef struct {
    IOUSBDeviceInterface942 **device;
    io_service_t interface_service;
    uint16_t vendor_id;
    uint16_t product_id;
    uint32_t location_id;
    uint8_t interface_number;
    bool found;
} CandidateScan;

static void release_device(IOUSBDeviceInterface942 **device) {
    if (device != NULL) (*device)->Release(device);
}

static bool scan_device_interfaces(IOUSBDeviceInterface942 **device, CandidateScan *out, uint32_t skip) {
    IOUSBFindInterfaceRequest request;
    request.bInterfaceClass = kIOUSBFindInterfaceDontCare;
    request.bInterfaceSubClass = kIOUSBFindInterfaceDontCare;
    request.bInterfaceProtocol = kIOUSBFindInterfaceDontCare;
    request.bAlternateSetting = kIOUSBFindInterfaceDontCare;

    io_iterator_t interfaces = IO_OBJECT_NULL;
    IOReturn error = (*device)->CreateInterfaceIterator(device, &request, &interfaces);
    if (error != kIOReturnSuccess || interfaces == IO_OBJECT_NULL) return false;

    bool found = false;
    uint32_t seen = 0;
    io_service_t service;
    while ((service = IOIteratorNext(interfaces)) != IO_OBJECT_NULL) {
        IOCFPlugInInterface **plugin = NULL;
        SInt32 score = 0;
        error = IOCreatePlugInInterfaceForService(
            service,
            kIOUSBInterfaceUserClientTypeID,
            kIOCFPlugInInterfaceID,
            &plugin,
            &score
        );
        if (error != kIOReturnSuccess || plugin == NULL) {
            IOObjectRelease(service);
            continue;
        }

        IOUSBInterfaceInterface942 **interface = NULL;
        HRESULT query = (*plugin)->QueryInterface(
            plugin,
            CFUUIDGetUUIDBytes(kIOUSBInterfaceInterfaceID942),
            (LPVOID *)&interface
        );
        (*plugin)->Release(plugin);
        if (query == S_OK && interface != NULL) {
            uint8_t cls = 0;
            uint8_t subclass = 0;
            uint8_t protocol = 0;
            uint8_t number = 0;
            (*interface)->GetInterfaceClass(interface, &cls);
            (*interface)->GetInterfaceSubClass(interface, &subclass);
            (*interface)->GetInterfaceProtocol(interface, &protocol);
            (*interface)->GetInterfaceNumber(interface, &number);
            if (is_mtp_candidate(cls, subclass, protocol)) {
                if (seen >= skip && !found) {
                    UInt16 vendor = 0;
                    UInt16 product = 0;
                    UInt32 location = 0;
                    (*device)->GetDeviceVendor(device, &vendor);
                    (*device)->GetDeviceProduct(device, &product);
                    (*device)->GetLocationID(device, &location);
                    out->device = device;
                    out->interface_service = service;
                    out->vendor_id = vendor;
                    out->product_id = product;
                    out->location_id = location;
                    out->interface_number = number;
                    out->found = true;
                    found = true;
                    /* Ownership of this service passes to the caller. Do not release it here. */
                } else {
                    seen += 1u;
                }
            }
            (*interface)->Release(interface);
        }
        if (!found || service != out->interface_service) IOObjectRelease(service);
        if (found) break;
    }
    IOObjectRelease(interfaces);
    return found;
}

static IOUSBDeviceInterface942 **device_interface_for_service(io_service_t service) {
    IOCFPlugInInterface **plugin = NULL;
    SInt32 score = 0;
    IOReturn error = IOCreatePlugInInterfaceForService(
        service,
        kIOUSBDeviceUserClientTypeID,
        kIOCFPlugInInterfaceID,
        &plugin,
        &score
    );
    if (error != kIOReturnSuccess || plugin == NULL) return NULL;

    IOUSBDeviceInterface942 **device = NULL;
    HRESULT query = (*plugin)->QueryInterface(
        plugin,
        CFUUIDGetUUIDBytes(kIOUSBDeviceInterfaceID942),
        (LPVOID *)&device
    );
    (*plugin)->Release(plugin);
    return query == S_OK ? device : NULL;
}

static uint32_t scan_usb_devices(CandidateScan *out, const char *class_name, uint32_t skip) {
    io_iterator_t devices = IO_OBJECT_NULL;
    kern_return_t kernel_error = IOServiceGetMatchingServices(
        kIOMainPortDefault,
        IOServiceMatching(class_name),
        &devices
    );
    if (kernel_error != KERN_SUCCESS || devices == IO_OBJECT_NULL) return WARPWIRE_USB_ERR_IO;

    uint32_t result = WARPWIRE_USB_ERR_NOT_FOUND;
    io_service_t service;
    while ((service = IOIteratorNext(devices)) != IO_OBJECT_NULL) {
        IOUSBDeviceInterface942 **device = device_interface_for_service(service);
        IOObjectRelease(service);
        if (device == NULL) continue;
        if (scan_device_interfaces(device, out, skip)) {
            /* The candidate keeps one reference to the device interface. */
            result = WARPWIRE_USB_OK;
            break;
        }
        release_device(device);
    }
    IOObjectRelease(devices);
    return result;
}

static uint32_t find_candidate(CandidateScan *out, uint32_t skip) {
    memset(out, 0, sizeof(*out));
    uint32_t result = scan_usb_devices(out, "IOUSBHostDevice", skip);
    if (result == WARPWIRE_USB_OK) return result;
    return scan_usb_devices(out, "IOUSBDevice", skip);
}

static IOUSBInterfaceInterface942 **interface_for_service(io_service_t service) {
    IOCFPlugInInterface **plugin = NULL;
    SInt32 score = 0;
    IOReturn error = IOCreatePlugInInterfaceForService(
        service,
        kIOUSBInterfaceUserClientTypeID,
        kIOCFPlugInInterfaceID,
        &plugin,
        &score
    );
    if (error != kIOReturnSuccess || plugin == NULL) return NULL;

    IOUSBInterfaceInterface942 **interface = NULL;
    HRESULT query = (*plugin)->QueryInterface(
        plugin,
        CFUUIDGetUUIDBytes(kIOUSBInterfaceInterfaceID942),
        (LPVOID *)&interface
    );
    (*plugin)->Release(plugin);
    return query == S_OK ? interface : NULL;
}

static bool resolve_pipes(WarpwireUsb *usb) {
    uint8_t endpoints = 0;
    IOReturn error = (*usb->interface)->GetNumEndpoints(usb->interface, &endpoints);
    if (error != kIOReturnSuccess) return false;

    bool have_in = false;
    bool have_out = false;
    for (uint8_t pipe = 1u; pipe <= endpoints; pipe += 1u) {
        uint8_t direction = 0;
        uint8_t number = 0;
        uint8_t transfer_type = 0;
        uint16_t max_packet = 0;
        uint8_t interval = 0;
        error = (*usb->interface)->GetPipeProperties(
            usb->interface,
            pipe,
            &direction,
            &number,
            &transfer_type,
            &max_packet,
            &interval
        );
        if (error != kIOReturnSuccess) continue;
        if (transfer_type == kUSBBulk && direction == kUSBIn && !have_in) {
            usb->bulk_in_pipe = pipe;
            have_in = true;
        } else if (transfer_type == kUSBBulk && direction == kUSBOut && !have_out) {
            usb->bulk_out_pipe = pipe;
            have_out = true;
        } else if (transfer_type == kUSBInterrupt && direction == kUSBIn && usb->interrupt_in_pipe == 0u) {
            usb->interrupt_in_pipe = pipe;
        }
    }
    return have_in && have_out;
}

uint32_t warpwire_usb_shim_version(void) {
    return 2u;
}

uint32_t warpwire_usb_probe_any(void) {
    CandidateScan candidate;
    uint32_t result = find_candidate(&candidate, 0u);
    if (result == WARPWIRE_USB_OK) {
        release_device(candidate.device);
        IOObjectRelease(candidate.interface_service);
        return 1u;
    }
    return 0u;
}

uint32_t warpwire_usb_open_first(uint64_t *out_handle) {
    if (out_handle == NULL) return WARPWIRE_USB_ERR_BAD_ARGUMENT;
    *out_handle = 0u;

    CandidateScan candidate;
    uint32_t result = find_candidate(&candidate, 0u);
    if (result != WARPWIRE_USB_OK) return result;

    WarpwireUsb *usb = calloc(1u, sizeof(*usb));
    if (usb == NULL) {
        release_device(candidate.device);
        IOObjectRelease(candidate.interface_service);
        return WARPWIRE_USB_ERR_NO_MEMORY;
    }
    usb->device = candidate.device;
    usb->vendor_id = candidate.vendor_id;
    usb->product_id = candidate.product_id;
    usb->location_id = candidate.location_id;
    usb->interface_number = candidate.interface_number;

    usb->interface = interface_for_service(candidate.interface_service);
    IOObjectRelease(candidate.interface_service);
    if (usb->interface == NULL) {
        release_device(usb->device);
        free(usb);
        return WARPWIRE_USB_ERR_IO;
    }

    IOReturn error = (*usb->interface)->USBInterfaceOpen(usb->interface);
    if (error != kIOReturnSuccess || !resolve_pipes(usb)) {
        (*usb->interface)->Release(usb->interface);
        release_device(usb->device);
        free(usb);
        return error == kIOReturnSuccess ? WARPWIRE_USB_ERR_NOT_FOUND : map_io_error(error);
    }

    *out_handle = (uint64_t)(uintptr_t)usb;
    return WARPWIRE_USB_OK;
}

void warpwire_usb_close(uint64_t handle) {
    WarpwireUsb *usb = (WarpwireUsb *)(uintptr_t)handle;
    if (usb == NULL) return;
    if (usb->interface != NULL) {
        (*usb->interface)->USBInterfaceClose(usb->interface);
        (*usb->interface)->Release(usb->interface);
    }
    release_device(usb->device);
    free(usb);
}

uint32_t warpwire_usb_device_info(
    uint64_t handle,
    uint16_t *vendor_id,
    uint16_t *product_id,
    uint32_t *location_id,
    uint8_t *interface_number
) {
    WarpwireUsb *usb = (WarpwireUsb *)(uintptr_t)handle;
    if (usb == NULL || vendor_id == NULL || product_id == NULL || location_id == NULL || interface_number == NULL) {
        return WARPWIRE_USB_ERR_BAD_ARGUMENT;
    }
    *vendor_id = usb->vendor_id;
    *product_id = usb->product_id;
    *location_id = usb->location_id;
    *interface_number = usb->interface_number;
    return WARPWIRE_USB_OK;
}

uint32_t warpwire_usb_write(uint64_t handle, const uint8_t *bytes, size_t length, uint32_t timeout_ms) {
    WarpwireUsb *usb = (WarpwireUsb *)(uintptr_t)handle;
    if (usb == NULL || (bytes == NULL && length != 0u) || length > UINT32_MAX) return WARPWIRE_USB_ERR_BAD_ARGUMENT;
    IOReturn error = (*usb->interface)->WritePipeTO(
        usb->interface,
        usb->bulk_out_pipe,
        (void *)bytes,
        (UInt32)length,
        timeout_ms,
        timeout_ms
    );
    return map_io_error(error);
}

uint32_t warpwire_usb_read(
    uint64_t handle,
    uint8_t *bytes,
    size_t capacity,
    uint64_t *out_length,
    uint32_t timeout_ms
) {
    WarpwireUsb *usb = (WarpwireUsb *)(uintptr_t)handle;
    if (usb == NULL || bytes == NULL || out_length == NULL || capacity == 0u || capacity > UINT32_MAX) {
        return WARPWIRE_USB_ERR_BAD_ARGUMENT;
    }
    UInt32 length = (UInt32)capacity;
    IOReturn error = (*usb->interface)->ReadPipeTO(
        usb->interface,
        usb->bulk_in_pipe,
        bytes,
        &length,
        timeout_ms,
        timeout_ms
    );
    *out_length = length;
    return map_io_error(error);
}

uint32_t warpwire_usb_cancel(uint64_t handle) {
    WarpwireUsb *usb = (WarpwireUsb *)(uintptr_t)handle;
    if (usb == NULL) return WARPWIRE_USB_ERR_BAD_ARGUMENT;
    IOReturn first = (*usb->interface)->AbortPipe(usb->interface, usb->bulk_in_pipe);
    IOReturn second = (*usb->interface)->AbortPipe(usb->interface, usb->bulk_out_pipe);
    return map_io_error(first != kIOReturnSuccess ? first : second);
}
