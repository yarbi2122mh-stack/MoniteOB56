#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <mach-o/loader.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Install all stealth hooks. Safe to call more than once. */
void OB56StealthInit(void);

/* Snapshot the original bytes of the pages covering [address, address+length).
   Call BEFORE writing a patch. Returns false if the registry is full. */
bool OB56StealthRegisterPatch(void *address, size_t length);

/* Snapshot (on first use) and write a patch. Reads of a watched address through
   vm_read / mach_vm_read_overwrite return the original bytes. */
bool OB56StealthApplyPatch(void *address, const void *patch, size_t length);

/* Called periodically: restores hook pointers and watched patches if something
   tried to remove them. Returns the number of hook slots restored. */
int OB56StealthVerify(void);

/* True if the address belongs to this dylib or its shadow buffers. */
bool OB56StealthIsHiddenAddress(uintptr_t address);

/* Unfiltered dyld access for this panel's own address resolution. */
uint32_t OB56RealDyldImageCount(void);
const struct mach_header *OB56RealDyldImageHeader(uint32_t index);
intptr_t OB56RealDyldImageSlide(uint32_t index);

#ifdef __cplusplus
}
#endif
