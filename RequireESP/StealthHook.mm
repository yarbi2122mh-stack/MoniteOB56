#import <Foundation/Foundation.h>
#include "StealthHook.h"
#include "../fishhook/fishhook.h"
#include "../Obfuscate.h"

#include <dlfcn.h>
#include <libkern/OSCacheControl.h>
#include <errno.h>
#include <fcntl.h>
#include <mach/mach.h>
#include <mach/message.h>
#include <mach/vm_map.h>
#include <mach/vm_region.h>
#include <mach-o/dyld.h>
#include <mach-o/dyld_images.h>
#include <mach-o/loader.h>
#include <os/lock.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/sysctl.h>
#include <unistd.h>

// iOS SDK headers omit this KERN_PROC subtype even though XNU defines it (60).
#ifndef KERN_PROC_IMAGE
#define KERN_PROC_IMAGE 60
#endif

namespace {

constexpr int kMaxRegions = 24;
constexpr size_t kSysctlScratchSize = 128 * 1024;

struct Region {
    uintptr_t base = 0;
    size_t size = 0;
    uint8_t *original = nullptr;
    uint8_t *patched = nullptr;
    bool used = false;
};

Region g_regions[kMaxRegions];
os_unfair_lock g_regLock = OS_UNFAIR_LOCK_INIT;
thread_local int t_inStealth = 0;

uint8_t *g_sysctlScratch = nullptr;
uint32_t g_hiddenIndex = UINT32_MAX;
uintptr_t g_selfStart = 0;
uintptr_t g_selfEnd = 0;
uint8_t g_selfUUID[16] = {};
bool g_hasSelfUUID = false;
struct dyld_all_image_infos *g_allImageInfos = nullptr;
bool g_infosSanitized = false;
char g_envBuffer[4096];
mach_msg_id_t g_migVmRead = 0, g_migVmReadOverwrite = 0, g_migVmRegion64 = 0;
thread_local int t_migCapture = 0;
thread_local vm_address_t t_reqAddress = 0;
thread_local vm_address_t t_reqDest = 0;

// Original implementations, captured before any rebinding.
uint32_t (*real_dyld_image_count)(void) = nullptr;
const char *(*real_dyld_image_name)(uint32_t) = nullptr;
const struct mach_header *(*real_dyld_image_header)(uint32_t) = nullptr;
intptr_t (*real_dyld_image_slide)(uint32_t) = nullptr;
int (*real_dladdr)(const void *, Dl_info *) = nullptr;
void *(*real_dlsym)(void *, const char *) = nullptr;
void *(*real_dlopen)(const char *, int) = nullptr;
kern_return_t (*real_vm_region)(vm_map_read_t, vm_address_t *, vm_size_t *, vm_region_flavor_t,
                                vm_region_info_t, mach_msg_type_number_t *, mach_port_t *) = nullptr;
kern_return_t (*real_vm_region_64)(vm_map_read_t, vm_address_t *, vm_size_t *, vm_region_flavor_t,
                                   vm_region_info_t, mach_msg_type_number_t *, mach_port_t *) = nullptr;
kern_return_t (*real_vm_region_recurse)(vm_map_read_t, vm_address_t *, vm_size_t *,
                                        natural_t *, vm_region_recurse_info_t,
                                        mach_msg_type_number_t *) = nullptr;
kern_return_t (*real_vm_region_recurse_64)(vm_map_read_t, vm_address_t *, vm_size_t *,
                                           natural_t *, vm_region_recurse_info_t,
                                           mach_msg_type_number_t *) = nullptr;
kern_return_t (*real_vm_read_overwrite)(vm_map_read_t, vm_address_t, vm_size_t,
                                        vm_address_t, vm_size_t *) = nullptr;
kern_return_t (*real_vm_read)(vm_map_read_t, vm_address_t, vm_size_t,
                              vm_offset_t *, mach_msg_type_number_t *) = nullptr;
kern_return_t (*real_vm_copy)(vm_map_t, vm_address_t, vm_size_t, vm_address_t) = nullptr;
kern_return_t (*real_vm_read_list)(vm_map_read_t, vm_read_entry_t, natural_t) = nullptr;
int (*real_mprotect)(void *, size_t, int) = nullptr;
kern_return_t (*real_vm_protect)(vm_map_t, vm_address_t, vm_size_t, boolean_t, vm_prot_t) = nullptr;
FILE *(*real_fopen)(const char *, const char *) = nullptr;
int (*real_open)(const char *, int, ...) = nullptr;
int (*real_access)(const char *, int) = nullptr;
int (*real_sysctl)(int *, u_int, void *, size_t *, void *, size_t) = nullptr;
char *(*real_getenv)(const char *) = nullptr;
char *(*real_secure_getenv)(const char *) = nullptr;
mach_msg_return_t (*real_mach_msg)(mach_msg_header_t *, mach_msg_option_t, mach_msg_size_t,
                                   mach_msg_size_t, mach_port_name_t, mach_msg_timeout_t,
                                   mach_port_name_t) = nullptr;
mach_msg_return_t (*real_mach_msg_overwrite)(mach_msg_header_t *, mach_msg_option_t,
                                             mach_msg_size_t, mach_msg_size_t, mach_port_name_t,
                                             mach_msg_timeout_t, mach_port_name_t,
                                             mach_msg_header_t *, mach_msg_size_t) = nullptr;

template <class Fn>
Fn load_sym(const char *name) {
    return reinterpret_cast<Fn>(dlsym(RTLD_DEFAULT, name));
}

size_t page_size() {
    static size_t cached = 0;
    if (!cached) cached = (size_t)getpagesize();
    return cached ? cached : 16384;
}

bool is_our_dylib_path(const char *path) {
    return path && strstr(path, ENCRYPT("FF_Panel_5656_Monite_OB56_NO_API.dylib")) != nullptr;
}

bool is_our_symbol(const char *sym) {
    if (!sym) return false;
    return strcmp(sym, ENCRYPT("ZZeTgkAiCj")) == 0 ||
           strcmp(sym, ENCRYPT("_ZZeTgkAiCj")) == 0 ||
           strcmp(sym, ENCRYPT("ZZoxr_fj28dj_4ud93")) == 0 ||
           strcmp(sym, ENCRYPT("_ZZoxr_fj28dj_4ud93")) == 0;
}

uint32_t visible_to_real(uint32_t index) {
    if (g_hiddenIndex != UINT32_MAX && index >= g_hiddenIndex) return index + 1;
    return index;
}

void compute_self_range(const struct mach_header *h, intptr_t slide) {
    if (!h || h->magic != MH_MAGIC_64) return;
    const uint8_t *cmd = (const uint8_t *)((const struct mach_header_64 *)h + 1);
    uintptr_t lo = UINTPTR_MAX, hi = 0;
    for (uint32_t i = 0; i < h->ncmds; ++i) {
        const struct load_command *lc = (const struct load_command *)cmd;
        if (lc->cmdsize < sizeof(struct load_command)) break;
        if (lc->cmd == LC_SEGMENT_64 && lc->cmdsize >= sizeof(struct segment_command_64)) {
            const struct segment_command_64 *seg = (const struct segment_command_64 *)lc;
            uintptr_t s = (uintptr_t)slide + (uintptr_t)seg->vmaddr;
            uintptr_t e = s + (uintptr_t)seg->vmsize;
            if (s < lo) lo = s;
            if (e > hi) hi = e;
        }
        cmd += lc->cmdsize;
    }
    if (lo < hi) {
        g_selfStart = lo;
        g_selfEnd = hi;
    }
    cmd = (const uint8_t *)((const struct mach_header_64 *)h + 1);
    for (uint32_t i = 0; i < h->ncmds; ++i) {
        const struct load_command *lc = (const struct load_command *)cmd;
        if (lc->cmdsize < sizeof(struct load_command)) break;
        if (lc->cmd == LC_UUID && lc->cmdsize >= sizeof(struct uuid_command)) {
            memcpy(g_selfUUID, ((const struct uuid_command *)lc)->uuid, 16);
            g_hasSelfUUID = true;
            break;
        }
        cmd += lc->cmdsize;
    }
}

bool write_pages_trusted(uintptr_t dest, const uint8_t *src, size_t len);

// Remove this dylib from dyld's global image table itself so readers using the
// raw _dyld_all_image_infos pointer cannot see it (stub-level hooks alone are
// bypassed by direct table access).
void sanitize_dyld_infos() {
    if (t_inStealth) return;
    struct dyld_all_image_infos *infos = g_allImageInfos;
    if (!infos || !infos->infoArray) return;
    ++t_inStealth;
    uint32_t count = infos->infoArrayCount;
    struct dyld_image_info *arr = const_cast<struct dyld_image_info *>(infos->infoArray);
    if (count > 0 && arr) {
        int32_t found = -1;
        for (uint32_t i = 0; i < count; ++i) {
            if ((g_selfStart && (uintptr_t)arr[i].imageLoadAddress == g_selfStart) ||
                is_our_dylib_path(arr[i].imageFilePath)) {
                found = (int32_t)i;
                break;
            }
        }
        if (found >= 0) {
            uint32_t tail = count - (uint32_t)found - 1;
            bool shifted = (tail == 0) ||
                write_pages_trusted((uintptr_t)&arr[found],
                                    (const uint8_t *)&arr[found + 1],
                                    (size_t)tail * sizeof(struct dyld_image_info));
            if (shifted) {
                uint32_t nc = count - 1;
                write_pages_trusted((uintptr_t)&infos->infoArrayCount,
                                    (const uint8_t *)&nc, sizeof(nc));
                g_infosSanitized = true;
                g_hiddenIndex = UINT32_MAX; // dyld hooks now pass through the sanitized table
            }
        }
    }
    uintptr_t uuidCount = infos->uuidArrayCount;
    struct dyld_uuid_info *uuids = const_cast<struct dyld_uuid_info *>(infos->uuidArray);
    if (g_hasSelfUUID && uuidCount > 0 && uuids) {
        for (uintptr_t i = 0; i < uuidCount; ++i) {
            if ((g_selfStart && (uintptr_t)uuids[i].imageLoadAddress == g_selfStart) ||
                (g_hasSelfUUID && memcmp(uuids[i].imageUUID, g_selfUUID, 16) == 0)) {
                uintptr_t tail = uuidCount - i - 1;
                bool shifted = (tail == 0) ||
                    write_pages_trusted((uintptr_t)&uuids[i],
                                        (const uint8_t *)&uuids[i + 1],
                                        (size_t)tail * sizeof(struct dyld_uuid_info));
                if (shifted) {
                    uintptr_t nc = uuidCount - 1;
                    write_pages_trusted((uintptr_t)&infos->uuidArrayCount,
                                        (const uint8_t *)&nc, sizeof(nc));
                }
                break;
            }
        }
    }
    --t_inStealth;
}

// Learn the exact MIG message IDs used by this iOS version instead of assuming
// hardcoded numbers, then filter raw mach_msg traffic that bypasses vm_* stubs.
void capture_mig_ids() {
    if (!real_mach_msg || !real_vm_read || !real_vm_read_overwrite || !real_vm_region_64) return;
    uintptr_t dummy[2] = { 0, 0 };
    uintptr_t dest[2] = { 0, 0 };
    vm_offset_t out = 0;
    mach_msg_type_number_t cnt = 0;
    vm_size_t outsize = 0;
    vm_address_t region = 0;
    vm_size_t regionSize = 0;
    struct vm_region_basic_info_64 rinfo;
    mach_msg_type_number_t infoCnt = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object = MACH_PORT_NULL;
    ++t_inStealth;
    t_migCapture = 1;
    real_vm_read(mach_task_self(), (vm_address_t)dummy, sizeof(dummy), &out, &cnt);
    t_migCapture = 0;
    if (out && cnt) vm_deallocate(mach_task_self(), out, cnt);
    t_migCapture = 2;
    real_vm_read_overwrite(mach_task_self(), (vm_address_t)dummy, sizeof(dummy),
                           (vm_address_t)dest, &outsize);
    t_migCapture = 0;
    t_migCapture = 3;
    real_vm_region_64(mach_task_self(), &region, &regionSize, VM_REGION_BASIC_INFO_64,
                      (vm_region_info_t)&rinfo, &infoCnt, &object);
    t_migCapture = 0;
    --t_inStealth;
}

bool write_pages_trusted(uintptr_t dest, const uint8_t *src, size_t len) {
    if (!real_vm_protect || !src || !len) return false;
    size_t ps = page_size();
    uintptr_t start = dest & ~(uintptr_t)(ps - 1);
    uintptr_t end = (dest + len + ps - 1) & ~(uintptr_t)(ps - 1);
    vm_prot_t prot = VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY;
    if (real_vm_region_64) {
        struct vm_region_basic_info_64 info;
        mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
        mach_port_t object = MACH_PORT_NULL;
        vm_address_t region = (vm_address_t)start;
        vm_size_t regionSize = 0;
        if (real_vm_region_64(mach_task_self(), &region, &regionSize, VM_REGION_BASIC_INFO_64,
                              (vm_region_info_t)&info, &count, &object) == KERN_SUCCESS) {
            prot = info.protection;
        }
    }
    ++t_inStealth;
    kern_return_t kr = real_vm_protect(mach_task_self(), (vm_address_t)start,
                                       (vm_size_t)(end - start), FALSE,
                                       prot | VM_PROT_WRITE | VM_PROT_COPY);
    if (kr == KERN_SUCCESS) {
        memcpy((void *)dest, src, len);
        sys_icache_invalidate((void *)dest, len);
        real_vm_protect(mach_task_self(), (vm_address_t)start,
                        (vm_size_t)(end - start), FALSE, prot);
    }
    --t_inStealth;
    return kr == KERN_SUCCESS;
}

void scrub_read(uintptr_t source, void *dest, size_t len) {
    if (t_inStealth || !dest || !len) return;
    os_unfair_lock_lock(&g_regLock);
    uintptr_t srcEnd = source + len;
    for (int i = 0; i < kMaxRegions; ++i) {
        const Region &r = g_regions[i];
        if (!r.used) continue;
        uintptr_t s = source > r.base ? source : r.base;
        uintptr_t e = srcEnd < r.base + r.size ? srcEnd : r.base + r.size;
        if (s < e) {
            memcpy((uint8_t *)dest + (s - source), r.original + (s - r.base), e - s);
        }
    }
    os_unfair_lock_unlock(&g_regLock);
}

void reapply_pages(uintptr_t addr, size_t len) {
    if (t_inStealth || !len) return;
    os_unfair_lock_lock(&g_regLock);
    uintptr_t end = addr + len;
    for (int i = 0; i < kMaxRegions; ++i) {
        const Region &r = g_regions[i];
        if (!r.used) continue;
        uintptr_t s = addr > r.base ? addr : r.base;
        uintptr_t e = end < r.base + r.size ? end : r.base + r.size;
        if (s < e) {
            write_pages_trusted(s, r.patched + (s - r.base), e - s);
        }
    }
    os_unfair_lock_unlock(&g_regLock);
}

bool hidden_range_of(uintptr_t address, uintptr_t &start, uintptr_t &end) {
    if (g_selfStart && address >= g_selfStart && address < g_selfEnd) {
        start = g_selfStart;
        end = g_selfEnd;
        return true;
    }
    os_unfair_lock_lock(&g_regLock);
    for (int i = 0; i < kMaxRegions; ++i) {
        const Region &r = g_regions[i];
        if (!r.used) continue;
        uintptr_t o = (uintptr_t)r.original;
        uintptr_t p = (uintptr_t)r.patched;
        if ((address >= o && address < o + r.size) ||
            (address >= p && address < p + r.size)) {
            start = o;
            end = o + r.size;
            os_unfair_lock_unlock(&g_regLock);
            return true;
        }
    }
    os_unfair_lock_unlock(&g_regLock);
    return false;
}

// --- Hooks: dyld image list -------------------------------------------------

uint32_t hook_dyld_image_count(void) {
    uint32_t n = real_dyld_image_count ? real_dyld_image_count() : 0;
    if (g_hiddenIndex != UINT32_MAX && n > 0) return n - 1;
    return n;
}

const char *hook_dyld_image_name(uint32_t index) {
    return real_dyld_image_name ? real_dyld_image_name(visible_to_real(index)) : nullptr;
}

const struct mach_header *hook_dyld_get_image_header(uint32_t index) {
    return real_dyld_image_header ? real_dyld_image_header(visible_to_real(index)) : nullptr;
}

intptr_t hook_dyld_get_image_vmaddr_slide(uint32_t index) {
    return real_dyld_image_slide ? real_dyld_image_slide(visible_to_real(index)) : 0;
}

int hook_dladdr(const void *addr, Dl_info *info) {
    if (!real_dladdr) return 0;
    uintptr_t a = (uintptr_t)addr;
    if (g_selfStart && a >= g_selfStart && a < g_selfEnd) {
        if (info) memset(info, 0, sizeof(*info));
        return 0;
    }
    int ret = real_dladdr(addr, info);
    if (ret && info && is_our_dylib_path(info->dli_fname)) {
        memset(info, 0, sizeof(*info));
        return 0;
    }
    return ret;
}

void *hook_dlsym(void *handle, const char *symbol) {
    if (is_our_symbol(symbol)) return nullptr;
    return real_dlsym ? real_dlsym(handle, symbol) : nullptr;
}

void *hook_dlopen(const char *path, int mode) {
    if (is_our_dylib_path(path)) return nullptr;
    return real_dlopen ? real_dlopen(path, mode) : nullptr;
}

// --- Hooks: memory reads (serve pristine shadow bytes) ----------------------

kern_return_t hook_vm_read_overwrite(vm_map_read_t task, vm_address_t address, vm_size_t size,
                                     vm_address_t data, vm_size_t *outsize) {
    kern_return_t kr = real_vm_read_overwrite
        ? real_vm_read_overwrite(task, address, size, data, outsize)
        : KERN_FAILURE;
    if (kr == KERN_SUCCESS && task == mach_task_self() && outsize) {
        scrub_read((uintptr_t)address, (void *)(uintptr_t)data, (size_t)*outsize);
    }
    return kr;
}

kern_return_t hook_vm_read(vm_map_read_t task, vm_address_t address, vm_size_t size,
                           vm_offset_t *data, mach_msg_type_number_t *dataCnt) {
    kern_return_t kr = real_vm_read
        ? real_vm_read(task, address, size, data, dataCnt)
        : KERN_FAILURE;
    if (kr == KERN_SUCCESS && task == mach_task_self() && data && dataCnt) {
        scrub_read((uintptr_t)address, (void *)(uintptr_t)*data, (size_t)*dataCnt);
    }
    return kr;
}

kern_return_t hook_vm_copy(vm_map_t task, vm_address_t source_address, vm_size_t size,
                           vm_address_t dest_address) {
    kern_return_t kr = real_vm_copy
        ? real_vm_copy(task, source_address, size, dest_address)
        : KERN_FAILURE;
    if (kr == KERN_SUCCESS && task == mach_task_self()) {
        scrub_read((uintptr_t)source_address, (void *)(uintptr_t)dest_address, (size_t)size);
    }
    return kr;
}

kern_return_t hook_vm_read_list(vm_map_read_t task, vm_read_entry_t data_list, natural_t count) {
    kern_return_t kr = real_vm_read_list
        ? real_vm_read_list(task, data_list, count)
        : KERN_FAILURE;
    if (kr == KERN_SUCCESS && task == mach_task_self()) {
        natural_t limit = count < VM_MAP_ENTRY_MAX ? count : VM_MAP_ENTRY_MAX;
        for (natural_t i = 0; i < limit; ++i) {
            scrub_read((uintptr_t)data_list[i].address,
                       (void *)(uintptr_t)data_list[i].address, (size_t)data_list[i].size);
        }
    }
    return kr;
}

// --- Hooks: protection changes (keep watched patches intact) ----------------

int hook_mprotect(void *addr, size_t len, int prot) {
    int ret = real_mprotect ? real_mprotect(addr, len, prot) : -1;
    reapply_pages((uintptr_t)addr, len);
    return ret;
}

kern_return_t hook_vm_protect(vm_map_t task, vm_address_t address, vm_size_t size,
                              boolean_t set_maximum, vm_prot_t new_protection) {
    kern_return_t kr = real_vm_protect
        ? real_vm_protect(task, address, size, set_maximum, new_protection)
        : KERN_FAILURE;
    if (task == mach_task_self()) reapply_pages(address, size);
    return kr;
}

// --- Hooks: VM region enumeration (skip our mappings) -----------------------

kern_return_t hook_vm_region(vm_map_read_t task, vm_address_t *address, vm_size_t *size,
                             vm_region_flavor_t flavor, vm_region_info_t info,
                             mach_msg_type_number_t *infoCnt, mach_port_t *object) {
    if (!real_vm_region) return KERN_FAILURE;
    if (task != mach_task_self() || !address) {
        return real_vm_region(task, address, size, flavor, info, infoCnt, object);
    }
    for (int attempt = 0; attempt < 8; ++attempt) {
        kern_return_t kr = real_vm_region(task, address, size, flavor, info, infoCnt, object);
        if (kr != KERN_SUCCESS) return kr;
        uintptr_t hs, he;
        if (!hidden_range_of((uintptr_t)*address, hs, he)) return kr;
        if (he <= (uintptr_t)*address) return kr;
        *address = (vm_address_t)he;
        if (size) *size = 0;
    }
    return real_vm_region(task, address, size, flavor, info, infoCnt, object);
}

kern_return_t hook_vm_region_64(vm_map_read_t task, vm_address_t *address, vm_size_t *size,
                                vm_region_flavor_t flavor, vm_region_info_t info,
                                mach_msg_type_number_t *infoCnt, mach_port_t *object) {
    if (!real_vm_region_64) return KERN_FAILURE;
    if (task != mach_task_self() || !address) {
        return real_vm_region_64(task, address, size, flavor, info, infoCnt, object);
    }
    for (int attempt = 0; attempt < 8; ++attempt) {
        kern_return_t kr = real_vm_region_64(task, address, size, flavor, info, infoCnt, object);
        if (kr != KERN_SUCCESS) return kr;
        uintptr_t hs, he;
        if (!hidden_range_of((uintptr_t)*address, hs, he)) return kr;
        if (he <= (uintptr_t)*address) return kr;
        *address = (vm_address_t)he;
        if (size) *size = 0;
    }
    return real_vm_region_64(task, address, size, flavor, info, infoCnt, object);
}

template <typename Fn>
kern_return_t filter_region_recurse(vm_map_read_t task, vm_address_t *address, vm_size_t *size,
                                    natural_t *depth, vm_region_recurse_info_t info,
                                    mach_msg_type_number_t *infoCnt, Fn realFn) {
    if (!realFn) return KERN_FAILURE;
    if (task != mach_task_self() || !address) return realFn(task, address, size, depth, info, infoCnt);
    for (int attempt = 0; attempt < 8; ++attempt) {
        kern_return_t kr = realFn(task, address, size, depth, info, infoCnt);
        if (kr != KERN_SUCCESS) return kr;
        uintptr_t hs, he;
        if (!hidden_range_of((uintptr_t)*address, hs, he)) return kr;
        if (he <= (uintptr_t)*address) return kr;
        *address = (vm_address_t)he;
        if (size) *size = 0;
    }
    return realFn(task, address, size, depth, info, infoCnt);
}

kern_return_t hook_vm_region_recurse(vm_map_read_t task, vm_address_t *address, vm_size_t *size,
                                     natural_t *depth, vm_region_recurse_info_t info,
                                     mach_msg_type_number_t *infoCnt) {
    return filter_region_recurse(task, address, size, depth, info, infoCnt, real_vm_region_recurse);
}

kern_return_t hook_vm_region_recurse_64(vm_map_read_t task, vm_address_t *address, vm_size_t *size,
                                        natural_t *depth, vm_region_recurse_info_t info,
                                        mach_msg_type_number_t *infoCnt) {
    return filter_region_recurse(task, address, size, depth, info, infoCnt, real_vm_region_recurse_64);
}

// --- Hooks: environment (hide DYLD_INSERT_LIBRARIES entry) -------------------

bool token_is_ours(const char *p, size_t len) {
    const char *needle = ENCRYPT("FF_Panel_5656_Monite_OB56_NO_API.dylib");
    size_t nlen = strlen(needle);
    if (nlen == 0 || len < nlen) return false;
    for (size_t i = 0; i + nlen <= len; ++i) {
        if (memcmp(p + i, needle, nlen) == 0) return true;
    }
    return false;
}

const char *filtered_env_value(const char *name, const char *value) {
    if (!value || !name) return value;
    bool relevant =
        strcmp(name, ENCRYPT("DYLD_INSERT_LIBRARIES")) == 0 ||
        strcmp(name, ENCRYPT("DYLD_LIBRARY_PATH")) == 0 ||
        strcmp(name, ENCRYPT("LD_INSERT_LIBRARIES")) == 0;
    if (!relevant || !is_our_dylib_path(value)) return value;
    os_unfair_lock_lock(&g_regLock);
    size_t outLen = 0;
    const char *p = value;
    while (*p) {
        const char *end = strchr(p, ':');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (!token_is_ours(p, len) && len > 0) {
            if (outLen + len + 2 < sizeof(g_envBuffer)) {
                if (outLen) g_envBuffer[outLen++] = ':';
                memcpy(g_envBuffer + outLen, p, len);
                outLen += len;
                g_envBuffer[outLen] = '\0';
            }
        }
        if (!end) break;
        p = end + 1;
    }
    g_envBuffer[outLen] = '\0';
    os_unfair_lock_unlock(&g_regLock);
    return g_envBuffer;
}

char *hook_getenv(const char *name) {
    if (!real_getenv) return nullptr;
    return const_cast<char *>(filtered_env_value(name, real_getenv(name)));
}

char *hook_secure_getenv(const char *name) {
    if (!real_secure_getenv) return nullptr;
    return const_cast<char *>(filtered_env_value(name, real_secure_getenv(name)));
}

// --- Hooks: raw MIG mach_msg (bypass vm_* stubs) -----------------------------

void filter_mig_request(mach_msg_header_t *msg, mach_msg_option_t option) {
    if (!msg || !(option & MACH_SEND_MSG)) return;
    mach_msg_id_t id = msg->msgh_id;
    if (t_migCapture == 1) {
        g_migVmRead = id;
        if (sizeof(__Request__vm_read_t) >= offsetof(__Request__vm_read_t, address) + sizeof(vm_address_t))
            t_reqAddress = ((__Request__vm_read_t *)msg)->address;
        t_migCapture = 0;
        return;
    }
    if (t_migCapture == 2) {
        g_migVmReadOverwrite = id;
        if (sizeof(__Request__vm_read_overwrite_t) >= offsetof(__Request__vm_read_overwrite_t, data) + sizeof(vm_address_t)) {
            t_reqAddress = ((__Request__vm_read_overwrite_t *)msg)->address;
            t_reqDest = ((__Request__vm_read_overwrite_t *)msg)->data;
        }
        t_migCapture = 0;
        return;
    }
    if (t_migCapture == 3) {
        g_migVmRegion64 = id;
        t_migCapture = 0;
        return;
    }
    if (msg->msgh_remote_port != mach_task_self()) return;
    if (g_migVmRead && id == g_migVmRead &&
        sizeof(__Request__vm_read_t) >= offsetof(__Request__vm_read_t, address) + sizeof(vm_address_t)) {
        t_reqAddress = ((__Request__vm_read_t *)msg)->address;
    } else if (g_migVmReadOverwrite && id == g_migVmReadOverwrite &&
               sizeof(__Request__vm_read_overwrite_t) >= offsetof(__Request__vm_read_overwrite_t, data) + sizeof(vm_address_t)) {
        t_reqAddress = ((__Request__vm_read_overwrite_t *)msg)->address;
        t_reqDest = ((__Request__vm_read_overwrite_t *)msg)->data;
    }
}

void filter_mig_reply(mach_msg_header_t *reply) {
    if (!reply || t_inStealth) return;
    mach_msg_id_t id = reply->msgh_id;
    if (g_migVmRead && id == g_migVmRead + 100 &&
        sizeof(__Reply__vm_read_t) >= offsetof(__Reply__vm_read_t, dataCnt) + sizeof(mach_msg_type_number_t)) {
        __Reply__vm_read_t *r = (__Reply__vm_read_t *)reply;
        if (r->data.address && r->dataCnt) {
            scrub_read((uintptr_t)t_reqAddress, (void *)(uintptr_t)r->data.address, (size_t)r->dataCnt);
        }
    } else if (g_migVmReadOverwrite && id == g_migVmReadOverwrite + 100 &&
               sizeof(__Reply__vm_read_overwrite_t) >= offsetof(__Reply__vm_read_overwrite_t, outsize) + sizeof(vm_size_t)) {
        __Reply__vm_read_overwrite_t *r = (__Reply__vm_read_overwrite_t *)reply;
        if (r->RetCode == KERN_SUCCESS && t_reqDest && r->outsize) {
            scrub_read((uintptr_t)t_reqAddress, (void *)(uintptr_t)t_reqDest, (size_t)r->outsize);
        }
    } else if (g_migVmRegion64 && id == g_migVmRegion64 + 100 &&
               sizeof(__Reply__vm_region_64_t) >= offsetof(__Reply__vm_region_64_t, address) + sizeof(vm_address_t)) {
        __Reply__vm_region_64_t *r = (__Reply__vm_region_64_t *)reply;
        if (r->address) {
            uintptr_t hs, he;
            if (hidden_range_of((uintptr_t)r->address, hs, he)) r->address = (vm_address_t)he;
        }
    }
}

mach_msg_return_t hook_mach_msg(mach_msg_header_t *msg, mach_msg_option_t option,
                                mach_msg_size_t send_size, mach_msg_size_t rcv_size,
                                mach_port_name_t rcv_name, mach_msg_timeout_t timeout,
                                mach_port_name_t notify) {
    if (!real_mach_msg) return (mach_msg_return_t)KERN_FAILURE;
    filter_mig_request(msg, option);
    mach_msg_return_t kr = real_mach_msg(msg, option, send_size, rcv_size, rcv_name, timeout, notify);
    if (kr == MACH_MSG_SUCCESS && (option & MACH_RCV_MSG)) filter_mig_reply(msg);
    return kr;
}

mach_msg_return_t hook_mach_msg_overwrite(mach_msg_header_t *msg, mach_msg_option_t option,
                                          mach_msg_size_t send_size, mach_msg_size_t rcv_size,
                                          mach_port_name_t rcv_name, mach_msg_timeout_t timeout,
                                          mach_port_name_t notify, mach_msg_header_t *rcv_msg,
                                          mach_msg_size_t rcv_limit) {
    if (!real_mach_msg_overwrite) return (mach_msg_return_t)KERN_FAILURE;
    filter_mig_request(msg, option);
    mach_msg_return_t kr = real_mach_msg_overwrite(msg, option, send_size, rcv_size, rcv_name,
                                                   timeout, notify, rcv_msg, rcv_limit);
    if (kr == MACH_MSG_SUCCESS && (option & MACH_RCV_MSG)) {
        filter_mig_reply(rcv_msg ? rcv_msg : msg);
    }
    return kr;
}

// --- Hooks: file / sysctl discovery -----------------------------------------

FILE *hook_fopen(const char *path, const char *mode) {
    if (is_our_dylib_path(path)) return nullptr;
    return real_fopen ? real_fopen(path, mode) : nullptr;
}

int hook_open(const char *path, int flags, ...) {
    if (is_our_dylib_path(path)) {
        errno = ENOENT;
        return -1;
    }
    mode_t mode = 0;
    if (flags & O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, int);
        va_end(ap);
    }
    return real_open ? real_open(path, flags, mode) : -1;
}

int hook_access(const char *path, int amode) {
    if (is_our_dylib_path(path)) {
        errno = ENOENT;
        return -1;
    }
    return real_access ? real_access(path, amode) : -1;
}

static void scrub_path_bytes(void *buf, size_t len) {
    if (!buf || !len) return;
    const char *needle = ENCRYPT("FF_Panel_5656_Monite_OB56_NO_API.dylib");
    size_t nlen = strlen(needle);
    if (nlen == 0 || len < nlen) return;
    uint8_t *p = (uint8_t *)buf;
    for (size_t i = 0; i + nlen <= len; ++i) {
        if (memcmp(p + i, needle, nlen) == 0) {
            memset(p + i, 0, nlen); // keep buffer structure/size stable
        }
    }
}

int hook_sysctl(int *name, u_int namelen, void *oldp, size_t *oldlenp,
                void *newp, size_t newlen) {
    int ret = real_sysctl ? real_sysctl(name, namelen, oldp, oldlenp, newp, newlen) : -1;
    if (ret != 0 || !oldp || !oldlenp) return ret;
    if (namelen < 3 || name[0] != CTL_KERN || name[1] != KERN_PROC) return ret;
    int subtype = name[2];
    if (subtype == KERN_PROC_IMAGE) {
        if (!g_sysctlScratch) return ret;
        size_t inLen = *oldlenp;
        if (inLen == 0 || inLen > kSysctlScratchSize) return ret;
        const uint8_t *p = (const uint8_t *)oldp;
        size_t off = 0, outLen = 0;
        bool changed = false;
        os_unfair_lock_lock(&g_regLock);
        while (off + sizeof(uint32_t) <= inLen) {
            uint32_t entryLen = 0;
            memcpy(&entryLen, p + off, sizeof(entryLen));
            if (entryLen == 0 || off + sizeof(uint32_t) + (size_t)entryLen > inLen) break;
            const char *entry = (const char *)(p + off + sizeof(uint32_t));
            if (is_our_dylib_path(entry)) {
                changed = true;
            } else {
                memcpy(g_sysctlScratch + outLen, p + off, sizeof(uint32_t) + (size_t)entryLen);
                outLen += sizeof(uint32_t) + (size_t)entryLen;
            }
            off += sizeof(uint32_t) + (size_t)entryLen;
        }
        if (changed) {
            memcpy(oldp, g_sysctlScratch, outLen);
            *oldlenp = outLen;
        }
        os_unfair_lock_unlock(&g_regLock);
        return ret;
    }
    // KERN_PROCARGS / KERN_PROCARGS2 can leak DYLD_INSERT_LIBRARIES in the env block.
    if (subtype == 38 /*KERN_PROCARGS*/ || subtype == 49 /*KERN_PROCARGS2*/) {
        os_unfair_lock_lock(&g_regLock);
        scrub_path_bytes(oldp, *oldlenp);
        os_unfair_lock_unlock(&g_regLock);
    }
    return ret;
}

} // namespace

extern "C" void OB56StealthInit(void) {
    static bool initialized = false;
    if (initialized) return;
    initialized = true;

    real_dladdr = load_sym<int (*)(const void *, Dl_info *)>("dladdr");
    real_dlsym = load_sym<void *(*)(void *, const char *)>("dlsym");
    real_dlopen = load_sym<void *(*)(const char *, int)>("dlopen");
    real_dyld_image_count = load_sym<uint32_t (*)(void)>("_dyld_image_count");
    real_dyld_image_name = load_sym<const char *(*)(uint32_t)>("_dyld_get_image_name");
    real_dyld_image_header = load_sym<const struct mach_header *(*)(uint32_t)>("_dyld_get_image_header");
    real_dyld_image_slide = load_sym<intptr_t (*)(uint32_t)>("_dyld_get_image_vmaddr_slide");
    real_vm_region = load_sym<decltype(real_vm_region)>("vm_region");
    real_vm_region_64 = load_sym<decltype(real_vm_region_64)>("vm_region_64");
    real_vm_region_recurse = load_sym<decltype(real_vm_region_recurse)>("vm_region_recurse");
    real_vm_region_recurse_64 = load_sym<decltype(real_vm_region_recurse_64)>("vm_region_recurse_64");
    real_vm_read_overwrite = load_sym<decltype(real_vm_read_overwrite)>("vm_read_overwrite");
    real_vm_read = load_sym<decltype(real_vm_read)>("vm_read");
    real_vm_copy = load_sym<decltype(real_vm_copy)>("vm_copy");
    real_vm_read_list = load_sym<decltype(real_vm_read_list)>("vm_read_list");
    real_mprotect = load_sym<int (*)(void *, size_t, int)>("mprotect");
    real_vm_protect = load_sym<decltype(real_vm_protect)>("vm_protect");
    real_fopen = load_sym<FILE *(*)(const char *, const char *)>("fopen");
    real_open = load_sym<int (*)(const char *, int, ...)>("open");
    real_access = load_sym<int (*)(const char *, int)>("access");
    real_sysctl = load_sym<int (*)(int *, u_int, void *, size_t *, void *, size_t)>("sysctl");
    real_getenv = load_sym<char *(*)(const char *)>("getenv");
    real_secure_getenv = load_sym<char *(*)(const char *)>("secure_getenv");
    real_mach_msg = load_sym<decltype(real_mach_msg)>("mach_msg");
    real_mach_msg_overwrite = load_sym<decltype(real_mach_msg_overwrite)>("mach_msg_overwrite");
    g_allImageInfos = (struct dyld_all_image_infos *)dlsym(RTLD_DEFAULT, "_dyld_all_image_infos");

    uint32_t count = real_dyld_image_count ? real_dyld_image_count() : 0;
    for (uint32_t i = 0; i < count; ++i) {
        const char *name = real_dyld_image_name ? real_dyld_image_name(i) : nullptr;
        const struct mach_header *header = real_dyld_image_header ? real_dyld_image_header(i) : nullptr;
        if (is_our_dylib_path(name) && header) {
            g_hiddenIndex = i;
            compute_self_range(header, real_dyld_image_slide ? real_dyld_image_slide(i) : 0);
            break;
        }
    }

    void *scratch = mmap(nullptr, kSysctlScratchSize, PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANON, -1, 0);
    g_sysctlScratch = (scratch == MAP_FAILED) ? nullptr : (uint8_t *)scratch;

    struct rebinding bindings[40];
    size_t nb = 0;
#define ADD_BIND(sym, hookFn, realPtr) \
    do { if (realPtr) bindings[nb++] = { sym, (void *)&hookFn, nullptr }; } while (0)
    ADD_BIND("_dyld_image_count", hook_dyld_image_count, real_dyld_image_count);
    ADD_BIND("_dyld_get_image_name", hook_dyld_image_name, real_dyld_image_name);
    ADD_BIND("_dyld_get_image_header", hook_dyld_get_image_header, real_dyld_image_header);
    ADD_BIND("_dyld_get_image_vmaddr_slide", hook_dyld_get_image_vmaddr_slide, real_dyld_image_slide);
    ADD_BIND("dladdr", hook_dladdr, real_dladdr);
    ADD_BIND("dlsym", hook_dlsym, real_dlsym);
    ADD_BIND("dlopen", hook_dlopen, real_dlopen);
    ADD_BIND("vm_read_overwrite", hook_vm_read_overwrite, real_vm_read_overwrite);
    ADD_BIND("vm_read", hook_vm_read, real_vm_read);
    ADD_BIND("vm_copy", hook_vm_copy, real_vm_copy);
    ADD_BIND("vm_read_list", hook_vm_read_list, real_vm_read_list);
    ADD_BIND("mprotect", hook_mprotect, real_mprotect);
    ADD_BIND("vm_protect", hook_vm_protect, real_vm_protect);
    ADD_BIND("vm_region", hook_vm_region, real_vm_region);
    ADD_BIND("vm_region_64", hook_vm_region_64, real_vm_region_64);
    ADD_BIND("vm_region_recurse", hook_vm_region_recurse, real_vm_region_recurse);
    ADD_BIND("vm_region_recurse_64", hook_vm_region_recurse_64, real_vm_region_recurse_64);
    ADD_BIND("fopen", hook_fopen, real_fopen);
    ADD_BIND("open", hook_open, real_open);
    ADD_BIND("access", hook_access, real_access);
    ADD_BIND("sysctl", hook_sysctl, real_sysctl);
    ADD_BIND("getenv", hook_getenv, real_getenv);
    ADD_BIND("secure_getenv", hook_secure_getenv, real_secure_getenv);
    ADD_BIND("mach_msg", hook_mach_msg, real_mach_msg);
    ADD_BIND("mach_msg_overwrite", hook_mach_msg_overwrite, real_mach_msg_overwrite);
#undef ADD_BIND
    rebind_symbols(bindings, nb);
    capture_mig_ids();
    sanitize_dyld_infos();
}

extern "C" bool OB56StealthRegisterPatch(void *address, size_t length) {
    if (!address || !length) return false;
    size_t ps = page_size();
    uintptr_t start = (uintptr_t)address & ~(uintptr_t)(ps - 1);
    uintptr_t end = ((uintptr_t)address + length + ps - 1) & ~(uintptr_t)(ps - 1);
    size_t span = (size_t)(end - start);
    os_unfair_lock_lock(&g_regLock);
    for (int i = 0; i < kMaxRegions; ++i) {
        if (g_regions[i].used && g_regions[i].base <= start &&
            start + span <= g_regions[i].base + g_regions[i].size) {
            os_unfair_lock_unlock(&g_regLock);
            return true;
        }
    }
    for (int i = 0; i < kMaxRegions; ++i) {
        if (g_regions[i].used) continue;
        uint8_t *original = (uint8_t *)mmap(nullptr, span, PROT_READ | PROT_WRITE,
                                            MAP_PRIVATE | MAP_ANON, -1, 0);
        uint8_t *patched = (uint8_t *)mmap(nullptr, span, PROT_READ | PROT_WRITE,
                                           MAP_PRIVATE | MAP_ANON, -1, 0);
        if (original == MAP_FAILED || patched == MAP_FAILED) {
            if (original != MAP_FAILED) munmap(original, span);
            if (patched != MAP_FAILED) munmap(patched, span);
            os_unfair_lock_unlock(&g_regLock);
            return false;
        }
        memcpy(original, (const void *)start, span);
        memcpy(patched, original, span);
        g_regions[i] = { start, span, original, patched, true };
        os_unfair_lock_unlock(&g_regLock);
        return true;
    }
    os_unfair_lock_unlock(&g_regLock);
    return false;
}

extern "C" bool OB56StealthApplyPatch(void *address, const void *patch, size_t length) {
    if (!address || !patch || !length) return false;
    if (!OB56StealthRegisterPatch(address, length)) return false;
    uintptr_t a = (uintptr_t)address;
    os_unfair_lock_lock(&g_regLock);
    for (int i = 0; i < kMaxRegions; ++i) {
        const Region &r = g_regions[i];
        if (!r.used || a < r.base || a + length > r.base + r.size) continue;
        memcpy(r.patched + (a - r.base), (const uint8_t *)patch, length);
        bool ok = write_pages_trusted(a, (const uint8_t *)patch, length);
        os_unfair_lock_unlock(&g_regLock);
        return ok;
    }
    os_unfair_lock_unlock(&g_regLock);
    return false;
}

extern "C" int OB56StealthVerify(void) {
    int restored = rebind_symbols_verify();
    sanitize_dyld_infos();
    os_unfair_lock_lock(&g_regLock);
    for (int i = 0; i < kMaxRegions; ++i) {
        const Region &r = g_regions[i];
        if (!r.used) continue;
        if (memcmp((const void *)r.base, r.patched, r.size) != 0) {
            write_pages_trusted(r.base, r.patched, r.size);
        }
    }
    os_unfair_lock_unlock(&g_regLock);
    return restored;
}

extern "C" bool OB56StealthIsHiddenAddress(uintptr_t address) {
    uintptr_t hs, he;
    return hidden_range_of(address, hs, he);
}

extern "C" uint32_t OB56RealDyldImageCount(void) {
    if (!real_dyld_image_count) OB56StealthInit();
    return real_dyld_image_count ? real_dyld_image_count() : _dyld_image_count();
}

extern "C" const struct mach_header *OB56RealDyldImageHeader(uint32_t index) {
    if (!real_dyld_image_header) OB56StealthInit();
    return real_dyld_image_header ? real_dyld_image_header(index) : _dyld_get_image_header(index);
}

extern "C" intptr_t OB56RealDyldImageSlide(uint32_t index) {
    if (!real_dyld_image_slide) OB56StealthInit();
    return real_dyld_image_slide ? real_dyld_image_slide(index) : _dyld_get_image_vmaddr_slide(index);
}
