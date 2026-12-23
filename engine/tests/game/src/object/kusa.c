/* src/object/kusa.c: the plant that Tails or Amy cuts down */
#include <stdlib.h>

static int randoms[4];
static int randoms_taken;

static int test_rand(void)
{
    return randoms[randoms_taken++ & 3];
}

#include "check.h"

#define rand test_rand
#include "object/kusa.c"
#undef rand

#define OWN_DRAW_ATTRS
#include "src/object/objects.h"

static int touched_by; /* object_touch_moved's bits */
static struct task *toucher_task;
static int action;
static int pick;
static NJS_ARGB color, color_at_draw;
static int plain_draws;
static NJS_TEXLIST *texlist;

int object_touch_moved(struct task_work *work, struct touch *touch)
{
    CHECK_PTR(work, WORK);
    CHECK_PTR(touch, SELF->extra);
    touch->by.owner = toucher_task;
    return touched_by;
}

int amy_get_action(int player)
{
    CHECK_INT(player, 0);
    return action;
}

int item_pick(Float *table)
{
    CHECK_PTR(table, kusa_drops);
    return pick;
}

Bool item_drop(struct task_work *work, enum drop_kind kind)
{
    CHECK_PTR(work, WORK);
    say("drop %d;", kind);
    return TRUE;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    CHECK_PTR(spec, kusa_leaves);
    CHECK_PTR(parent, SELF);
    say("leaves;");
    return NULL;
}

void object_step_draw(struct task *task)
{
    plain_draws++;
}

void object_step_draw_range(struct task *task)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    color.a = a;
    color.r = r;
    color.g = g;
    color.b = b;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT(and_attr, 0);
    CHECK_INT(or_attr, NJD_FLAG_USE_ALPHA);
    color_at_draw = color;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist = list;
    return 0;
}

static void begin(void)
{
    world_begin();
    toucher_task = &players[0].task;
}

static void waiting(void)
{
    begin();
    touched_by = 0;
    kusa_step(SELF);
    world_log[0] = 0;
    registers = plain_draws = 0;
}

TEST(a_plant_starts_waiting)
{
    begin();
    kusa_step(SELF);
    CHECK_INT(WORK->mode, KUSA_WAIT);
    CHECK_PTR(VARS(WORK)->object, &kusa_object);
    CHECK_PTR(VARS(WORK)->texlist, &obj_regular_texlist);
    CHECK(SELF->draw == kusa_draw);
    CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
    CHECK_INT(WORK->collision->count, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(plain_draws, 1);
}

TEST(a_plant_cut_before_comes_back_cut)
{
    begin();
    used = TRUE;
    kusa_step(SELF);
    CHECK_PTR(VARS(WORK)->object, &kusa_cut_object);
    CHECK(SELF->step == object_step_draw_range);
    CHECK_PTR(WORK->collision, NULL);
    CHECK_INT(registers, 0);
    CHECK_INT(plain_draws, 1);
}

TEST(out_of_range_it_does_nothing)
{
    begin();
    leaves = TRUE;
    kusa_step(SELF);
    CHECK_INT(WORK->mode, KUSA_INIT);
    CHECK_INT(plain_draws, 0);
}

static Bool cut(int by, Bool attacking, int amys)
{
    Bool gone;

    waiting();
    touched_by = by;
    TAILS_STATE(PLAYER(0)) = attacking ? TAILS_ATTACKING : TAILS_FLYING;
    action = amys;
    kusa_step(SELF);
    gone = WORK->mode == KUSA_BROKEN;
    CHECK_INT(registers, !gone);
    CHECK_INT(plain_draws, 1);
    WORK->mode = KUSA_INIT;
    return gone;
}

TEST(tails_attack_or_amys_spin_cuts_it)
{
    const int tails = 1 << CHARACTER_TAILS;
    const int amy = 1 << CHARACTER_AMY;

    CHECK(cut(tails, TRUE, 0));
    CHECK(!cut(tails, FALSE, AMY_SPINNING));
    CHECK(cut(amy, FALSE, AMY_SPINNING));
    CHECK(!cut(amy, TRUE, AMY_SPINNING + 1));
    CHECK(!cut(1 << CHARACTER_SONIC, TRUE, AMY_SPINNING));
    CHECK(!cut(0, TRUE, AMY_SPINNING));
    CHECK(cut(tails | amy, FALSE, AMY_SPINNING));
}

TEST(a_touch_by_a_task_with_no_work_does_not_cut_it)
{
    waiting();
    touched_by = 1 << CHARACTER_AMY;
    action = AMY_SPINNING;
    players[0].task.work = NULL;
    kusa_step(SELF);
    CHECK_INT(WORK->mode, KUSA_WAIT);
}

TEST(cut_it_drops_its_item_and_leaves)
{
    waiting();
    touched_by = 1 << CHARACTER_AMY;
    action = AMY_SPINNING;
    pick = DROP_10_RINGS;
    kusa_step(SELF);
    CHECK_LOG("used;sound 33;drop 3;leaves;step children;");
    CHECK_PTR(VARS(WORK)->object, &kusa_cut_object);
    kusa_step(SELF);
    CHECK_LOG("step children;");
    CHECK_INT(plain_draws, 2);
    CHECK_INT(registers, 0);
    WORK->mode = KUSA_INIT;
    waiting();
    touched_by = 1 << CHARACTER_AMY;
    pick = 0;
    kusa_step(SELF);
    CHECK_LOG("used;sound 33;leaves;step children;");
}

TEST(it_drops_something_one_time_in_four)
{
    Float sum = 0.0F;
    int i;

    for (i = 0; kusa_drops[i + 1] != 0.0F; i += 2) {
        sum += kusa_drops[i];
    }
    CHECK_INT(i, 10);
    CHECK_NEAR(sum, 0.25F, 1e-6F);
    CHECK_FLOAT(kusa_drops[i], 0.0F);
    for (i = 0; kusa_leaves[i].step != NULL; i++) {
        CHECK_INT(kusa_leaves[i].flags, i);
    }
    CHECK_INT(i, 7);
}

/* a leaf */

static NJS_MODEL leaf_model;

static void leaf_begin(void)
{
    static struct unit plant;

    begin();
    unit_init(&plant);
    place((NJS_POINT3 *)&((struct touch *)plant.task.extra)->moved, 1.0F, 2.0F,
          -1.0F);
    SELF->parent = &plant.task;
    kusa_leaf_object.model = &leaf_model;
    randoms[0] = 0x4000;
    randoms[1] = 0x2000;
    randoms[2] = 0x6000;
    randoms[3] = 0x4000;
}

#define FORCE ((struct task_force *)SELF->force)

TEST(a_leaf_flies_off_with_the_hit)
{
    leaf_begin();
    kusa_leaf_step(SELF);
    CHECK_INT(WORK->mode, LEAF_FLY);
    CHECK_VEC(FORCE->speed, 1.0F, 2.0F, 0.25F, 1e-5F);
    CHECK_NEAR(WORK->ang.x, 0x8000, 1);
    CHECK_NEAR(WORK->ang.y, 0x4000, 1);
    CHECK_NEAR(WORK->ang.z, 0xc000, 1);
    CHECK_NEAR(FORCE->turn.x, 0x200, 1);
    CHECK_NEAR(FORCE->turn.y, 0x100, 1);
    CHECK_NEAR(FORCE->turn.z, 0x300, 1);
    CHECK_INT(WORK->timer, 45);
    CHECK_PTR(VARS(WORK)->object, &kusa_leaf_object);
    CHECK_PTR(VARS(WORK)->texlist, &obj_regular_texlist);
    CHECK(SELF->draw == kusa_leaf_draw);
    CHECK_INT(plain_draws, 1);
}

TEST(a_leafs_random_push_is_held_from_a_twentieth)
{
    leaf_begin();
    randoms[0] = randoms[1] = randoms[2] = randoms[3] = 0;
    kusa_leaf_step(SELF);
    CHECK_VEC(FORCE->speed, 1.0F - 2.25F, 2.0F, -1.0F - 2.25F, 1e-5F);
    CHECK_INT(WORK->ang.y, 3276);
    CHECK_INT(WORK->timer, 30);
    WORK->mode = LEAF_INIT;
    randoms_taken = 0;
    randoms[0] = randoms[1] = randoms[2] = randoms[3] = 0x7fff;
    kusa_leaf_step(SELF);
    CHECK_NEAR(FORCE->speed.x, 3.5F, 1e-3F);
    CHECK_INT(WORK->timer, 59);
}

TEST(a_leaf_slows_across_and_rises)
{
    leaf_begin();
    WORK->mode = LEAF_FLY;
    WORK->timer = 10;
    place((NJS_POINT3 *)&FORCE->speed, 1.0F, 5.0F, -1.0F);
    FORCE->turn.x = 1;
    FORCE->turn.y = 2;
    FORCE->turn.z = 3;
    kusa_leaf_step(SELF);
    CHECK_VEC(WORK->pos, 10.7F, 20.06F, 29.3F, 1e-5F);
    CHECK_INT(WORK->ang.x, 1);
    CHECK_INT(WORK->ang.y, 2);
    CHECK_INT(WORK->ang.z, 3);
    place((NJS_POINT3 *)&FORCE->speed, -0.15F, 0.0F, 0.15F);
    kusa_leaf_step(SELF);
    CHECK_FLOAT(FORCE->speed.x, -0.15F);
    CHECK_FLOAT(FORCE->speed.z, 0.15F);
    place((NJS_POINT3 *)&FORCE->speed, -0.2F, 0.0F, 0.2F);
    kusa_leaf_step(SELF);
    CHECK_NEAR(FORCE->speed.x, -0.14F, 1e-6F);
    CHECK_NEAR(FORCE->speed.z, 0.14F, 1e-6F);
}

TEST(a_leaf_fades_once_its_time_runs_out)
{
    int steps = 0;

    leaf_begin();
    WORK->mode = LEAF_FLY;
    VARS(WORK)->object = &kusa_leaf_object;
    WORK->timer = 1;
    kusa_leaf_step(SELF);
    kusa_leaf_step(SELF);
    CHECK_INT(WORK->mode, LEAF_FLY);
    kusa_leaf_step(SELF);
    CHECK_INT(WORK->mode, LEAF_FADE_OUT);
    CHECK_FLOAT(VARS(WORK)->alpha, 0.0F);
    /* just clear it is still there */
    VARS(WORK)->alpha = just_before(-1.0F, -LEAF_FADE);
    kusa_leaf_step(SELF);
    CHECK_FLOAT(VARS(WORK)->alpha, -1.0F);
    CHECK_LOG("%s", "");
    VARS(WORK)->alpha = 0.0F;
    WORK->pos.y -= LEAF_RISE;
    draws = 0;
    CHECK_INT(draws, 0);
    plain_draws = 0;
    kusa_leaf_step(SELF);
    CHECK_NEAR(VARS(WORK)->alpha, -0.05F, 1e-6F);
    /* drawn by itself and by the plain step */
    CHECK_INT(draws, 1);
    CHECK_INT(plain_draws, 1);
    CHECK_NEAR(WORK->pos.y, 20.24F, 1e-4F);
    while (world_log[0] == 0) {
        kusa_leaf_step(SELF);
        steps++;
    }
    CHECK_LOG("kill;");
    CHECK(steps == 19 || steps == 20);
}

TEST(a_leaf_out_of_range_does_nothing)
{
    leaf_begin();
    leaves = TRUE;
    kusa_leaf_step(SELF);
    CHECK_INT(WORK->mode, LEAF_INIT);
}

static void check_turned(void (*draw)(struct task *task))
{
    WORK->ang.z = 0x4000;
    draws = 0;
    draw(SELF);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-4F);
    WORK->ang.z = 0;
    WORK->ang.x = 0x4000;
    draws = 0;
    draw(SELF);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-4F);
    WORK->ang.x = 0;
    WORK->ang.y = 0x4000;
    draws = 0;
    draw(SELF);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-4F);
    CHECK_PTR(texlist, &obj_regular_texlist);
    out_of_view = TRUE;
    draws = 0;
    draw(SELF);
    CHECK_INT(draws, 0);
    CHECK_POPPED();
}

TEST(a_plant_draws_turned)
{
    waiting();
    kusa_draw(SELF);
    CHECK_PTR(drawn[0].what, &kusa_object);
    check_turned(kusa_draw);
}

TEST(a_leaf_draws_turned_and_faded)
{
    leaf_begin();
    VARS(WORK)->object = &kusa_leaf_object;
    VARS(WORK)->texlist = &obj_regular_texlist;
    VARS(WORK)->alpha = -0.5F;
    kusa_leaf_draw(SELF);
    CHECK_PTR(drawn[0].what, &leaf_model);
    CHECK_FLOAT(color.a, 0.0F);
    check_turned(kusa_leaf_draw);
}
