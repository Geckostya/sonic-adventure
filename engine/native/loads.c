/* on the Dreamcast, each program's read writes its data over the last program
 * at its address. it zeros the bss only where the file stores the bss, as some
 * files do. the native slice links every program at once, with its data and
 * bss in sections that native.mk names. native_program_read puts back the data
 * the program started with, and zeros its bss on every read */
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "names.h"
#include "native.h"

static char **started;

void native_programs_keep(void)
{
    static const char kept[] = "the data the programs started with";

    started = native_memory(
        calloc((size_t)native_program_count, sizeof *started), kept);
    for (int i = 0; i < native_program_count; i++) {
        const struct native_program *p = &native_programs[i];
        size_t size = (size_t)(p->data_end - p->data);

        if (size) {
            started[i] = native_memory(malloc(size), kept);
            memcpy(started[i], p->data, size);
        }
    }
}

/* point the program's words that native_models names at the release's own
 * models, in the image the game has just decoded to its address. a word no
 * name of the program holds says so once, and keeps the reference's model */
static void place_models(const struct native_program *p)
{
    for (const struct native_model *m = native_models; m->file; m++) {
        uint32_t held;

        if (strcasecmp(m->file, p->file)) {
            continue;
        }
        native_read_symbols();
        held = names_symbol_within(m->name, (uint32_t)(uintptr_t)p->data,
                                   (uint32_t)(uintptr_t)p->data_end);
        if (!held) {
            static const struct native_model *told;

            if (told != m) {
                fprintf(stderr, "sa1: %s holds no %s for its model at %#x\n",
                        m->file, m->name, m->address);
                told = m;
            }
            continue;
        }
        *(uint32_t *)native_widen(held + m->offset) = m->address;
    }
}

void native_program_read(const char *file)
{
    for (int i = 0; started && i < native_program_count; i++) {
        const struct native_program *p = &native_programs[i];

        if (!strcasecmp(file, p->file)) {
            /* a program of no data kept none, and memcpy takes no null */
            if (started[i]) {
                memcpy(p->data, started[i], (size_t)(p->data_end - p->data));
            }
            memset(p->bss, 0, (size_t)(p->bss_end - p->bss));
            place_models(p);
            return;
        }
    }
}

/* marks.py's constructors call this. on the SH-4, object holds address in a
 * 32-bit word, where marks.py puts mark instead */
void native_address32(void *object, unsigned long size, int mark, void *address)
{
    int32_t *word = NULL;

    for (unsigned long at = 0; at + 4 <= size; at += 4) {
        int32_t *here = (int32_t *)((char *)object + at);

        if (*here == mark) {
            if (word) {
                fprintf(stderr, "sa1: mark %#x twice in a table\n", mark);
                exit(2);
            }
            word = here;
        }
    }
    if (!word) {
        fprintf(stderr, "sa1: mark %#x in no table\n", mark);
        exit(2);
    }
    if ((uintptr_t)address > UINT32_MAX) {
        fprintf(stderr, "sa1: mark %#x address %p doesn't fit in 32 bits\n",
                mark, address);
        exit(2);
    }
    *word = (int32_t)(uintptr_t)address;
}
