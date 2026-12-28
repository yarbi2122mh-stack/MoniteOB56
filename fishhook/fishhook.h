#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct rebinding {
    const char *name;
    void *replacement;
    void **replaced;
};

/* Rebind symbol pointers in every loaded arm64 Mach-O image. */
int rebind_symbols(const struct rebinding *rebindings, size_t count);

/* Restore any rebound pointer that was overwritten at runtime.
   Returns the number of pointers restored. */
int rebind_symbols_verify(void);

#ifdef __cplusplus
}
#endif
