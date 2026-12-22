/* modules/stg09/sling.c: the slingshots on the pinball tables */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "stg09/sling.c"
#undef rand

#include "src/object/objects.h"

static NJS_OBJECT copy;
static NJS_MODEL shape;
static Bool near;
static NJS_VECTOR sent;
static Angle way;

NJS_OBJECT *object_add_world(NJS_OBJECT *model, struct task *task, Sint32 flags)
{
    CHECK_PTR(task, SELF);
    CHECK_INT(flags, SLING_WORLD);
    say(model == &sling_left_object    ? "add left;"
        : model == &sling_right_object ? "add right;"
                                       : "add ?;");
    memset(&copy, 0, sizeof copy);
    copy.model = &shape;
    return &copy;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(object, &copy);
    say("remove;");
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &copy);
    say("free;");
}

int player_in_range(const NJS_POINT3 *pos, Float range)
{
    CHECK_FLOAT(range, 50.0F);
    return near;
}

Float pinball_player_speed(void)
{
    return 3.0F;
}

Float pinball_cap_speed(Float speed)
{
    return speed > 9.0F ? 9.0F : speed;
}

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player | steps | ang[0] | ang[2], 0);
    sent = *speed;
    way = ang[1];
    say("fly;");
}

static void begin(int right)
{
    world_begin();
    world_log[0] = 0;
    shape.r = 30.0F;
    WORK->flags = right ? 0 : SLING_RIGHT;
    WORK->timer = WORK->tick = WORK->submode = 5;
    WORK->scl.y = 2.0F;
    WORK->scl.z = 1.0F;
    WORK->ang.x = WORK->ang.z = 0;
    WORK->ang.y = 0x1000;
    DICE(0.5);
    (right ? sling_right_step : sling_left_step)(SELF);
    CHECK_LOG(right ? "add right;" : "add left;");
    CHECK_FLOAT(copy.scl[0] + copy.scl[1] + copy.scl[2], 3.0F);
    CHECK_FLOAT(WORK->collision->shapes->center.x, right ? -6.5F : 6.5F);
    WORK->collision->flags = 0;
    draws = 0;
}

static void step(Bool touched)
{
    if (touched) {
        touch(WORK->collision, &players[0].task);
    }
    SELF->step(SELF);
    WORK->collision->flags = 0;
}

TEST(a_touch_launches_the_player)
{
    int right;

    for (right = 0; right < 2; right++) {
        begin(right);
        step(FALSE);
        CHECK_LOG("%s", "");
        step(TRUE);
        CHECK_LOG("fly;sound %d;vibrate 0 4 15 0;rings 1;", SE_SPRING);
        CHECK_VEC(sent, 5.0F, 0.0F, 0.0F, 1e-5F);
        CHECK_INT(way, right ? 0x1000 - 0x5a7d : 0x1000 + 0x5a7d);
        step(TRUE);
        CHECK_LOG("%s", "");
        step(FALSE);
        WORK->scl.z = 30.0F;
        step(TRUE);
        CHECK_FLOAT(sent.x, 9.0F);
        SELF->destructor(SELF);
        CHECK_LOG("fly;sound %d;vibrate 0 4 15 0;rings 1;remove;free;",
                  SE_SPRING);
    }
}

TEST(every_twentieth_touch_pays_a_bonus)
{
    int right, i;

    for (right = 0; right < 2; right++) {
        begin(right);
        for (i = 1; i <= 540; i++) {
            step(TRUE);
            CHECK_LOG("fly;sound %d;vibrate 0 4 15 0;rings %d;", SE_SPRING,
                      i % 20 ? 1 : ((i / 2) + 1) & 0xff);
            step(FALSE);
        }
        CHECK_INT(WORK->timer, 27);
        CHECK_INT(WORK->tick, 0);
    }
}

TEST(a_touch_lights_two_draws)
{
    int right, i;

    for (right = 0; right < 2; right++) {
        begin(right);
        step(FALSE);
        step(TRUE);
        step(FALSE);
        frame_redrawing = TRUE; /* the port's extra picture repeats the last */
        SELF->draw(SELF);
        frame_redrawing = FALSE;
        step(FALSE);
        frame_redrawing = TRUE;
        SELF->draw(SELF);
        frame_redrawing = FALSE;
        for (i = 0; i < 6; i++) {
            CHECK_PTR(drawn[i].what, i > 0 && i < 4
                                         ? right ? &sling_right_lit_model
                                                 : &sling_left_lit_model
                                     : right ? &sling_right_model
                                             : &sling_left_model);
        }
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
        CHECK_POPPED();
    }
}

TEST(the_world_tests_it_when_a_player_is_near)
{
    int right;

    for (right = 0; right < 2; right++) {
        begin(right);
        near = TRUE;
        step(FALSE);
        CHECK_INT(WORK->flags & WORLD_TESTED, WORLD_TESTED);
        near = FALSE;
        step(FALSE);
        CHECK_INT(WORK->flags & WORLD_TESTED, 0);
        CHECK_INT(WORK->flags & SLING_RIGHT, right ? SLING_RIGHT : 0);
    }
}

TEST(the_editor_turns_its_copy)
{
    int right;

    for (right = 0; right < 2; right++) {
        begin(right);
        WORK->ang.x = 1;
        WORK->ang.y = 2;
        WORK->ang.z = 3;
        step(FALSE);
        CHECK_INT(copy.ang[0] | copy.ang[1] | copy.ang[2], 0);
        editing = TRUE;
        step(FALSE);
        editing = FALSE;
        CHECK_INT(copy.ang[0], 1);
        CHECK_INT(copy.ang[1], 2);
        CHECK_INT(copy.ang[2], 3);
    }
}
