/* modules/stg09/table_lamps.c: the pinball tables' nineteen lamps */
#include "check.h"

#include "stg09/table_lamps.c"

#include "src/object/objects.h"

static Float alpha[2]; /* the material's last two */

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_34);
    say("texture;");
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    alpha[0] = alpha[1];
    alpha[1] = a;
    CHECK_FLOAT(r, g);
    CHECK_FLOAT(g, b);
    say("%g;", r);
}

#define LAMP(kind) (&MADE(kind)->task)
#define LAMP_WORK(kind) (&MADE(kind)->body.work)

static void begin(void)
{
    int i;

    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    casino_flags = 0;
    for (i = 0; i < TABLE_LAMPS; i++) {
        struct table_lamp_place *at = &table_lamp_places[i];

        place(&at->pos, (Float)i, 100.0F + (Float)i, 200.0F + (Float)i);
        at->scale_x = 2.0F + (Float)i;
        at->scale_z = 3.0F + (Float)i;
        at->ang_y = 0x4000;
        at->phase = 0x4000 + i;
    }
    WORK->flags = 0;
    table_lamps_step(SELF);
    WORK->flags = TABLE_LAMPS_PULSING;
    draws = 0;
    world_log[0] = 0;
}

static Bool lit(int kind)
{
    int before = draws;

    world_log[0] = 0;
    LAMP(kind)->step(LAMP(kind));
    if (draws == before) {
        CHECK_LOG("%s", "");
        return FALSE;
    }
    CHECK_INT(draws, before + 1);
    CHECK_LOG("1;0;");
    CHECK_FLOAT(alpha[1], 0.0F);
    CHECK_POPPED();
    return TRUE;
}

TEST(each_stands_in_its_place)
{
    int i;

    begin();
    CHECK_INT(made, 1 + TABLE_LAMPS);
    for (i = 0; i < TABLE_LAMPS; i++) {
        struct task_work *work = LAMP_WORK(i);

        CHECK_PTR(LAMP(i)->step, table_lamp_run);
        CHECK_INT(work->mode, i);
        CHECK_VEC(work->pos, (Float)i, 100.0F + (Float)i, 200.0F + (Float)i,
                  0.0F);
        CHECK_VEC(work->scl, 2.0F + (Float)i, 1.0F, 3.0F + (Float)i, 0.0F);
        CHECK_INT(work->ang.y, 0x4000);
        CHECK_INT(VARS(work)->phase, 0x4000 + i);
    }
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

TEST(they_pulse_in_steps_and_not_in_draws)
{
    begin();
    SELF->draw(SELF);
    CHECK_INT(WORK->flags & TABLE_LAMPS_PULSING, 0);
    CHECK_LOG("texture;step children;");
    CHECK(lit(0));
    CHECK_INT(VARS(LAMP_WORK(0))->phase, 0x4000);
    CHECK_NEAR(alpha[0], 1.0F, 1e-5F);
    WORK->flags = 1;
    SELF->step(SELF);
    CHECK_INT(WORK->flags, 1 | TABLE_LAMPS_PULSING);
    CHECK_LOG("texture;step children;");
    CHECK(lit(0));
    CHECK_INT(VARS(LAMP_WORK(0))->phase, 0x4200);
    CHECK_NEAR(alpha[0], 0.9988F, 1e-3F);
    /* past three quarters of a turn it starts over */
    VARS(LAMP_WORK(0))->phase = 0xc000;
    CHECK(lit(0));
    CHECK_INT(VARS(LAMP_WORK(0))->phase, 0xc200);
    CHECK(lit(0));
    CHECK_INT(VARS(LAMP_WORK(0))->phase, 0x4000);
}

TEST(three_models)
{
    int i;

    begin();
    for (i = 0; i < TABLE_LAMPS; i++) {
        struct drawn *draw = &drawn[draws];

        casino_flags = 0;
        if (!lit(i)) {
            casino_flags = ~0U;
            LAMP_WORK(i)->timer = 9;
            LAMP_WORK(i)->flags = TABLE_LAMP_SEEN_UP;
            CHECK(lit(i));
        }
        CHECK_PTR(draw->what, i < 3    ? &table_lamp_model_0
                              : i < 10 ? &table_lamp_model_1
                                       : &table_lamp_model_2);
        CHECK_VEC(draw->at, (Float)i, 100.0F + (Float)i, 200.0F + (Float)i,
                  1e-4F);
        CHECK_VEC(draw->x, 0.0F, 0.0F, -2.0F - (Float)i, 1e-4F);
        CHECK_VEC(draw->y, 0.0F, 1.0F, 0.0F, 1e-4F);
        CHECK_VEC(draw->z, 3.0F + (Float)i, 0.0F, 0.0F, 1e-4F);
    }
}

/* the lamps lit while a bit is set, or while it's clear */
TEST(what_lights_each)
{
    static const struct {
        int kind;
        Uint32 flag;
        Bool when_set;
    } rules[] = {
        {6, CASINO_SHOOGAI_L_DOWN, TRUE},
        {7, CASINO_SHOOGAI_R_DOWN, TRUE},
        {8, CASINO_SHOOGAI_L_DOWN, FALSE},
        {9, CASINO_SHOOGAI_R_DOWN, FALSE},
        {12, CASINO_DROP_TARGET_2_UP, TRUE},
        {13, CASINO_DROP_TARGET_1_UP, TRUE},
        {14, CASINO_DROP_TARGET_0_UP, TRUE},
        {15, CASINO_SHOOGAI_R_DOWN, TRUE},
        {16, CASINO_SHOOGAI_L_DOWN, TRUE},
        {17, CASINO_SHOOGAI_L_DOWN, FALSE},
        {18, CASINO_SHOOGAI_R_DOWN, FALSE},
    };
    static const int always[] = {0, 1, 2, 10, 11};
    size_t i;

    begin();
    for (i = 0; i < sizeof rules / sizeof *rules; i++) {
        Angle *phase = &VARS(LAMP_WORK(rules[i].kind))->phase;
        Angle before = *phase;

        casino_flags = rules[i].flag;
        CHECK_INT(lit(rules[i].kind), rules[i].when_set);
        casino_flags = ~rules[i].flag;
        CHECK_INT(lit(rules[i].kind), !rules[i].when_set);
        CHECK_INT(*phase, before + 0x200); /* only the lit step pulsed */
    }
    for (i = 0; i < sizeof always / sizeof *always; i++) {
        casino_flags = 0;
        CHECK(lit(always[i]));
        casino_flags = ~0U;
        CHECK(lit(always[i]));
    }
    LAMP_WORK(0)->mode = TABLE_LAMPS; /* no such kind */
    CHECK(!lit(0));
}

TEST(a_stoppers_lamp_flashes_as_it_comes_up)
{
    static const Uint32 stoppers[3] = {CASINO_STOPPER_C_UP, CASINO_STOPPER_L_UP,
                                       CASINO_STOPPER_R_UP};
    int i, j;

    begin();
    for (i = 0; i < 3; i++) {
        struct task_work *work = LAMP_WORK(3 + i);

        casino_flags = ~stoppers[i];
        CHECK(!lit(3 + i));
        CHECK_INT(work->flags, 0);
        casino_flags = stoppers[i];
        VARS(work)->phase = 77;
        CHECK(!lit(3 + i)); /* it sees it first, and lights from the next */
        CHECK_INT(work->timer, 128);
        CHECK_INT(VARS(work)->phase, 0x4000);
        for (j = 0; j < 128; j++) {
            CHECK(lit(3 + i));
        }
        CHECK(!lit(3 + i));
        CHECK_INT(work->timer, 0);
        CHECK(!lit(3 + i));
        casino_flags = 0;
        CHECK(!lit(3 + i));
        CHECK_INT(work->flags, 0);
        casino_flags = stoppers[i];
        CHECK(!lit(3 + i));
        CHECK(lit(3 + i));
        CHECK_INT(VARS(work)->phase, 0x4200);
    }
}
