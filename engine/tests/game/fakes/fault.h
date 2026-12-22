/* prints where a fault lands, as the host has no debugger. AddressSanitizer
 * says so itself, and takes faults of its own to map its shadow, on which the
 * handler would fault again without end, so there it only reads zeros.
 *
 * fault_zeros, once a test sets it, stands in for the disc's data the host
 * has none of. through a null pointer, at most 64KB past it, a read then reads
 * zeros, a write goes to room of its own, even through a pointer that read the
 * zeros, and a call returns 0. an access that
 * goes further still faults. on Windows a vectored handler catches the fault,
 * in a 64-bit or a 32-bit build. on Linux check.c's SIGSEGV handler does,
 * through game_fault_hook, in a 64-bit one alone */
#ifndef FAULT_H
#define FAULT_H

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
__declspec(dllimport) void *__stdcall
AddVectoredExceptionHandler(unsigned long first,
                            long(__stdcall *handler)(void *));
__declspec(dllimport) void *__stdcall GetModuleHandleA(const char *name);
__declspec(dllimport) void *__stdcall VirtualAlloc(void *address, size_t size,
                                                   unsigned long type,
                                                   unsigned long protect);

#ifdef _WIN64
/* CONTEXT's registers, as indices of 8 bytes: RAX and on in the order an
 * instruction numbers them, and RIP */
#define FAULT_RAX 15
#define FAULT_RIP 31
#define FAULT_REGISTER(registers, n) (&(registers)[FAULT_RAX + (n)])
#else
/* the same of 4 bytes, EAX and on, and EIP, which CONTEXT has in no such
 * order */
#define FAULT_RIP 46
static const unsigned char fault_places[8] = {44, 43, 42, 41, 49, 45, 40, 39};
#define FAULT_REGISTER(registers, n) (&(registers)[fault_places[(n)]])
#endif
#else
#include <signal.h>
#include <sys/mman.h>
#include <ucontext.h>

/* x86-64 Linux's mcontext gregs, as indices of 8 bytes. the order an
 * instruction numbers the registers (RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI,
 * R8...R15) is a table here */
#define FAULT_RIP 16
#define FAULT_ERR 19
static const unsigned char fault_gregs[16] = {13, 14, 12, 11, 15, 10, 9, 8,
                                              0,  1,  2,  3,  4,  5,  6, 7};
#define FAULT_REGISTER(registers, n) (&(registers)[fault_gregs[(n)]])

/* check.c's SIGSEGV handler asks this first, and goes on where it gives
 * TRUE */
extern int (*game_fault_hook)(void *info, void *context);
#endif

#define FAULT_NULL_END 0x10000U
#define FAULT_RSP 4 /* in the instruction's numbering */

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
    } else if (*code == 0x62) {
        /* EVEX, as glibc's AVX-512 memcpy uses: its first byte's inverted B
         * gives the base its fourth bit */
        extend = (code[1] & 0x20) ? 0 : 8;
        code += 5;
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
static int fault_give_zeros(size_t *registers, size_t kind, size_t address)
{
    size_t *stack, *base_register;
    size_t page = (size_t)fault_page;
    int base;

    if (kind == 1 && address - page < 2 * FAULT_NULL_END) {
        /* what was read as zeros is written back, by |= or += */
        base = fault_base((const unsigned char *)registers[FAULT_RIP], 1);
        if (base < 0) {
            return 0;
        }
        base_register = FAULT_REGISTER(registers, base);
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
        stack = (size_t *)*FAULT_REGISTER(registers, FAULT_RSP);
        registers[FAULT_RIP] = *stack;
        *FAULT_REGISTER(registers, FAULT_RSP) += sizeof(size_t);
        *FAULT_REGISTER(registers, 0) = 0;
        return 1;
    }
    base = fault_base((const unsigned char *)registers[FAULT_RIP], kind == 1);
    if (base < 0 || *FAULT_REGISTER(registers, base) >= FAULT_NULL_END) {
        return 0;
    }
    *FAULT_REGISTER(registers, base) +=
        (size_t)(kind == 1 ? fault_room : fault_page);
    return 1;
}

#ifdef _WIN32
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
        fault_give_zeros(((size_t **)pointers)[1], how[0], how[1])) {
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
#else
/* the kinds Windows gives a fault, which fault_give_zeros reads: 0 a read,
 * 1 a write, 8 a call */
static int fault(void *info, void *context)
{
    size_t *registers = (size_t *)((ucontext_t *)context)->uc_mcontext.gregs;
    size_t address = (size_t)((siginfo_t *)info)->si_addr;
    size_t kind =
        (registers[FAULT_ERR] & 0x10) || address == registers[FAULT_RIP] ? 8
        : (registers[FAULT_ERR] & 2)                                     ? 1
                                                                         : 0;

    if (fault_zeros && fault_give_zeros(registers, kind, address)) {
        return 1;
    }
#ifndef __SANITIZE_ADDRESS__
    printf("fault at 0x%llx: %s 0x%llx\n",
           (unsigned long long)registers[FAULT_RIP],
           kind == 1   ? "write to"
           : kind == 8 ? "call of"
                       : "read of",
           (unsigned long long)address);
#endif
    return 0;
}

__attribute__((constructor)) static void fault_install(void)
{
    fault_page = mmap(NULL, 2 * FAULT_NULL_END, PROT_READ,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    fault_room = mmap(NULL, 2 * FAULT_NULL_END, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (fault_page == MAP_FAILED || fault_room == MAP_FAILED) {
        abort();
    }
    game_fault_hook = fault;
}
#endif

#endif
