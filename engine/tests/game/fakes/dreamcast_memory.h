/* memory at the Dreamcast's fixed addresses, for code that writes hardware
 * by its address: the CPU's control registers, the store queues and the
 * graphics chip's registers. a write lands in plain memory, where a test may
 * read it back, and nothing answers */
#ifndef DREAMCAST_MEMORY_H
#define DREAMCAST_MEMORY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fakes/fault.h"

#ifdef _WIN32
__declspec(dllimport) void *__stdcall VirtualAlloc(void *address, size_t size,
                                                   unsigned long type,
                                                   unsigned long protect);
#define DREAMCAST_ALLOC(at, size) VirtualAlloc(at, size, 0x3000, 0x04)
#else
/* fault.h has included sys/mman.h */
#define DREAMCAST_ALLOC(at, size)                                             \
    mmap(at, size, PROT_READ | PROT_WRITE,                                    \
         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0)
#endif

/* size bytes of zeros at address, a multiple of 64 KB. a test that maps the
 * same address again has it cleared */
static unsigned char *dreamcast_map(unsigned address, size_t size)
{
    static unsigned mapped[16];
    static int maps;
    void *at = (void *)(size_t)address;
    int i;

    for (i = 0; i < maps; i++) {
        if (mapped[i] == address) {
            return memset(at, 0, size);
        }
    }
#if !defined(_WIN32) && defined(__has_feature)
#if __has_feature(address_sanitizer)
    /* Linux's AddressSanitizer keeps its shadow and the gap past it from
     * 0x7fff8000 on, where the console's hardware lies: a case that needs
     * it can't run there, which game_tests.py counts apart */
    if (address >= 0x7fff8000U) {
        printf("can't run under AddressSanitizer on Linux: %08x lies in "
               "its shadow\n",
               address);
        exit(77);
    }
#endif
#endif
    if (DREAMCAST_ALLOC(at, size) != at) {
        printf("no memory at %08x\n", address);
        exit(2);
    }
    if (maps < 16) {
        mapped[maps++] = address;
    }
    return at;
}

#endif
