/* NJB model and motion banks, and PVB texture banks, src/system/binary.c:
 * each version but 4 refused, each kind of top-level run and each kind of
 * block in it, the offsets each block turns to pointers and the fields it
 * leaves, offsets of 0 kept null, offsets counted from each run's own
 * start, blocks padded to 4 bytes, motion data lists of 1 to 4 factors and
 * of odd lengths, and a PVB bank's load and release, with each allocation
 * failing.
 *
 * the bank code turns pointers to ints and back, as the console's 32-bit
 * addresses allow, so a bank lives at a low address the test maps. the
 * records have the host's layouts: their pointers take 8 bytes */
#include "check.h"

#include <string.h>

#include "system/binary.c"

/* ---- the heap ----------------------------------------------------------- */

static unsigned char blocks[8][4096] __attribute__((aligned(64)));
static int allocs;
static int alloc_sizes[8];
static int fail_alloc = -1;
static void *freed[8];
static int frees;

void *heap_alloc(int size)
{
    int index = allocs++;

    alloc_sizes[index & 7] = size;
    if (index == fail_alloc) {
        return NULL;
    }
    memset(blocks[index & 7], 0xcd, sizeof blocks[0]);
    return blocks[index & 7];
}

void heap_free(void *block)
{
    freed[frees++ & 7] = block;
}

/* ---- Ninja's textures --------------------------------------------------- */

struct info_call {
    NJS_TEXINFO *info;
    Uint16 *tex;
    Sint32 type;
    Sint32 width;
    Sint32 height;
};
static struct info_call info_calls[8];
static int info_count;

struct name_call {
    NJS_TEXNAME *name;
    void *addr;
    Uint32 global_index;
    Uint32 attr;
};
static struct name_call name_calls[8];
static int name_count;
static NJS_TEXLIST *loaded;
static int loads;
static NJS_TEXLIST *released;
static int releases;
/* the order of the release and the frees */
static int release_at_frees;

void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *tex, Sint32 type,
                      Sint32 width, Sint32 height)
{
    struct info_call call = {info, tex, type, width, height};

    info_calls[info_count++ & 7] = call;
}

void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex,
                      Uint32 attr)
{
    struct name_call call = {texname, addr, globalIndex, attr};

    name_calls[name_count++ & 7] = call;
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    loaded = texlist;
    loads++;
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released = texlist;
    releases++;
    release_at_frees = frees;
    return 1;
}

/* ---- building banks ----------------------------------------------------- */

#define BANK_ADDRESS 0x10000000UL
#define BANK_SIZE 0x10000

static Uint8 *bank;
static Uint8 *at;

/* the bank's memory, mapped once a case and cleared for each bank */
static void bank_map(void)
{
    if (bank == NULL) {
        bank = host_map(BANK_ADDRESS, BANK_SIZE);
    }
    memset(bank, 0, BANK_SIZE);
}

static void bank_start(Sint8 version)
{
    struct njb_header *header;

    bank_map();
    at = bank;
    header = (struct njb_header *)at;
    memcpy(header->magic, "NJB", 3);
    header->version = version;
    header->count = 0;
    at += sizeof *header;
}

static struct njb_block *block_open(Uint16 kind)
{
    struct njb_block *block = (struct njb_block *)at;

    block->kind = kind;
    block->count = 0;
    block->size = 0;
    at += sizeof *block;
    return block;
}

/* the block's size, then 4-byte padding, with filler in the pad */
static void block_close(struct njb_block *block)
{
    block->size = (Sint32)(at - (Uint8 *)(block + 1));
    while ((Uint32)(size_t)at & 3) {
        *at++ = 0xee;
    }
}

static void bank_end(void)
{
    block_open(NJB_END);
}

/* room in the bank for n records of type, to fill in */
#define PLACE(type, n)                                                         \
    ((type *)memset((at += sizeof(type) * (n)) - sizeof(type) * (n), 0,        \
                    sizeof(type) * (n)))

/* an offset, as a bank stores it in a pointer's place */
#define OFF(n) ((void *)(size_t)(n))
/* where an offset from base points once relocated */
#define AT(base, n) ((void *)((Uint8 *)(base) + (n)))

/* ---- the header --------------------------------------------------------- */

TEST(relocate_refuses_any_version_but_4)
{
    static const Sint8 versions[] = {0, 1, 2, 3, 5, 6, -1, 127, -128};
    int i;

    for (i = 0; i < (int)sizeof versions; i++) {
        struct njb_block *run;
        NJS_OBJECT *object;
        Uint8 copy[256];

        bank_start(versions[i]);
        run = block_open(NJB_MODEL_RUN);
        {
            struct njb_block *inner = block_open(NJB_OBJECTS);

            object = PLACE(NJS_OBJECT, 1);
            object->model = OFF(0x10);
            block_close(inner);
        }
        block_close(run);
        bank_end();
        memcpy(copy, bank, sizeof copy);
        CHECK_INT(njb_relocate(bank), FALSE);
        CHECK_MEM(bank, copy, sizeof copy);
    }
}

TEST(relocate_an_empty_bank)
{
    bank_start(4);
    bank_end();
    CHECK_INT(njb_relocate(bank), TRUE);
}

TEST(relocate_ignores_the_magic_and_count)
{
    bank_start(4);
    memcpy(bank, "XYZ", 3);
    ((struct njb_header *)bank)->count = -5;
    bank_end();
    CHECK_INT(njb_relocate(bank), TRUE);
}

/* ---- model runs --------------------------------------------------------- */

TEST(objects_turn_offsets_to_pointers)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_OBJECT *objects;
    Uint8 *base;

    bank_start(4);
    run = block_open(NJB_MODEL_RUN);
    base = at;
    inner = block_open(NJB_OBJECTS);
    objects = PLACE(NJS_OBJECT, 2);
    objects[0].evalflags = 0x1234;
    objects[0].model = OFF(0x40);
    objects[0].child = OFF(0x80);
    objects[0].sibling = OFF(0);
    objects[0].pos[1] = 2.5F;
    objects[0].ang[2] = 0x4000;
    objects[1].model = OFF(0);
    objects[1].child = OFF(0);
    objects[1].sibling = OFF(0x8);
    block_close(inner);
    block_close(run);
    bank_end();
    CHECK_INT(njb_relocate(bank), TRUE);
    CHECK_PTR(objects[0].model, AT(base, 0x40));
    CHECK_PTR(objects[0].child, AT(base, 0x80));
    CHECK_PTR(objects[0].sibling, NULL);
    CHECK_INT(objects[0].evalflags, 0x1234);
    CHECK_FLOAT(objects[0].pos[1], 2.5F);
    CHECK_INT(objects[0].ang[2], 0x4000);
    CHECK_PTR(objects[1].model, NULL);
    CHECK_PTR(objects[1].child, NULL);
    CHECK_PTR(objects[1].sibling, AT(base, 0x8));
}

TEST(models_turn_offsets_to_pointers)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_MODEL *models;
    Uint8 *base;

    bank_start(4);
    run = block_open(NJB_MODEL_RUN);
    base = at;
    inner = block_open(NJB_MODELS);
    models = PLACE(NJS_MODEL, 2);
    models[0].points = OFF(0x10);
    models[0].normals = OFF(0x20);
    models[0].meshsets = OFF(0x30);
    models[0].mats = OFF(0x40);
    models[0].nbPoint = 7;
    models[0].nbMeshset = 3;
    models[0].r = 9.0F;
    models[1].mats = OFF(0x4);
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_PTR(models[0].points, AT(base, 0x10));
    CHECK_PTR(models[0].normals, AT(base, 0x20));
    CHECK_PTR(models[0].meshsets, AT(base, 0x30));
    CHECK_PTR(models[0].mats, AT(base, 0x40));
    CHECK_INT(models[0].nbPoint, 7);
    CHECK_INT(models[0].nbMeshset, 3);
    CHECK_FLOAT(models[0].r, 9.0F);
    CHECK_PTR(models[1].points, NULL);
    CHECK_PTR(models[1].normals, NULL);
    CHECK_PTR(models[1].meshsets, NULL);
    CHECK_PTR(models[1].mats, AT(base, 0x4));
}

TEST(meshsets_turn_offsets_to_pointers)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_MESHSET *meshsets;
    Uint8 *base;

    bank_start(4);
    run = block_open(NJB_MODEL_RUN);
    base = at;
    inner = block_open(NJB_MESHSETS);
    meshsets = PLACE(NJS_MESHSET, 2);
    meshsets[0].type_matId = 0x4003;
    meshsets[0].nbMesh = 12;
    meshsets[0].meshes = OFF(0x100);
    meshsets[0].attrs = OFF(0x200);
    meshsets[0].normals = OFF(0x300);
    meshsets[0].vertcolor = OFF(0x400);
    meshsets[0].vertuv = OFF(0x500);
    meshsets[1].attrs = OFF(0x24);
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_PTR(meshsets[0].meshes, AT(base, 0x100));
    CHECK_PTR(meshsets[0].attrs, AT(base, 0x200));
    CHECK_PTR(meshsets[0].normals, AT(base, 0x300));
    CHECK_PTR(meshsets[0].vertcolor, AT(base, 0x400));
    CHECK_PTR(meshsets[0].vertuv, AT(base, 0x500));
    CHECK_INT(meshsets[0].type_matId, 0x4003);
    CHECK_INT(meshsets[0].nbMesh, 12);
    CHECK_PTR(meshsets[1].meshes, NULL);
    CHECK_PTR(meshsets[1].attrs, AT(base, 0x24));
    CHECK_PTR(meshsets[1].vertuv, NULL);
}

TEST(model_runs_leave_the_other_kinds)
{
    static const Uint16 kinds[] = {NJB_STRIPS, NJB_POINTS, NJB_NORMALS, NJB_UVS,
                                   NJB_MATERIALS, 8, 0xffff};
    struct njb_block *run;
    Uint8 *data[7];
    Uint8 copy[7][32];
    int i;

    bank_start(4);
    run = block_open(NJB_MODEL_RUN);
    for (i = 0; i < 7; i++) {
        struct njb_block *inner = block_open(kinds[i]);
        int k;

        data[i] = at;
        for (k = 0; k < 32; k++) {
            at[k] = (Uint8)(k * 7 + i + 1);
        }
        at += 32;
        memcpy(copy[i], data[i], 32);
        block_close(inner);
    }
    block_close(run);
    bank_end();
    njb_relocate(bank);
    for (i = 0; i < 7; i++) {
        CHECK_MEM(data[i], copy[i], 32);
    }
}

TEST(blocks_pad_to_4_bytes)
{
    /* a block of 1, 2, 3 and 5 bytes, each before objects, which still
     * relocate where the padding puts them */
    static const int sizes[] = {1, 2, 3, 5, 4, 0};
    int i;

    for (i = 0; i < (int)(sizeof sizes / sizeof sizes[0]); i++) {
        struct njb_block *run;
        struct njb_block *inner;
        NJS_OBJECT *object;
        Uint8 *base;

        bank_start(4);
        run = block_open(NJB_MODEL_RUN);
        base = at;
        inner = block_open(NJB_STRIPS);
        memset(at, 0x11, (size_t)sizes[i]);
        at += sizes[i];
        block_close(inner);
        inner = block_open(NJB_OBJECTS);
        object = PLACE(NJS_OBJECT, 1);
        object->child = OFF(0x30);
        block_close(inner);
        block_close(run);
        bank_end();
        njb_relocate(bank);
        CHECK_PTR(object->child, AT(base, 0x30));
    }
}

TEST(offsets_count_from_each_runs_start)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_OBJECT *first;
    NJS_OBJECT *second;
    Uint8 *base1;
    Uint8 *base2;

    bank_start(4);
    run = block_open(NJB_MODEL_RUN);
    base1 = at;
    inner = block_open(NJB_OBJECTS);
    first = PLACE(NJS_OBJECT, 1);
    first->model = OFF(0x20);
    block_close(inner);
    block_close(run);
    run = block_open(NJB_MODEL_RUN);
    base2 = at;
    inner = block_open(NJB_STRIPS);
    at += 16;
    block_close(inner);
    inner = block_open(NJB_OBJECTS);
    second = PLACE(NJS_OBJECT, 1);
    second->model = OFF(0x20);
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_PTR(first->model, AT(base1, 0x20));
    CHECK_PTR(second->model, AT(base2, 0x20));
    CHECK(base1 != base2);
}

TEST(top_level_runs_of_other_kinds_are_skipped)
{
    static const Uint16 kinds[] = {2, 5, 6, 0x100, 0xffff};
    int i;

    for (i = 0; i < 5; i++) {
        struct njb_block *run;
        struct njb_block *inner;
        NJS_OBJECT *object;
        Uint8 *base;

        bank_start(4);
        run = block_open(kinds[i]);
        inner = block_open(NJB_OBJECTS);
        object = PLACE(NJS_OBJECT, 1);
        object->model = OFF(0x10);
        block_close(inner);
        block_close(run);
        /* the run after it still relocates */
        run = block_open(NJB_MODEL_RUN);
        base = at;
        inner = block_open(NJB_OBJECTS);
        PLACE(NJS_OBJECT, 1)->model = OFF(0x18);
        block_close(inner);
        block_close(run);
        bank_end();
        CHECK_INT(njb_relocate(bank), TRUE);
        CHECK_PTR(object->model, OFF(0x10));
        CHECK_PTR(((NJS_OBJECT *)(base + sizeof(struct njb_block)))->model,
                  AT(base, 0x18));
    }
}

/* ---- motion runs -------------------------------------------------------- */

TEST(motions_point_past_their_lists_head)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_MOTION *motions;
    Uint8 *base;

    bank_start(4);
    run = block_open(NJB_MOTION_RUN);
    base = at;
    inner = block_open(NJB_MOTIONS);
    motions = PLACE(NJS_MOTION, 3);
    motions[0].mdata = OFF(0x40);
    motions[0].nbFrame = 60;
    motions[0].type = NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1;
    motions[0].inp_fn = 2;
    motions[1].mdata = OFF(0);
    motions[2].mdata = OFF(0x4);
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_PTR(motions[0].mdata, AT(base, 0x40 + MDATA_HEAD));
    CHECK_INT(motions[0].nbFrame, 60);
    CHECK_INT(motions[0].type, NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1);
    CHECK_INT(motions[0].inp_fn, 2);
    CHECK_PTR(motions[1].mdata, NULL);
    CHECK_PTR(motions[2].mdata, AT(base, 0x4 + MDATA_HEAD));
}

/* a motion data list's head: its entries' words and its factor count */
static void list_head(int words, int factors)
{
    int *head = PLACE(int, 2);

    head[0] = words;
    head[1] = factors;
}

TEST(mdata_lists_of_1_to_4_factors)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_MDATA1 *one;
    NJS_MDATA2 *two;
    NJS_MDATA3 *three;
    NJS_MDATA4 *four;
    Uint8 *base;
    int i;

    bank_start(4);
    run = block_open(NJB_MOTION_RUN);
    base = at;
    inner = block_open(NJB_MDATA);
    list_head(4, 1);
    one = PLACE(NJS_MDATA1, 2);
    one[0].p[0] = OFF(0x100);
    one[0].nb[0] = 5;
    one[1].p[0] = OFF(0);
    one[1].nb[0] = 6;
    list_head(8, 2);
    two = PLACE(NJS_MDATA2, 2);
    two[0].p[0] = OFF(0x200);
    two[0].p[1] = OFF(0x210);
    two[0].nb[1] = 7;
    two[1].p[1] = OFF(0x220);
    list_head(6, 3);
    three = PLACE(NJS_MDATA3, 1);
    for (i = 0; i < 3; i++) {
        three->p[i] = OFF(0x300 + 0x10 * i);
        three->nb[i] = (Uint32)(10 + i);
    }
    list_head(16, 4);
    four = PLACE(NJS_MDATA4, 2);
    for (i = 0; i < 4; i++) {
        four[0].p[i] = OFF(0x400 + 0x10 * i);
        four[1].p[i] = i == 2 ? OFF(0) : OFF(0x500 + 0x10 * i);
        four[1].nb[i] = (Uint32)(20 + i);
    }
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_PTR(one[0].p[0], AT(base, 0x100));
    CHECK_INT(one[0].nb[0], 5);
    CHECK_PTR(one[1].p[0], NULL);
    CHECK_INT(one[1].nb[0], 6);
    CHECK_PTR(two[0].p[0], AT(base, 0x200));
    CHECK_PTR(two[0].p[1], AT(base, 0x210));
    CHECK_INT(two[0].nb[1], 7);
    CHECK_PTR(two[1].p[0], NULL);
    CHECK_PTR(two[1].p[1], AT(base, 0x220));
    for (i = 0; i < 3; i++) {
        CHECK_PTR(three->p[i], AT(base, 0x300 + 0x10 * i));
        CHECK_INT(three->nb[i], 10 + i);
    }
    for (i = 0; i < 4; i++) {
        CHECK_PTR(four[0].p[i], AT(base, 0x400 + 0x10 * i));
        CHECK_PTR(four[1].p[i], i == 2 ? NULL : AT(base, 0x500 + 0x10 * i));
        CHECK_INT(four[1].nb[i], 20 + i);
    }
}

/* an mdata block of one list, its entries' p filled with offsets of 8, then
 * a sentinel NJS_MDATA4 after it that tells how far the list reached */
static int entries_relocated(int factors, int words, int room)
{
    struct njb_block *run;
    struct njb_block *inner;
    static const size_t sizes[] = {0, sizeof(NJS_MDATA1), sizeof(NJS_MDATA2),
                                   sizeof(NJS_MDATA3), sizeof(NJS_MDATA4)};
    Uint8 *entries;
    Uint8 *base;
    int count = 0;
    int e;

    bank_start(4);
    run = block_open(NJB_MOTION_RUN);
    base = at;
    inner = block_open(NJB_MDATA);
    list_head(words, factors);
    entries = at;
    for (e = 0; e < room; e++) {
        void **p = (void **)(entries + sizes[factors] * e);
        int f;

        memset(p, 0, sizes[factors]);
        for (f = 0; f < factors; f++) {
            p[f] = OFF(8);
        }
    }
    at += sizes[factors] * room;
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    for (e = 0; e < room; e++) {
        void **p = (void **)(entries + sizes[factors] * e);

        if (p[0] == AT(base, 8)) {
            count++;
        }
    }
    return count;
}

TEST(mdata_words_round_up_to_whole_entries)
{
    /* each entry is two words a factor. a list of 0 words has none, and a
     * part of an entry makes a whole one */
    CHECK_INT(entries_relocated(1, 0, 3), 0);
    CHECK_INT(entries_relocated(1, 1, 3), 1);
    CHECK_INT(entries_relocated(1, 2, 3), 1);
    CHECK_INT(entries_relocated(1, 3, 3), 2);
    CHECK_INT(entries_relocated(1, 6, 3), 3);
    CHECK_INT(entries_relocated(2, 1, 3), 1);
    CHECK_INT(entries_relocated(2, 4, 3), 1);
    CHECK_INT(entries_relocated(2, 5, 3), 2);
    CHECK_INT(entries_relocated(3, 6, 3), 1);
    CHECK_INT(entries_relocated(3, 7, 3), 2);
    CHECK_INT(entries_relocated(4, 8, 3), 1);
    CHECK_INT(entries_relocated(4, 9, 3), 2);
    CHECK_INT(entries_relocated(4, -1, 3), 0);
}

TEST(mdata_list_of_another_factor_count_skips_its_head)
{
    /* a factor count of 0 or 5 relocates nothing and reads its entries as
     * the next lists' heads. here its entry is a head of 0 words, then a
     * 1-factor list */
    static const int counts[] = {0, 5, -1};
    int i;

    for (i = 0; i < 3; i++) {
        struct njb_block *run;
        struct njb_block *inner;
        NJS_MDATA1 *one;
        Uint8 *base;

        bank_start(4);
        run = block_open(NJB_MOTION_RUN);
        base = at;
        inner = block_open(NJB_MDATA);
        list_head(2, counts[i]);
        list_head(2, 1);
        one = PLACE(NJS_MDATA1, 1);
        one->p[0] = OFF(0x60);
        block_close(inner);
        block_close(run);
        bank_end();
        njb_relocate(bank);
        CHECK_PTR(one->p[0], AT(base, 0x60));
    }
}

TEST(motion_runs_leave_keys_and_actions)
{
    static const Uint16 kinds[] = {NJB_POS_KEYS, NJB_ANG_KEYS, NJB_ACTIONS, 5,
                                   7};
    int i;

    for (i = 0; i < 5; i++) {
        struct njb_block *run;
        struct njb_block *inner;
        NJS_ACTION *actions;

        bank_start(4);
        run = block_open(NJB_MOTION_RUN);
        inner = block_open(kinds[i]);
        actions = PLACE(NJS_ACTION, 2);
        actions[0].object = OFF(0x10);
        actions[0].motion = OFF(0x20);
        actions[1].motion = OFF(0x30);
        block_close(inner);
        block_close(run);
        bank_end();
        njb_relocate(bank);
        CHECK_PTR(actions[0].object, OFF(0x10));
        CHECK_PTR(actions[0].motion, OFF(0x20));
        CHECK_PTR(actions[1].motion, OFF(0x30));
    }
}

/* ---- action runs -------------------------------------------------------- */

TEST(actions_relocate_the_motion_and_keep_the_objects_offset)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_ACTION *actions;
    Uint8 *base;

    bank_start(4);
    run = block_open(NJB_ACTION_RUN);
    base = at;
    inner = block_open(NJB_ACTIONS);
    actions = PLACE(NJS_ACTION, 2);
    actions[0].object = OFF(0x10);
    actions[0].motion = OFF(0x20);
    actions[1].object = OFF(0);
    actions[1].motion = OFF(0);
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_PTR(actions[0].object, OFF(0x10));
    CHECK_PTR(actions[0].motion, AT(base, 0x20));
    CHECK_PTR(actions[1].motion, NULL);
}

TEST(action_runs_also_hold_mdata_and_motions)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_MOTION *motion;
    NJS_MDATA2 *two;
    Uint8 *base;
    Uint8 *keys;
    Uint8 copy[16];

    bank_start(4);
    run = block_open(NJB_ACTION_RUN);
    base = at;
    inner = block_open(NJB_POS_KEYS);
    keys = at;
    memset(at, 0x42, 16);
    *(void **)at = OFF(0x8);
    at += 16;
    memcpy(copy, keys, 16);
    block_close(inner);
    inner = block_open(NJB_ANG_KEYS);
    *(void **)at = OFF(0x8);
    at += 8;
    block_close(inner);
    inner = block_open(NJB_MDATA);
    list_head(4, 2);
    two = PLACE(NJS_MDATA2, 1);
    two->p[0] = OFF(0x70);
    two->p[1] = OFF(0x78);
    block_close(inner);
    inner = block_open(NJB_MOTIONS);
    motion = PLACE(NJS_MOTION, 1);
    motion->mdata = OFF(0x30);
    block_close(inner);
    block_close(run);
    bank_end();
    njb_relocate(bank);
    CHECK_MEM(keys, copy, 16);
    CHECK_PTR(two->p[0], AT(base, 0x70));
    CHECK_PTR(two->p[1], AT(base, 0x78));
    CHECK_PTR(motion->mdata, AT(base, 0x30 + MDATA_HEAD));
}

TEST(every_kind_of_run_in_one_bank)
{
    struct njb_block *run;
    struct njb_block *inner;
    NJS_OBJECT *object;
    NJS_MOTION *motion;
    NJS_ACTION *action;
    Uint8 *bases[3];

    bank_start(4);
    run = block_open(NJB_MODEL_RUN);
    bases[0] = at;
    inner = block_open(NJB_OBJECTS);
    object = PLACE(NJS_OBJECT, 1);
    object->sibling = OFF(0x28);
    block_close(inner);
    block_close(run);
    run = block_open(NJB_MOTION_RUN);
    bases[1] = at;
    inner = block_open(NJB_MOTIONS);
    motion = PLACE(NJS_MOTION, 1);
    motion->mdata = OFF(0x18);
    block_close(inner);
    block_close(run);
    run = block_open(NJB_ACTION_RUN);
    bases[2] = at;
    inner = block_open(NJB_ACTIONS);
    action = PLACE(NJS_ACTION, 1);
    action->motion = OFF(0x38);
    block_close(inner);
    block_close(run);
    bank_end();
    /* past the end: never read */
    run = block_open(NJB_MODEL_RUN);
    inner = block_open(NJB_OBJECTS);
    PLACE(NJS_OBJECT, 1)->model = OFF(0x99);
    block_close(inner);
    block_close(run);
    CHECK_INT(njb_relocate(bank), TRUE);
    CHECK_PTR(object->sibling, AT(bases[0], 0x28));
    CHECK_PTR(motion->mdata, AT(bases[1], 0x18 + MDATA_HEAD));
    CHECK_PTR(action->motion, AT(bases[2], 0x38));
    CHECK_PTR(((NJS_OBJECT *)(at - sizeof(NJS_OBJECT)))->model, OFF(0x99));
}

/* ---- PVB banks ---------------------------------------------------------- */

static struct pvb_texture *pvb_bank(int count)
{
    struct pvb_header *header;
    struct pvb_texture *textures;
    int i;

    bank_map();
    header = (struct pvb_header *)bank;
    memcpy(header->magic, "PVB", 3);
    header->version = 1;
    header->count = (Uint16)count;
    textures = (struct pvb_texture *)(header + 1);
    for (i = 0; i < count; i++) {
        textures[i].offset = 0x100 + 0x40 * (Uint32)i;
        textures[i].type = 0x100 + i;
        textures[i].global_index = 5000 + (Uint32)i;
        textures[i].width = (Sint16)(8 << i);
        textures[i].height = (Sint16)(16 << i);
    }
    return textures;
}

TEST(pvb_load_sets_up_each_texture)
{
    struct pvb_texlist *textures;
    int i;

    pvb_bank(3);
    textures = pvb_load(bank);
    CHECK_PTR(textures, blocks[0]);
    CHECK_INT(alloc_sizes[0], sizeof(struct pvb_texlist));
    CHECK_INT(alloc_sizes[1], 3 * sizeof(NJS_TEXINFO));
    CHECK_INT(alloc_sizes[2], 3 * sizeof(NJS_TEXNAME));
    CHECK_PTR(textures->info, blocks[1]);
    CHECK_PTR(textures->names, blocks[2]);
    CHECK_PTR(textures->texlist.textures, textures->names);
    CHECK_INT(textures->texlist.nbTexture, 3);
    CHECK_INT(info_count, 3);
    CHECK_INT(name_count, 3);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(info_calls[i].info, &textures->info[i]);
        CHECK_PTR(info_calls[i].tex, bank + 0x100 + 0x40 * i);
        CHECK_INT(info_calls[i].type, 0x100 + i);
        CHECK_INT(info_calls[i].width, 8 << i);
        CHECK_INT(info_calls[i].height, 16 << i);
        CHECK_PTR(name_calls[i].name, &textures->names[i]);
        CHECK_PTR(name_calls[i].addr, &textures->info[i]);
        CHECK_INT(name_calls[i].global_index, 5000 + i);
        CHECK_INT(name_calls[i].attr,
                  NJD_TEXATTR_TYPE_MEMORY | NJD_TEXATTR_GLOBALINDEX);
    }
    CHECK_INT(loads, 1);
    CHECK_PTR(loaded, &textures->texlist);
    CHECK_INT(frees, 0);
}

TEST(pvb_load_signed_sizes_pass_as_they_are)
{
    struct pvb_texture *texture = pvb_bank(1);

    texture->width = -1;
    texture->height = (Sint16)0x8000;
    texture->offset = 0;
    pvb_load(bank);
    CHECK_INT(info_calls[0].width, -1);
    CHECK_INT(info_calls[0].height, -32768);
    CHECK_PTR(info_calls[0].tex, bank);
}

TEST(pvb_load_of_no_textures)
{
    struct pvb_texlist *textures;

    pvb_bank(0);
    textures = pvb_load(bank);
    CHECK(textures != NULL);
    CHECK_INT(textures->texlist.nbTexture, 0);
    CHECK_INT(alloc_sizes[1], 0);
    CHECK_INT(info_count, 0);
    CHECK_INT(loads, 1);
}

TEST(pvb_load_of_the_most_textures)
{
    /* the count is unsigned: 0xffff textures, though the test reads none */
    struct pvb_header *header;

    pvb_bank(0);
    header = (struct pvb_header *)bank;
    header->count = 0xffff;
    fail_alloc = 2;
    CHECK_PTR(pvb_load(bank), NULL);
    CHECK_INT(alloc_sizes[1], 0xffff * (int)sizeof(NJS_TEXINFO));
    CHECK_INT(alloc_sizes[2], 0xffff * (int)sizeof(NJS_TEXNAME));
}

TEST(pvb_load_without_room_for_info)
{
    pvb_bank(2);
    fail_alloc = 1;
    CHECK_PTR(pvb_load(bank), NULL);
    /* the record alone goes back */
    CHECK_INT(frees, 1);
    CHECK_PTR(freed[0], blocks[0]);
    CHECK_INT(allocs, 2);
    CHECK_INT(info_count, 0);
    CHECK_INT(loads, 0);
}

TEST(pvb_load_without_room_for_names)
{
    pvb_bank(2);
    fail_alloc = 2;
    CHECK_PTR(pvb_load(bank), NULL);
    CHECK_INT(frees, 2);
    CHECK_PTR(freed[0], blocks[1]);
    CHECK_PTR(freed[1], blocks[0]);
    CHECK_INT(info_count, 0);
    CHECK_INT(loads, 0);
}

TEST(pvb_release_of_null)
{
    pvb_release(NULL);
    CHECK_INT(releases, 0);
    CHECK_INT(frees, 0);
}

TEST(pvb_release_releases_then_frees)
{
    struct pvb_texlist *textures;

    pvb_bank(2);
    textures = pvb_load(bank);
    pvb_release(textures);
    CHECK_INT(releases, 1);
    CHECK_PTR(released, &textures->texlist);
    CHECK_INT(release_at_frees, 0);
    CHECK_INT(frees, 3);
    CHECK_PTR(freed[0], blocks[1]);
    CHECK_PTR(freed[1], blocks[2]);
    CHECK_PTR(freed[2], blocks[0]);
}

TEST(pvb_release_skips_null_arrays)
{
    static struct pvb_texlist textures;

    pvb_clear(&textures);
    pvb_release(&textures);
    CHECK_INT(releases, 1);
    CHECK_INT(frees, 1);
    CHECK_PTR(freed[0], &textures);
    textures.info = (NJS_TEXINFO *)blocks[5];
    pvb_release(&textures);
    CHECK_INT(frees, 3);
    CHECK_PTR(freed[1], blocks[5]);
    textures.info = NULL;
    textures.names = (NJS_TEXNAME *)blocks[6];
    pvb_release(&textures);
    CHECK_INT(frees, 5);
    CHECK_PTR(freed[3], blocks[6]);
}

TEST(pvb_alloc_without_room)
{
    fail_alloc = 0;
    CHECK_PTR(pvb_alloc(), NULL);
}

TEST(pvb_alloc_clears_the_record)
{
    struct pvb_texlist *textures = pvb_alloc();

    CHECK_PTR(textures->texlist.textures, NULL);
    CHECK_INT(textures->texlist.nbTexture, 0);
    CHECK_PTR(textures->info, NULL);
    CHECK_PTR(textures->names, NULL);
}
