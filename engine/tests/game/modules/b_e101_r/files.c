/* modules/b_e101_r/files.c: where E-101 mkII's files load, and the actions
 * and objects that point into them */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_e101_r/files.h"
#include "system/binary.h"
#include "system/loader.h"
#include "system/must_load.h"

/* a console's word holds its pointers */
#if __SIZEOF_POINTER__ == 8
#define Uint32 unsigned long long
#endif
#include "b_e101_r/files.c"
#undef Uint32

static _Alignas(32) Uint8 room[128];
static struct pvb_texlist bank;
static char order[256];
Uint8 *e101_r_bss_end;

int loader_must_read_file(char *name, void *dest)
{
    CHECK_PTR(dest, room + 32);
    strcat(order, name);
    strcat(order, " ");
    return 0;
}

struct pvb_texlist *pvb_load(void *file)
{
    CHECK_PTR(file, room + 32);
    strcat(order, "textures ");
    return &bank;
}

Bool njb_relocate(void *file)
{
    CHECK_PTR(file, room + 32);
    strcat(order, "relocate ");
    return TRUE;
}

void pvb_release(struct pvb_texlist *textures)
{
    CHECK_PTR(textures, &bank);
    strcat(order, "release ");
}

TEST(files_load_past_the_module_in_turn)
{
    int i;

    for (i = 1; i <= 32; i += 31) { /* rounded up to 32 bytes */
        order[0] = 0;
        e101_r_bss_end = room + i;
        e101_r_load();
        CHECK_STR(order, "E101R.PB textures E101R.NB relocate ");
        CHECK_PTR(e101_r_models, room + 32);
        CHECK_PTR(e101_r_texlist, &bank);
        e101_r_release();
        CHECK_PTR(e101_r_texlist, NULL);
        CHECK_STR(order, "E101R.PB textures E101R.NB relocate release ");
    }
}

TEST(actions_point_into_the_models)
{
    struct {
        struct njb_action *offsets;
        NJS_ACTION *action;
    } cases[] = {{&dash_offsets, &e101_mk2_dash_action},
                 {&swat1_offsets, &e101_mk2_swat1_action},
                 {&swat0_offsets, &e101_mk2_swat0_action},
                 {&dash_end_offsets, &e101_mk2_dash_end_action},
                 {&hurt_offsets, &e101_mk2_hurt_action},
                 {&hurt_dashing_offsets, &e101_mk2_hurt_dashing_action},
                 {&beam_offsets, &e101_mk2_beam_action},
                 {&defeat_offsets, &e101_mk2_defeat_action},
                 {&hover_offsets, &e101_mk2_hover_action}};
    int i;

    for (i = 0; i < 9; i++) {
        cases[i].offsets->object = 1 + i;
        cases[i].offsets->motion = 50 + i;
    }
    e101_r_bss_end = room + 32;
    e101_r_load();
    for (i = 0; i < 9; i++) {
        CHECK_PTR(cases[i].action->object, room + 33 + i);
        CHECK_PTR(cases[i].action->motion, room + 82 + i);
    }
}

TEST(trail_objects_point_into_the_models)
{
    trail_0_template.model = (NJS_MODEL *)4;
    trail_0_template.child = (NJS_OBJECT *)8;
    trail_0_template.pos[0] = 1.5F;
    trail_1_template.model = (NJS_MODEL *)12;
    trail_1_template.child = (NJS_OBJECT *)16;
    trail_1_template.pos[0] = 2.5F;
    e101_r_bss_end = room + 32;
    e101_r_load();
    CHECK_PTR(e101_mk2_trail_0_object.model, room + 36);
    CHECK_PTR(e101_mk2_trail_0_object.child, room + 40);
    CHECK_FLOAT(e101_mk2_trail_0_object.pos[0], 1.5F);
    CHECK_PTR(e101_mk2_trail_1_object.model, room + 44);
    CHECK_PTR(e101_mk2_trail_1_object.child, room + 48);
    CHECK_FLOAT(e101_mk2_trail_1_object.pos[0], 2.5F);
    CHECK_PTR(trail_0_template.model, (void *)4); /* it can load again */
}
