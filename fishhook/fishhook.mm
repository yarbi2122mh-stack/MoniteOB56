#include "fishhook.h"

#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach/mach.h>
#include <mach/vm_region.h>
#include <mach/vm_param.h>
#include <libkern/OSCacheControl.h>
#include <unistd.h>
#include <string.h>

#define FH_MAX_SLOTS 192

typedef struct {
    void **slot;
    void *expected;
} fh_slot_t;

static fh_slot_t g_slots[FH_MAX_SLOTS];
static unsigned int g_slotCount = 0;

static size_t fh_page_size(void) {
    static size_t cached = 0;
    if (!cached) cached = (size_t)getpagesize();
    return cached ? cached : 16384;
}

static vm_prot_t fh_page_protection(vm_address_t page) {
    struct vm_region_basic_info_64 info;
    mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object = MACH_PORT_NULL;
    vm_address_t region = page;
    vm_size_t regionSize = 0;
    if (vm_region_64(mach_task_self(), &region, &regionSize, VM_REGION_BASIC_INFO_64,
                     (vm_region_info_t)&info, &count, &object) != KERN_SUCCESS) {
        return VM_PROT_READ | VM_PROT_WRITE;
    }
    return info.protection;
}

static int fh_write_pointer(void **slot, void *value) {
    size_t ps = fh_page_size();
    vm_address_t page = (vm_address_t)((uintptr_t)slot & ~((uintptr_t)ps - 1));
    vm_size_t span = (vm_size_t)((((uintptr_t)slot + sizeof(void *) + ps - 1) & ~((uintptr_t)ps - 1)) - page);
    vm_prot_t prot = fh_page_protection(page);
    if (vm_protect(mach_task_self(), page, span, FALSE,
                   prot | VM_PROT_WRITE | VM_PROT_COPY) != KERN_SUCCESS) {
        return -1;
    }
    __typeof__(*slot) old = *slot;
    *slot = value;
    sys_icache_invalidate((void *)slot, sizeof(void *));
    if (prot != (prot | VM_PROT_WRITE | VM_PROT_COPY)) {
        vm_protect(mach_task_self(), page, span, FALSE, prot);
    }
    (void)old;
    return 0;
}

static void fh_record(void **slot, void *expected) {
    for (unsigned int i = 0; i < g_slotCount; ++i) {
        if (g_slots[i].slot == slot) {
            g_slots[i].expected = expected;
            return;
        }
    }
    if (g_slotCount < FH_MAX_SLOTS) {
        g_slots[g_slotCount].slot = slot;
        g_slots[g_slotCount].expected = expected;
        ++g_slotCount;
    }
}

static void fh_rebind_image(const struct mach_header_64 *header, intptr_t slide,
                            const struct rebinding *rebindings, size_t count) {
    if (!header || header->magic != MH_MAGIC_64) return;
    const uint8_t *cmd = (const uint8_t *)(header + 1);
    const struct symtab_command *symtab = NULL;
    const struct dysymtab_command *dysymtab = NULL;
    for (uint32_t i = 0; i < header->ncmds; ++i) {
        if (sizeof(struct load_command) > (size_t)(cmd - (const uint8_t *)(header + 1))) break;
        const struct load_command *lc = (const struct load_command *)cmd;
        if (lc->cmdsize < sizeof(struct load_command)) break;
        if (lc->cmd == LC_SYMTAB) symtab = (const struct symtab_command *)lc;
        else if (lc->cmd == LC_DYSYMTAB) dysymtab = (const struct dysymtab_command *)lc;
        cmd += lc->cmdsize;
    }
    if (!symtab || !dysymtab || !dysymtab->indirectsymoff || !dysymtab->nindirectsyms) return;

    const char *strtab = (const char *)(slide + (intptr_t)symtab->stroff);
    const struct nlist_64 *nlist = (const struct nlist_64 *)(slide + (intptr_t)symtab->symoff);
    const uint32_t *indirect = (const uint32_t *)(slide + (intptr_t)dysymtab->indirectsymoff);

    cmd = (const uint8_t *)(header + 1);
    for (uint32_t i = 0; i < header->ncmds; ++i) {
        const struct load_command *lc = (const struct load_command *)cmd;
        if (lc->cmdsize < sizeof(struct load_command)) break;
        if (lc->cmd == LC_SEGMENT_64) {
            const struct segment_command_64 *seg = (const struct segment_command_64 *)lc;
            const struct section_64 *sections = (const struct section_64 *)(seg + 1);
            for (uint32_t s = 0; s < seg->nsects; ++s) {
                const struct section_64 *sec = &sections[s];
                if (strcmp(sec->sectname, "__la_symbol_ptr") != 0 &&
                    strcmp(sec->sectname, "__nl_symbol_ptr") != 0 &&
                    strcmp(sec->sectname, "__got") != 0) {
                    continue;
                }
                size_t slots = sec->size / sizeof(void *);
                uint32_t first = sec->reserved1;
                for (size_t k = 0; k < slots; ++k) {
                    uint32_t idx = first + (uint32_t)k;
                    if (idx >= dysymtab->nindirectsyms) break;
                    uint32_t symIndex = indirect[idx];
                    if (symIndex == INDIRECT_SYMBOL_LOCAL ||
                        symIndex == INDIRECT_SYMBOL_ABS ||
                        symIndex >= symtab->nsyms) {
                        continue;
                    }
                    const char *name = strtab + nlist[symIndex].n_un.n_strx;
                    if (!name) continue;
                    for (size_t r = 0; r < count; ++r) {
                        if (strcmp(name, rebindings[r].name) != 0) continue;
                        void **slot = (void **)(slide + (intptr_t)sec->addr + k * sizeof(void *));
                        if (rebindings[r].replaced) *rebindings[r].replaced = *slot;
                        if (fh_write_pointer(slot, rebindings[r].replacement) == 0) {
                            fh_record(slot, rebindings[r].replacement);
                        }
                        break;
                    }
                }
            }
        }
        cmd += lc->cmdsize;
    }
}

int rebind_symbols(const struct rebinding *rebindings, size_t count) {
    if (!rebindings || !count) return -1;
    uint32_t images = _dyld_image_count();
    for (uint32_t i = 0; i < images; ++i) {
        const struct mach_header_64 *h =
            (const struct mach_header_64 *)_dyld_get_image_header(i);
        fh_rebind_image(h, _dyld_get_image_vmaddr_slide(i), rebindings, count);
    }
    return 0;
}

int rebind_symbols_verify(void) {
    int restored = 0;
    for (unsigned int i = 0; i < g_slotCount; ++i) {
        if (*g_slots[i].slot != g_slots[i].expected) {
            if (fh_write_pointer(g_slots[i].slot, g_slots[i].expected) == 0) ++restored;
        }
    }
    return restored;
}
