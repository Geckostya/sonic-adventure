/* modules/stg09/dice.c: a die that rolls when hit */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "stg09/dice.c"
#undef rand

#include "src/object/objects.h"

static void begin(void)
{
    world_begin();
    memset(&WORK->vars, 0xa5, sizeof WORK->vars);
    WORK->submode = 0;
    dice_step(SELF);
    CHECK_PTR(SELF->step, dice_run);
    CHECK_INT(WORK->mode, DICE_WAIT);
    WORK->collision->flags = 0;
}

static void hit(void)
{
    touch(WORK->collision, PLAYER(0) ? &players[0].task : NULL);
    SELF->step(SELF);
    WORK->collision->flags = 0;
}

TEST(it_waits_for_a_hit)
{
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        SELF->step(SELF);
    }
    CHECK_INT(FACE(WORK), 0);
    CHECK_INT(WORK->mode, DICE_WAIT);
    CHECK_INT(registers, 5);
    CHECK_INT(draws, 5);
    CHECK_PTR(drawn[0].what, &dice_model_0);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    SELF->destructor(SELF); /* does nothing */
}

/* its roll: fast turns up to one less than the random count, then 20 slower
 * and slower */
static void check_roll(double number, int fast)
{
    int i, turn, face, steps = 0;

    begin();
    DICE(number);
    hit();
    CHECK_INT(WORK->mode, DICE_ROLL);
    CHECK_INT(FACE(WORK), 0);
    for (i = 1; i <= fast; i++) {
        CHECK_INT(WORK->mode, DICE_ROLL);
        SELF->step(SELF);
        CHECK_INT(FACE(WORK), i % 6);
    }
    CHECK_INT(WORK->mode, DICE_SLOW);
    face = fast % 6;
    for (turn = 1; turn <= 20; turn++) {
        /* the nth face stays n steps */
        for (i = 1; i < turn; i++) {
            SELF->step(SELF);
            CHECK_INT(FACE(WORK), face);
            steps++;
        }
        CHECK_INT(WORK->mode, DICE_SLOW);
        SELF->step(SELF);
        steps++;
        face = turn < 20 ? (face + 1) % 6 : face;
        CHECK_INT(FACE(WORK), face);
    }
    CHECK_INT(steps, 210);
    CHECK_INT(WORK->mode, DICE_WAIT);
    CHECK_INT(FACE(WORK), (fast + 19) % 6);
}

TEST(a_hit_rolls_it)
{
    check_roll(0.0, 25);
    check_roll(0.99, 29);
    check_roll(0.5, 27);
}

TEST(a_hit_as_it_rolls_does_nothing)
{
    begin();
    DICE(0.0);
    hit();
    hit();
    CHECK_INT(VARS(WORK)->turned, 1);
    CHECK_INT(VARS(WORK)->last_turn, 25);
}

TEST(each_face_has_its_model)
{
    static NJS_MODEL *const models[6] = {&dice_model_0, &dice_model_1,
                                         &dice_model_2, &dice_model_3,
                                         &dice_model_4, &dice_model_5};
    int i;

    begin();
    WORK->ang.y = 0x4000;
    for (i = 0; i < 6; i++) {
        FACE(WORK) = i;
        SELF->draw(SELF);
        CHECK_PTR(drawn[i].what, models[i]);
        CHECK_VEC(drawn[i].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    }
    CHECK_POPPED();
}
