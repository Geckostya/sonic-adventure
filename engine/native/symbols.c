/* read the executable's own symbols into names.h's list: an ELF file's on
 * Linux, and a PE file's COFF symbol table on Windows */
#include <stdint.h>
#include <string.h>

#include "names.h"
#include "native.h"

#ifdef _WIN32
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

/* the parts of a PE file the reader takes, by their offsets, so it reads
 * them from bytes of any alignment */
static uint32_t u32(const uint8_t *at)
{
    return (uint32_t)at[0] | (uint32_t)at[1] << 8 | (uint32_t)at[2] << 16 |
           (uint32_t)at[3] << 24;
}

static uint16_t u16(const uint8_t *at)
{
    return (uint16_t)(at[0] | at[1] << 8);
}

/* whether bytes from offset on lie in a file of size bytes */
static int within(uint64_t offset, uint64_t bytes, uint64_t size)
{
    return offset <= size && bytes <= size - offset;
}

/* a COFF symbol's record is 18 bytes, a section header 40 */
#define COFF_SYMBOL 18
#define COFF_SECTION 40
#define COFF_EXTERNAL 2
#define COFF_STATIC 3
#define SECTION_CODE 0x20

/* add the symbols of the PE file at path, as the ELF reader does. COFF
 * gives a symbol no size, so each takes the bytes up to the next name's, as
 * names_symbols_ready stretches it, and no file symbol, so every object
 * comes in one pass, in the link's order of its objects. a static name the
 * link keeps more than once is the first object's, as on Linux where no
 * source's file comes first */
static int read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    uint8_t *image = NULL;
    long size = -1;
    uint32_t pe, symbols, count, strings, base;
    uint16_t sections, optional;
    const uint8_t *section;

    if (file && fseek(file, 0, SEEK_END) == 0) {
        size = ftell(file);
    }
    if (size > 0 && fseek(file, 0, SEEK_SET) == 0 &&
        (image = malloc((size_t)size)) &&
        fread(image, 1, (size_t)size, file) != (size_t)size) {
        free(image);
        image = NULL;
    }
    if (file) {
        fclose(file);
    }
    if (!image) {
        return size == 0 ? 1 : -1;
    }
    if (!within(0x3c, 4, (uint64_t)size) ||
        !within(pe = u32(image + 0x3c), 24, (uint64_t)size) ||
        memcmp(image + pe, "PE\0\0", 4) != 0) {
        free(image);
        return 1;
    }
    sections = u16(image + pe + 6);
    symbols = u32(image + pe + 12);
    count = u32(image + pe + 16);
    optional = u16(image + pe + 20);
    /* PE32+'s optional header gives the image's base as 8 bytes at 24 */
    if (!within(pe + 24, optional, (uint64_t)size) || optional < 32 ||
        !within(pe + 24 + optional, (uint64_t)sections * COFF_SECTION,
                (uint64_t)size)) {
        free(image);
        return 1;
    }
    base = u32(image + pe + 24 + 24);
    section = image + pe + 24 + optional;
    strings = symbols + count * COFF_SYMBOL;
    if (!symbols || !count ||
        !within(symbols, (uint64_t)count * COFF_SYMBOL + 4, (uint64_t)size) ||
        !within(strings, u32(image + strings), (uint64_t)size) ||
        u32(image + strings) < 4 || image[strings + u32(image + strings) - 1]) {
        free(image);
        return 1;
    }
    /* each name stays in the image, which the reader keeps */
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *symbol = image + symbols + i * COFF_SYMBOL;
        int16_t number = (int16_t)u16(symbol + 12);
        uint8_t class = symbol[16];
        uint8_t aux = symbol[17];
        const uint8_t *header;
        const char *name;
        char *copy;

        i += aux;
        if ((class != COFF_EXTERNAL && class != COFF_STATIC) || aux ||
            number <= 0 || number > sections) {
            continue;
        }
        header = section + (number - 1) * COFF_SECTION;
        if (u32(symbol)) {
            /* a short name fills its 8 bytes, with no NUL where it fills
             * them all, so the reader keeps a copy that ends in one */
            copy = calloc(1, 9);
            if (!copy) {
                continue;
            }
            memcpy(copy, symbol, 8);
            name = copy;
        } else {
            uint32_t at = u32(symbol + 4);

            if (at < 4 || at >= u32(image + strings)) {
                continue;
            }
            name = (const char *)image + strings + at;
        }
        /* a section's own name and an import's are no object of the game's */
        if (name[0] == '.' || !strncmp(name, "__imp_", 6)) {
            continue;
        }
        names_symbol_add(base + u32(header + 12) + u32(symbol + 8), 0,
                         (u32(header + 36) & SECTION_CODE) != 0, name);
    }
    names_symbols_ready();
    return 0;
}

/* a read that fails leaves the symbols unread, so the next call reads
 * again */
int native_read_symbols(void)
{
    static int done;
    char path[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, path, sizeof path);
    int failed = done                             ? 0
                 : length && length < sizeof path ? read_file(path)
                                                  : -1;

    done = !failed;
    return failed;
}
#else
#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

/* a symbol's type sits in the same bits in either class */
#define ST_TYPE(info) ((info) & 0xf)

/* whether bytes from offset on lie in a file of size bytes */
static int within(uint64_t offset, uint64_t bytes, uint64_t size)
{
    return offset <= size && bytes <= size - offset;
}

/* section i, or null unless it is a symbol table that lies in the image
 * with its strings. the image must hold its section headers. a string table
 * must end in a NUL, or a name could run past the image */
static const ElfW(Shdr) * symbol_table(const uint8_t *image, size_t size, int i)
{
    const ElfW(Ehdr) *elf = (const ElfW(Ehdr) *)image;
    const ElfW(Shdr) *sections = (const ElfW(Shdr) *)(image + elf->e_shoff);
    const ElfW(Shdr) * names;

    if (sections[i].sh_type != SHT_SYMTAB ||
        sections[i].sh_link >= elf->e_shnum) {
        return NULL;
    }
    names = &sections[sections[i].sh_link];
    return within(sections[i].sh_offset, sections[i].sh_size, size) &&
                   within(names->sh_offset, names->sh_size, size) &&
                   names->sh_size &&
                   !image[names->sh_offset + names->sh_size - 1]
               ? &sections[i]
               : NULL;
}

/* add the symbols of the ELF file at path. the result is 0 where it adds
 * them. a file that can't be read gives -1, and one with no symbol table 1.
 * neither adds a name. names_symbol answers a name's first object added,
 * and more than one source has a task_levels. so the first pass adds the
 * objects that follow task.c's STT_FILE, and the second the rest */
static int read_file(const char *path)
{
    int fd = open(path, O_RDONLY);
    struct stat st;
    int sized = fd >= 0 && fstat(fd, &st) == 0;
    size_t size = sized ? (size_t)st.st_size : 0;
    const uint8_t *image = MAP_FAILED;
    const ElfW(Ehdr) * elf;
    const ElfW(Shdr) * sections;
    int tables = 0;

    /* mmap refuses a length of 0. an empty file reads as one with no table */
    if (size) {
        image = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    }
    if (fd >= 0) {
        close(fd);
    }
    if (!sized || (size && image == MAP_FAILED)) {
        return -1;
    }
    elf = (const ElfW(Ehdr) *)image;
    if (size >= sizeof *elf &&
        within(elf->e_shoff, (uint64_t)elf->e_shnum * sizeof *sections, size)) {
        for (int i = 0; i < elf->e_shnum; i++) {
            tables += symbol_table(image, size, i) != NULL;
        }
    }
    if (!tables) {
        if (size) {
            munmap((void *)image, size);
        }
        return 1;
    }
    /* each name stays in the image, which stays mapped */
    sections = (const ElfW(Shdr) *)(image + elf->e_shoff);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < elf->e_shnum; i++) {
            const ElfW(Shdr) *table = symbol_table(image, size, i);
            const ElfW(Shdr) * strings;
            const ElfW(Sym) * symbols;
            const char *names;
            size_t count;
            int in_task_c = 0;

            if (!table) {
                continue;
            }
            strings = &sections[table->sh_link];
            symbols = (const ElfW(Sym) *)(image + table->sh_offset);
            names = (const char *)(image + strings->sh_offset);
            count = table->sh_size / sizeof(ElfW(Sym));
            for (size_t j = 0; j < count; j++) {
                const char *name = names + symbols[j].st_name;
                int type = ST_TYPE(symbols[j].st_info);
                int task_static = in_task_c && type == STT_OBJECT;

                if (symbols[j].st_name >= strings->sh_size) {
                    continue;
                }
                if (type == STT_FILE) {
                    in_task_c = !strcmp(name, "task.c");
                } else if ((type == STT_FUNC || type == STT_OBJECT) &&
                           symbols[j].st_value && task_static == !pass) {
                    names_symbol_add((uint32_t)symbols[j].st_value,
                                     (uint32_t)symbols[j].st_size,
                                     type == STT_FUNC, name);
                }
            }
        }
    }
    names_symbols_ready();
    return 0;
}

/* a read that fails leaves the symbols unread, so the next call reads
 * again */
int native_read_symbols(void)
{
    static int done;
    int failed = done ? 0 : read_file("/proc/self/exe");

    done = !failed;
    return failed;
}
#endif

uint32_t native_name_id(void *function)
{
    return names_name_id((uint32_t)(uintptr_t)function);
}

char *native_symbol(const char *name)
{
    native_read_symbols();
    return native_widen(names_symbol(name));
}
