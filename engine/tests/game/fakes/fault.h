/* prints where a fault lands, as the host has no debugger. AddressSanitizer
 * says so itself, and takes faults of its own to map its shadow, on which the
 * handler would fault again without end, so there it only reads zeros.
 *
 * fault_zeros, once a test sets it, stands in for the disc's data the host
 * has none of. through a null pointer, at most 64KB past it, a read then reads
 * zeros, a write goes to room of its own, even through a pointer that read the
 * zeros, and a call returns 0. an access that
 * goes further still faults. the registers are a 64-bit build's: in a 32-bit
 * one it only prints */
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
static char *fault_room; /* what the writes go to */

/* the register an instruction's memory operand is based on, or -1 */
static int fault_base(const unsigned char *code, int write)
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
            return write ? 7 : 6; /* a string move, from RSI to RDI */
        }
        if (*code == 0xaa || *code == 0xab) {
            return 7;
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
    unsigned long long *stack, *base_register;
    size_t page = (size_t)fault_page;
    int base;

    if (sizeof(void *) != 8) {
        return 0;
    }
    if (kind == 1 && address - page < 2 * FAULT_NULL_END) {
        /* what was read as zeros is written back, by |= or += */
        base = fault_base((const unsigned char *)registers[FAULT_RIP], 1);
        if (base < 0) {
            return 0;
        }
        base_register = &registers[FAULT_RAX + base];
        if (*base_register - page >= 2 * FAULT_NULL_END) {
            return 0;
        }
        *base_register += (size_t)fault_room - page;
        return 1;
    }
    if (address >= FAULT_NULL_END) {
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
    base = fault_base((const unsigned char *)registers[FAULT_RIP],
                      kind == 1);
    if (base < 0 || registers[FAULT_RAX + base] >= FAULT_NULL_END) {
        return 0;
    }
    registers[FAULT_RAX + base] += (size_t)(kind == 1 ? fault_room : fault_page);
    return 1;
}

static long __stdcall fault(void *pointers)
{
    size_t *record = *(size_t **)pointers;
#ifdef _WIN64
    const size_t *at = &record[2], *how = &record[4];
#else
    const size_t *at = &record[3], *how = &record[5];
#endif

    if (*(unsigned *)record != 0xc0000005U) {
        return 0;
    }
    if (fault_zeros &&
        fault_give_zeros(((unsigned long long **)pointers)[1], how[0],
                         how[1])) {
        return -1;
    }
#ifndef __SANITIZE_ADDRESS__
    printf("fault at +0x%llx: %s 0x%llx\n",
           (unsigned long long)(*at - (size_t)GetModuleHandleA(NULL)),
           how[0] == 1   ? "write to"
           : how[0] == 8 ? "call of"
                            : "read of",
           (unsigned long long)how[1]);
#endif
    return 0;
}

__attribute__((constructor)) static void fault_install(void)
{
    /* MEM_COMMIT | MEM_RESERVE, PAGE_READONLY or READWRITE */
    fault_page = VirtualAlloc(NULL, 2 * FAULT_NULL_END, 0x3000, 0x02);
    fault_room = VirtualAlloc(NULL, 2 * FAULT_NULL_END, 0x3000, 0x04);
    if (fault_page == NULL || fault_room == NULL) {
        abort();
    }
    AddVectoredExceptionHandler(1, fault);
}

#endif
