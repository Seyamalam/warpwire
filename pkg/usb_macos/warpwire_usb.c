/* Warpwire macOS USB transport shim.
 *
 * This file intentionally uses only Apple system frameworks. It will own IOKit
 * discovery, interface claiming, endpoint resolution, transfer completion, and
 * reset/cancellation behind a small C ABI consumed by Blood.
 */
#include <stdint.h>

uint32_t warpwire_usb_shim_version(void) {
    return 1;
}
