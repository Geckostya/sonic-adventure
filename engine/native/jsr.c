/* a JSR of asm2c.py's C to the game's C, by Windows' x86-64 convention */
#include <stdint.h>

#include "native.h"

#if defined(_WIN32) && defined(__x86_64__)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "names.h"

/* the most arguments a call places: SHC's four integer registers and eight
 * float ones, and the stack's words past them */
#define SLOTS 32

/* call fn with count 64-bit slots, the first four in RCX, RDX, R8 and R9
 * and in XMM0 to XMM3 alike, as Windows places an argument by its position
 * in one or the other by its class, and the rest on the stack past the
 * callee's 32 bytes of shadow. it gives RAX, and XMM0's float in *fr0 */
uint64_t native_call_windows(void *fn, const uint64_t *slots, uint64_t count,
                             float *fr0);
__asm__(".text\n"
        ".globl native_call_windows\n"
        "native_call_windows:\n"
        "    pushq %rbp\n"
        "    movq %rsp, %rbp\n"
        "    pushq %rsi\n"
        "    pushq %rdi\n"
        "    pushq %rbx\n"
        "    pushq %r12\n"
        "    movq %rcx, %r10\n"
        "    movq %rdx, %rsi\n"
        "    movq %r8, %rbx\n"
        "    movq %r9, %r12\n"
        "    movq %rbx, %rax\n"
        "    cmpq $4, %rax\n"
        "    jae 1f\n"
        "    movq $4, %rax\n"
        "1:  shlq $3, %rax\n"
        "    addq $15, %rax\n"
        "    andq $-16, %rax\n"
        "    subq %rax, %rsp\n"
        "    movq $4, %rcx\n"
        "2:  cmpq %rbx, %rcx\n"
        "    jae 3f\n"
        "    movq (%rsi,%rcx,8), %rax\n"
        "    movq %rax, (%rsp,%rcx,8)\n"
        "    incq %rcx\n"
        "    jmp 2b\n"
        "3:  movq (%rsi), %rcx\n"
        "    movq 8(%rsi), %rdx\n"
        "    movq 16(%rsi), %r8\n"
        "    movq 24(%rsi), %r9\n"
        "    movq %rcx, %xmm0\n"
        "    movq %rdx, %xmm1\n"
        "    movq %r8, %xmm2\n"
        "    movq %r9, %xmm3\n"
        "    callq *%r10\n"
        "    movss %xmm0, (%r12)\n"
        "    leaq -32(%rbp), %rsp\n"
        "    popq %r12\n"
        "    popq %rbx\n"
        "    popq %rdi\n"
        "    popq %rsi\n"
        "    popq %rbp\n"
        "    retq\n");

static int by_name(const void *key, const void *row)
{
    return strcmp(key, ((const struct native_signature *)row)->name);
}

/* the parameters of the function that starts at target, or null where no
 * name starts there or the table lacks it */
static const char *params_of(uint32_t target, const char **name)
{
    const struct symbol *symbol;
    const struct native_signature *row;

    native_read_symbols();
    symbol = names_symbol_at(target);
    *name = symbol ? symbol->name : NULL;
    if (!symbol || symbol->address != target) {
        return NULL;
    }
    row = bsearch(symbol->name, native_signatures,
                  (size_t)native_signature_count, sizeof *native_signatures,
                  by_name);
    return row ? row->params : NULL;
}

uint32_t native_jsr_windows(uint32_t target, const uint32_t *r,
                            const float *fr, float *fr0)
{
    const char *name;
    const char *params = params_of(target, &name);
    uint64_t slots[SLOTS] = {0};
    int ints = 4, floats = 4, stacked = 0, count = 0;

    if (!params || strchr(params, 'x') || strlen(params) > SLOTS) {
        fprintf(stderr,
                "sa1: a JSR reached %#x, %s, whose parameters %s, so Windows' "
                "convention can't place SHC's registers: lift the function "
                "the JSR calls\n",
                (unsigned)target, name ? name : "no name of the game's",
                params ? "the table can't place" : "the table lacks");
        abort();
    }
    /* SHC passes integers in R4 to R7 and floats in FR4 to FR11, each class
     * in order, and the rest on the stack in order. an integer widens as a
     * pointer, whose low half a number keeps, as the System V call does */
    for (const char *p = params; *p; p++, count++) {
        uint32_t word;

        if (*p == 'i' && ints < 8) {
            word = r[ints++];
            slots[count] = word ? NATIVE_DOMAIN | word : 0;
        } else if (*p == 'f' && floats < 12) {
            memcpy(&word, &fr[floats++], sizeof word);
            slots[count] = word;
        } else {
            word = *(const uint32_t *)native_widen(r[15] + 4 * stacked++);
            slots[count] = *p == 'i' && word ? NATIVE_DOMAIN | word : word;
        }
    }
    return (uint32_t)native_call_windows(
        (void *)(uintptr_t)(NATIVE_DOMAIN | target), slots, (uint64_t)count,
        fr0);
}
#else
/* the System V call needs none of this file */
typedef int native_jsr_unused;
#endif
