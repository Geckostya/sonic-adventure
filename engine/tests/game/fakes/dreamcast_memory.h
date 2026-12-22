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

__declspec(dllimport) void *__stdcall VirtualAlloc(void *address, size_t size,
                                                   unsigned long type,
                                                   unsigned long protect);

/* size bytes of zeros at address, a multiple of 64 KB */
static unsigned char *dreamcast_map(unsigned address, size_t size)
{
    void *at = (void *)(size_t)address;

    if (VirtualAlloc(at, size, 0x3000, 0x04) != at) {
        printf("no memory at %08x\n", address);
        exit(2);
    }
    return at;
}

#endif
