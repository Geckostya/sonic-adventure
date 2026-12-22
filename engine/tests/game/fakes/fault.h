/* prints where a fault lands, as the host has no debugger. AddressSanitizer
 * says so itself, and takes faults of its own to map its shadow, on which the
 * handler would fault again without end */
#ifndef FAULT_H
#define FAULT_H

#ifndef __SANITIZE_ADDRESS__
#include <stdio.h>

/* where a fault lands, as an offset into the program, for addr2line */
__declspec(dllimport) void *__stdcall
AddVectoredExceptionHandler(unsigned long first,
                            long(__stdcall *handler)(void *));
__declspec(dllimport) void *__stdcall GetModuleHandleA(const char *name);

static long __stdcall fault(void *pointers)
{
    void **record = *(void ***)pointers;

    if (*(unsigned *)record == 0xc0000005U) {
        printf("fault at +0x%llx\n",
               (unsigned long long)((char *)record[2] -
                                    (char *)GetModuleHandleA(NULL)));
    }
    return 0;
}

__attribute__((constructor)) static void fault_install(void)
{
    AddVectoredExceptionHandler(1, fault);
}

#endif

#endif
