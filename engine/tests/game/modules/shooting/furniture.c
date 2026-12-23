/* modules/shooting/furniture.c: things from a house that burn up when hit */
#include "check.h"

#include "shooting/furniture.c"

#include "modules/shooting/foes.h"

void beam_create(NJS_POINT3 *pos, struct beam_params *params)
{
    CHECK_PTR(pos, &WORK->pos);
    CHECK_PTR(params, &furniture_beam);
    say("beam;");
}

static void (*const steps[FURNITURE_COUNT])(struct task *task) = {
    furniture_tv1_step,   furniture_isu1_step,   furniture_isu2_step,
    furniture_tansu_step, furniture_kabin_step,  furniture_kaiga_step,
    furniture_tv2_step,   furniture_reizou_step, furniture_sofa_step,
    furniture_tana_step,  furniture_yakan_step};

TEST(each_draws_its_model)
{
    NJS_OBJECT *const models[FURNITURE_COUNT] = {
        &furniture_tv1_object,   &furniture_isu1_object,
        &furniture_isu2_object,  &furniture_tansu_object,
        &furniture_kabin_object, &furniture_kaiga_object,
        &furniture_tv2_object,   &furniture_reizou_object,
        &furniture_sofa_object,  &furniture_tana_object,
        &furniture_yakan_object};
    int i;

    for (i = 0; i < FURNITURE_COUNT; i++) {
        foe_begin(steps[i], COLLISION_ENEMY, 1);
        CHECK_PTR(SELF->step, furniture_step);
        foe_step(2);
        CHECK_INT(draws, 2);
        CHECK_INT(registers, 2);
        CHECK_PTR(drawn[1].what, models[i]);
        SELF->draw(SELF);
        CHECK_PTR(drawn[2].what, models[i]);
        CHECK_VEC(drawn[2].at, 10.0F, 20.0F, 30.0F, 1e-5F);
        CHECK_POPPED();
        SELF->destructor(SELF);
        CHECK_LOG("end;");
    }
}

TEST(a_hit_burns_it_up)
{
    foe_begin(furniture_sofa_step, COLLISION_ENEMY, 1);
    WORK->flags = COLLISION_DAMAGED;
    foe_step(1);
    CHECK_LOG("score 5;count;beam;");
    foe_step(20);
    CHECK_INT(WORK->mode, FURNITURE_BURN);
    foe_step(1);
    CHECK_INT(WORK->mode, FURNITURE_GONE);
    CHECK_INT(draws, 22);
    CHECK_INT(registers, 1);
    CHECK_LOG("%s", "");
    foe_step(1);
    CHECK_LOG("placement kill;");
    CHECK_INT(draws, 22);
}
