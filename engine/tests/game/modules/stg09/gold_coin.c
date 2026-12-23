/* modules/stg09/gold_coin.c: a solid coin that spins on its edge */
#include "check.h"

#include "stg09/gold_coin.c"

#include "src/object/objects.h"

static NJS_MODEL coin;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 360010.0F);
    return leaves;
}

static void begin(void)
{
    world_begin();
    gold_coin_object.model = &coin;
    memset(&WORK->vars, 0, sizeof WORK->vars);
    place(&WORK->scl, 1.0F, 2.0F, 9.0F);
    WORK->timer = WORK->mode = 3;
    gold_coin_step(SELF);
}

TEST(it_spins_its_shape_with_it)
{
    int i;

    begin();
    CHECK_INT(WORK->timer | WORK->mode, 0);
    CHECK_FLOAT(VARS(WORK)->view_radius, 16.0F);
    for (i = 1; i <= 200; i++) {
        SELF->step(SELF);
        CHECK_INT(VARS(WORK)->spin, 336 * i);
        CHECK_INT(WORK->collision->shapes->ang.x, 0x4000 + (336 * i));
        CHECK_INT(TASK_TIMER(WORK), i);
    }
    CHECK_FLOAT(WORK->collision->shapes->radius, 10.0F);
    CHECK_NEAR(WORK->collision->shapes->size_y, 2.1F, 1e-5F);
    CHECK_INT(registers, 200);
    SELF->destructor(SELF); /* does nothing */
}

TEST(its_timer_stops_at_its_top)
{
    begin();
    TASK_TIMER(WORK) = 65534;
    SELF->step(SELF);
    CHECK_INT(TASK_TIMER(WORK), 65535);
    SELF->step(SELF);
    SELF->step(SELF);
    CHECK_INT(TASK_TIMER(WORK), 65535);
}

TEST(it_draws_on_its_edge)
{
    begin();
    WORK->ang.x = 0;
    WORK->ang.y = 0x3000;
    VARS(WORK)->spin = 0x1000;
    SELF->draw(SELF);
    CHECK_PTR(drawn[0].what, &coin);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 3.0F, 0.0F, 0.0F, 1e-4F); /* its thickness */
    CHECK_POPPED();
    out_of_view = TRUE;
    SELF->draw(SELF);
    out_of_view = FALSE;
    leaves = TRUE;
    SELF->draw(SELF);
    SELF->step(SELF);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 0);
}

TEST(the_editor_shows_it_from_afar)
{
    world_begin();
    WORK->collision = NULL;
    editing = TRUE;
    gold_coin_step(SELF);
    CHECK_PTR(WORK->collision, NULL);
    CHECK_FLOAT(VARS(WORK)->view_radius, 400.0F);
    SELF->step(SELF);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 0);
    leaves = TRUE;
    SELF->step = NULL;
    gold_coin_step(SELF);
    CHECK_PTR(SELF->step, NULL);
}
