/* prints where a fault lands, as the host has no debugger. AddressSanitizer
 * says so itself, and takes faults of its own to map its shadow, on which the
 * handler would fault again without end, so there it only reads zeros.
 *
 * fault_zeros, once a test sets it, stands in for the disc's data the host
 * has none of: a read through a null pointer, at most 64KB past it, reads
 * zeros, and a call through one returns 0. a write through one still faults,
 * as does a read that walks further */
#ifndef FAULT_H
#define FAULT_H

#include <stdio.h>
#include <stdlib.h>

__declspec(dllimport) void *__stdcall
AddVectoredExceptionHandler(unsigned long first,
                            long(__stdcall *handler)(void *));
__declspec(dllimport) void *__stdcall GetModuleHandleA(const char *name);
__declspec(dllimport) void *__stdcall VirtualAlloc(void *address, size_t size,
                                                   unsigned long type,
                                                   unsigned long protect);

#define FAULT_NULL_END 0x10000U
/* CONTEXT's registers, as indices of 8 bytes */
#define FAULT_RAX 15
#define FAULT_RSP 19
#define FAULT_RIP 31

static int fault_zeros;
static char *fault_page; /* read-only zeros */

/* the register an instruction's memory operand is based on, or -1 */
static int fault_base(const unsigned char *code)
{
    unsigned extend = 0; /* the bit REX or VEX gives the base */
    unsigned modrm;

    while (*code == 0x66 || *code == 0xf2 || *code == 0xf3) {
        code++;
    }
    if (*code == 0xc5) {
        code += 3;
    } else if (*code == 0xc4) {
        extend = (code[1] & 0x20) ? 0 : 8;
        code += 4;
    } else {
        if ((*code & 0xf0) == 0x40) {
            extend = (*code & 1) ? 8 : 0;
            code++;
        }
        if (*code == 0xa4 || *code == 0xa5) {
            return 6; /* a string move reads through RSI */
        }
        if (*code == 0x0f) {
            code++;
            if (*code == 0x38 || *code == 0x3a) {
                code++;
            }
        }
        code++;
    }
    modrm = *code;
    if ((modrm >> 6) == 3) {
        return -1;
    }
    if ((modrm & 7) == 4) {
        modrm = code[1]; /* the SIB byte's base */
    }
    if ((modrm & 7) == 5 && (*code >> 6) == 0) {
        return -1; /* no base */
    }
    return (int)((modrm & 7) + extend);
}

/* a fault through a null pointer goes on with zeros. FALSE for any other */
static int fault_give_zeros(unsigned long long *registers, size_t kind,
                            size_t address)
{
    unsigned long long *stack;
    int base;

    if (address >= FAULT_NULL_END || kind == 1) {
        return 0;
    }
    if (kind == 8) {
        /* a call through a null pointer */
        stack = (unsigned long long *)registers[FAULT_RSP];
        registers[FAULT_RIP] = *stack;
        registers[FAULT_RSP] += 8;
        registers[FAULT_RAX] = 0;
        return 1;
    }
    base = fault_base((const unsigned char *)registers[FAULT_RIP]);
    if (base < 0 || registers[FAULT_RAX + base] >= FAULT_NULL_END) {
        return 0;
    }
    registers[FAULT_RAX + base] += (size_t)fault_page;
    return 1;
}

static long __stdcall fault(void *pointers)
{
    size_t *record = *(size_t **)pointers;

    if (*(unsigned *)record != 0xc0000005U) {
        return 0;
    }
    if (fault_zeros &&
        fault_give_zeros(((unsigned long long **)pointers)[1], record[4],
                         record[5])) {
        return -1;
    }
#ifndef __SANITIZE_ADDRESS__
    printf("fault at +0x%llx: %s 0x%llx\n",
           (unsigned long long)(record[2] - (size_t)GetModuleHandleA(NULL)),
           record[4] == 1   ? "write to"
           : record[4] == 8 ? "call of"
                            : "read of",
           (unsigned long long)record[5]);
#endif
    return 0;
}

__attribute__((constructor)) static void fault_install(void)
{
    /* MEM_COMMIT | MEM_RESERVE, PAGE_READONLY */
    fault_page = VirtualAlloc(NULL, 2 * FAULT_NULL_END, 0x3000, 0x02);
    if (fault_page == NULL) {
        abort();
    }
    AddVectoredExceptionHandler(1, fault);
}

#endif
