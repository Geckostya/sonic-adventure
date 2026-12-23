/* modules/b_chaos2/chandelier.c: the chandelier's swing, and where its lamps,
 * its shadow and its flare then are */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
void draw_shadow(NJS_OBJECT *object);
#define njSetConstantMaterial set_material
#define njSimpleDrawObject draw_shadow
#include "b_chaos2/chandelier.c"

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define SWING ((struct chandelier *)children[0].task.extra)

static NJS_MATRIX stack[16];
static struct task striker;
static struct task_work striker_body;
static struct collision_work touch;
static Bool editing;
static int clangs, shakes, trees, lit, shadows, flares;
static NJS_ARGB color, lamp_color, shadow_color;
static NJS_POINT3 body_at, body_x, lamp_at, shadow_at, flare_at;

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, 0x160);
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(x, 10.0F);
    CHECK_FLOAT(y, 80.0F);
    CHECK_FLOAT(z, 20.0F);
    clangs++;
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 4);
    CHECK_INT(freq, 15);
    CHECK_INT(time, 0);
    shakes++;
}

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chaos2_chandelier_object);
    body_at = placed(0.0F, 0.0F, 0.0F);
    body_x = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &lamp_sprite);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    CHECK_FLOAT(sp->p.x, (Float)(lit % LAMPS));
    lamp_color = color;
    lamp_at = placed(0.0F, 0.0F, 0.0F);
    lit++;
}

void draw_shadow(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chandelier_shadow_object);
    shadow_color = color;
    shadow_at = placed(0.0F, 0.0F, 0.0F);
    shadows++;
}

void lens_draw(NJS_POINT3 *pos)
{
    flare_at = *pos;
    flares++;
}

static void begin(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&striker_body, 0, sizeof striker_body);
    striker.work = &striker_body;
    touch.owner = &striker;
    editing = FALSE;
    clangs = shakes = trees = lit = shadows = flares = 0;
    for (i = 0; i < LAMPS; i++) {
        lamps[i].x = (Float)i;
    }
    task_create(TASK_WORK, 1, chaos2_chandelier_step);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 80.0F;
    CHILD(0)->pos.z = 20.0F;
    STEP_CHILD(0);
}

/* struck for one step by a task at (x, z) from it */
static void strike(Float x, Float z)
{
    striker_body.pos.x = 10.0F + x;
    striker_body.pos.z = 20.0F + z;
    children[0].collision.flags = COLLISION_HIT;
    children[0].collision.hit = &touch;
    STEP_CHILD(0);
    children[0].collision.flags = 0;
}

TEST(it_hangs_straight)
{
    begin();
    CHECK_INT(trees, 0);
    CHECK_INT(children[0].collision.count, 1);
    STEP_CHILD(0);
    CHECK_INT(registered, 1);
    CHECK_INT(trees, 1);
    CHECK_INT(lit, LAMPS);
    CHECK_INT(shadows, 1);
    CHECK_INT(flares, 1);
    CHECK_INT(clangs, 0);
    CHECK_AT(body_at, 10.0F, 80.0F, 20.0F);
    CHECK_AT(body_x, 11.0F, 80.0F, 20.0F);
    CHECK_AT(lamp_at, 10.0F, 80.0F, 20.0F);
    CHECK_AT(shadow_at, 10.0F, 1.0F, 20.0F);
    CHECK_AT(flare_at, 10.0F, 71.0F, 20.0F);
    CHECK_FLOAT(lamp_color.a, 1.0F);
    CHECK_FLOAT(lamp_color.r, 1.0F);
    CHECK_FLOAT(shadow_color.a, 0.6F);
    CHECK_FLOAT(shadow_color.b, 0.6F);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    children[0].task.destructor(&children[0].task);
}

TEST(a_swing_carries_its_shadow_and_flare)
{
    static const struct {
        Float pitch, roll;
        Angle phase;
        Float flare_x, flare_y, flare_z; /* from its hook */
    } cases[] = {{8192.0F, 0.0F, 0, 0.0F, -6.364F, -6.364F},
                 {8192.0F, 0.0F, 0x8000, 0.0F, -6.364F, 6.364F},
                 {8192.0F, 0.0F, 0x4000, 0.0F, -9.0F, 0.0F},
                 {0.0F, 8192.0F, 0, 6.364F, -6.364F, 0.0F},
                 {0.0F, 16384.0F, 0, 9.0F, 0.0F, 0.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        CHILD(0)->ang.y = 0x4000; /* which moves neither */
        SWING->pitch = cases[i].pitch;
        SWING->roll = cases[i].roll;
        SWING->phase = cases[i].phase;
        children[0].task.draw(&children[0].task);
        CHECK_AT(flare_at, 10.0F + cases[i].flare_x, 80.0F + cases[i].flare_y,
                 20.0F + cases[i].flare_z);
        CHECK_AT(shadow_at, 10.0F + (cases[i].flare_x * 60.0F / 9.0F), 1.0F,
                 20.0F + (cases[i].flare_z * 60.0F / 9.0F));
    }
    CHECK_AT(body_x, 10.0F, 80.0F, 19.0F);
}

TEST(a_strike_swings_it_by_where_it_came_from)
{
    static const struct {
        Float x, z, pitch, roll;
    } cases[] = {{5.0F, 0.0F, 1.0F, 0.0F},
                 {-5.0F, 0.0F, -1.0F, 0.0F},
                 {0.0F, 5.0F, 0.0F, 1.0F},
                 {3.0F, -4.0F, 0.6F, -0.8F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        SWING->phase = 0x3000;
        strike(cases[i].x, cases[i].z);
        CHECK_INT(clangs, 1);
        CHECK_INT(shakes, 1);
        CHECK_NEAR(SWING->pitch, cases[i].pitch * 7281.0F * 0.985F, 2.0F);
        CHECK_NEAR(SWING->roll, cases[i].roll * 7281.0F * 0.985F, 2.0F);
        CHECK_INT(SWING->phase, SWING_PACE);
    }
    CHECK_INT(SWING_PACE, 1092);
}

TEST(it_rings_again_only_once_still)
{
    int i;

    begin();
    strike(5.0F, 0.0F);
    strike(5.0F, 0.0F);
    CHECK_INT(clangs, 1);
    for (i = 0; i < 700; i++) {
        STEP_CHILD(0);
    }
    CHECK_NEAR(SWING->pitch, 0.182F, 0.01F);
    strike(5.0F, 0.0F);
    CHECK_INT(clangs, 1);
    for (i = 0; i < 760; i++) {
        STEP_CHILD(0);
    }
    strike(5.0F, 0.0F);
    CHECK_INT(clangs, 2);
    /* a known bug: pitch and roll cancel, so it seems still at full swing */
    begin();
    SWING->pitch = 5000.0F;
    SWING->roll = -5000.0F;
    strike(5.0F, 0.0F);
    CHECK_INT(clangs, 1);
}

TEST(in_the_set_editor_nothing_strikes_it)
{
    begin();
    editing = TRUE;
    SWING->pitch = 100.0F;
    strike(5.0F, 0.0F);
    CHECK_INT(clangs, 0);
    CHECK_INT(registered, 0);
    CHECK_INT(trees, 1);
    CHECK_NEAR(SWING->pitch, 98.5F, 1e-3F);
}
