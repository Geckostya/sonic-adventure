/* src/draw/state.c: Ninja's draw state, and a sprite's animation */
#include <string.h>

#include "check.h"

#include "draw/state.c"

#include "fakes/xmtrx.h"

static char calls[256];
static NJS_ARGB color;
static Uint32 control, attr_and, attr_or;

static void call(const char *name)
{
    strcat(calls, name);
}

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

void draw_control_save(void)
{
    call("control save;");
}

void draw_attr_save(void)
{
    call("attr save;");
}

void draw_control_restore(void)
{
    call("control restore;");
}

void draw_attr_restore(void)
{
    call("attr restore;");
}

void draw_control_set(Uint32 flags)
{
    control |= flags;
}

void draw_control_clear(Uint32 flags)
{
    control &= ~flags;
}

void njControl3D(Uint32 flag)
{
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
    attr_and = and_attr;
    attr_or = or_attr;
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    color = *mat;
}

static NJS_SPRITE sprite;
static int drawn, drawn_frame;
static NJS_POINT3 at;
static NJS_VECTOR x_way;

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};

    CHECK_PTR(sp, &sprite);
    CHECK_INT(attr, 0x55);
    drawn++;
    drawn_frame = n;
    njCalcPoint(NULL, &zero, &at);
    njCalcVector(NULL, &x, &x_way);
}

TEST(both_states_save_and_restore)
{
    draw_state_save();
    CHECK_CALLS("control save;attr save;");
    color.a = 5.0F;
    draw_state_restore();
    CHECK_CALLS("control restore;attr restore;");
    CHECK_FLOAT(color.a, 0.0F);
    CHECK_FLOAT(color.r, 0.0F);
    CHECK_FLOAT(color.g, 0.0F);
    CHECK_FLOAT(color.b, 0.0F);
}

TEST(a_constant_attribute_clears_and_sets)
{
    draw_constant_attr(0x0f, 0x100);
    CHECK_INT(control, NJD_CONTROL_3D_CONSTANT_ATTR);
    CHECK_INT(attr_and, 0xfffffff0);
    CHECK_INT(attr_or, 0x100);
}

TEST(translucent_is_white_at_an_alpha)
{
    control = NJD_CONTROL_3D_OFFSET_MATERIAL;
    draw_translucent(0.25F);
    CHECK_INT(control,
              NJD_CONTROL_3D_CONSTANT_MATERIAL | NJD_CONTROL_3D_CONSTANT_ATTR);
    CHECK_INT(attr_and, 0xffffffff);
    CHECK_INT(attr_or, NJD_FLAG_USE_ALPHA);
    CHECK_FLOAT(color.a, 0.25F);
    CHECK_FLOAT(color.r, 1.0F);
    CHECK_FLOAT(color.g, 1.0F);
    CHECK_FLOAT(color.b, 1.0F);
}

static struct task task;
static struct task_work work;
static struct sprite_anim record;
static NJS_MATRIX stack[8];

static void anim_begin(int count)
{
    struct sprite_anim_arg arg = {(Sint16)count, &sprite, 0x55};

    njInitMatrix(stack, 8, 0);
    task.work = &work;
    task.motion = (struct task_motion *)&record;
    record.frame = 7;
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    CHECK_INT(sprite_anim_desc.size, sizeof(struct sprite_anim));
    sprite_anim_init(&task, &arg);
}

TEST(an_animation_goes_round_its_frames)
{
    int i;

    anim_begin(3);
    for (i = 0; i < 7; i++) {
        sprite_anim_step(&task);
        CHECK_INT(drawn_frame, i % 3);
    }
    CHECK_INT(drawn, 7);
    /* later steps of a frame move it on unseen */
    frame_step = 1;
    sprite_anim_step(&task);
    CHECK_INT(drawn, 7);
    CHECK_INT(record.frame, 2);
}

TEST(an_animation_draws_turned)
{
    anim_begin(1);
    sprite_anim_draw(&task);
    CHECK_NEAR(at.x, 1.0F, 1e-5F);
    CHECK_NEAR(at.y, 2.0F, 1e-5F);
    CHECK_NEAR(at.z, 3.0F, 1e-5F);
    CHECK_NEAR(x_way.x, 1.0F, 1e-5F);
    work.ang.z = 0x4000;
    sprite_anim_draw(&task);
    CHECK_NEAR(x_way.y, 1.0F, 1e-5F);
    work.ang.z = 0;
    work.ang.y = 0x4000;
    sprite_anim_draw(&task);
    CHECK_NEAR(x_way.z, -1.0F, 1e-5F);
    /* x turns first, then y, then z */
    work.ang.x = 0x4000;
    work.ang.z = 0x4000;
    sprite_anim_draw(&task);
    CHECK_NEAR(x_way.z, -1.0F, 1e-5F);
}
