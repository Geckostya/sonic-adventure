/* modules/stg09/chao.c: the Chao on the pinball tables, one in an egg */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "stg09/chao.c"
#undef rand

#include "src/object/objects.h"

static Float shown;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 1000000.0F);
    return leaves;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    shown = frame;
    note_draw(action);
}

static void begin(void (*start)(struct task *task))
{
    world_begin();
    memset(&WORK->vars, 0xa5, sizeof WORK->vars);
    WORK->mode = 9;
    start(SELF);
    if (WORK->collision) {
        WORK->collision->flags = 0;
    }
}

TEST(four_chao_loop_their_actions)
{
    static void (*const starts[4])(struct task *task) = {
        casino_chao_clap_step, casino_chao_walk_step, casino_chao_fish_step,
        casino_chao_sleep_step};
    static NJS_ACTION *const actions[4] = {
        &casino_chao_clap_action, &casino_chao_walk_action,
        &casino_chao_fish_action, &casino_chao_sleep_action};
    int i, step;
    Float most;

    for (i = 0; i < 4; i++) {
        begin(starts[i]);
        CHECK_PTR(SELF->step, casino_chao_run);
        most = 0.0F;
        for (step = 0; step < 149; step++) {
            SELF->step(SELF);
            CHECK(shown > most);
            most = shown;
        }
        CHECK_NEAR(most, 14.9F, 1e-3F);
        SELF->step(SELF); /* its sum may stand just short of 15 */
        SELF->step(SELF);
        CHECK(shown < 0.2F);
        CHECK_PTR(drawn[draws > DRAWS ? DRAWS - 1 : draws - 1].what,
                  actions[i]);
        CHECK_INT(registers, 0);
        SELF->destructor(SELF); /* does nothing */
        leaves = TRUE;
        draws = 0;
        SELF->step(SELF);
        CHECK_INT(draws, 0);
        SELF->step = NULL;
        starts[i](SELF);
        CHECK_PTR(SELF->step, NULL);
        leaves = FALSE;
    }
}

TEST(the_egg_rocks_until_touched)
{
    int i;

    begin(casino_chao_egg_step);
    CHECK_INT(WORK->mode, EGG_ROCKING);
    for (i = 1; i <= 20; i++) {
        SELF->step(SELF);
        CHECK_NEAR(shown, 0.1F * i, 1e-4F);
    }
    CHECK_INT(registers, 20);
    CHECK_PTR(drawn[0].what, &casino_chao_egg_action);
    EGG(WORK)->frame = 14.95F;
    SELF->step(SELF);
    CHECK_FLOAT(shown, 0.0F);
}

TEST(a_touch_springs_the_top_away_from_the_player)
{
    int i;
    Float angle;

    begin(casino_chao_egg_step);
    place(&PLAYER(0)->pos, 110.0F, 20.0F, 30.0F); /* at its +x */
    touch(WORK->collision, &players[0].task);
    draws = 0;
    SELF->step(SELF);
    CHECK_INT(WORK->mode, EGG_SPRINGING);
    CHECK_NEAR(EGG(WORK)->speed_x, -0.2F, 1e-5F);
    CHECK_NEAR(EGG(WORK)->speed_z, 0.0F, 1e-4F);
    CHECK_PTR(drawn[0].what, &casino_chao_shell_model);
    CHECK_PTR(drawn[1].what, &casino_chao_shell_top_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[1].at, 10.0F, 28.0F, 30.0F, 1e-4F);
    for (i = 1; i <= 96; i++) {
        SELF->step(SELF);
        angle = (i - 1) * 0x200 * 6.2831853F / 65536.0F;
        CHECK_VEC(WORK->scl, -0.2F * i, 8.0F + (10.0F * sinf(angle)), 0.0F,
                  0.02F);
        CHECK_INT(WORK->mode, EGG_SPRINGING);
    }
    DICE(0.5, 0.25);
    SELF->step(SELF);
    CHECK_INT(WORK->mode, EGG_FLYING);
    CHECK_VEC(WORK->scl, 0.0F, CHAO_HEIGHT, 0.0F, 0.0F);
    CHECK_NEAR(EGG(WORK)->speed_x, CHAO_DRIFT * 0.5F, 1e-5F);
    CHECK_NEAR(EGG(WORK)->speed_z, CHAO_DRIFT * 0.25F, 1e-5F);
}

/* how many steps the Chao rises from an egg at height y */
static int fly_from(Float y)
{
    int steps = 0;

    begin(casino_chao_egg_step);
    WORK->pos.y = y;
    WORK->mode = EGG_FLYING;
    place(&WORK->scl, 0.0F, CHAO_HEIGHT, 0.0F);
    EGG(WORK)->speed_x = 0.5F;
    EGG(WORK)->speed_z = 0.25F;
    while (WORK->mode == EGG_FLYING && steps < 100000) {
        SELF->step(SELF);
        steps++;
    }
    CHECK_INT(WORK->mode, EGG_EMPTY);
    CHECK(WORK->scl.y > y + CHAO_TOP);
    CHECK_NEAR(WORK->scl.x, 0.5F * (steps - 1), 0.01F);
    draws = 0;
    SELF->step(SELF);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &casino_chao_shell_model);
    return steps;
}

TEST(how_far_it_flies_rests_on_where_the_egg_stands)
{
    int low = fly_from(0.0F);
    int high = fly_from(50.0F);

    CHECK_NEAR((high - low) * CHAO_RISE, 50.0F, CHAO_RISE * 1.01F);
}

TEST(the_flying_chao_draws_over_its_shell)
{
    begin(casino_chao_egg_step);
    WORK->mode = EGG_FLYING;
    EGG(WORK)->frame = 3.0F;
    place(&WORK->scl, 1.0F, 2.0F, 3.0F);
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 0;
    SELF->draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[1].what, &casino_chao_fly_action);
    CHECK_FLOAT(shown, 3.0F);
    CHECK_VEC(drawn[1].at, 11.0F, 22.0F, 33.0F, 1e-4F);
    CHECK_POPPED();
    leaves = TRUE;
    SELF->step(SELF);
    CHECK_INT(registers, 0);
    WORK->mode = 7;
    casino_chao_egg_step(SELF);
    CHECK_INT(WORK->mode, 7);
}
