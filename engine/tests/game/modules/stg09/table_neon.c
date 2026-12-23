/* modules/stg09/table_neon.c: neon that trades places, and a wall of lamps */
#include "check.h"

#include "stg09/table_neon.c"

#include "src/object/objects.h"

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_34);
    say("texture;");
}

static NJS_MODEL *neon[3] = {&table_neon_model_0, &table_neon_model_1,
                             &table_neon_model_2};

TEST(three_tubes_trade_places)
{
    int i;

    world_begin();
    WORK->tick = 0;
    table_neon_step(SELF);
    for (i = 1; i <= 18; i++) {
        draws = 0;
        SELF->step(SELF);
        CHECK_INT(draws, 3);
        CHECK_PTR(drawn[0].what, neon[(i / 6) % 3]);
        CHECK_PTR(drawn[1].what, neon[((i / 6) + 1) % 3]);
        CHECK_PTR(drawn[2].what, neon[((i / 6) + 2) % 3]);
        CHECK_INT(WORK->tick, i % 6);
    }
    CHECK_VEC(drawn[0].at, 0.1623F, 20.0F, 27.947F, 1e-4F);
    CHECK_VEC(drawn[1].at, 19.2365F, 20.0F, 33.961F, 1e-4F);
    CHECK_VEC(drawn[2].at, 10.0F, 20.0F, 30.0F, 0.0F);
    /* 9.5, -44.5 and -17.5 degrees */
    CHECK_VEC(drawn[0].x, 0.98632F, 0.0F, -0.16487F, 1e-3F);
    CHECK_VEC(drawn[1].x, 0.71321F, 0.0F, 0.70095F, 1e-3F);
    CHECK_VEC(drawn[2].x, 0.95369F, 0.0F, 0.3008F, 1e-3F);
    CHECK_POPPED();
    world_log[0] = 0;
    SELF->draw(SELF); /* drawing alone trades nothing */
    CHECK_LOG("texture;");
    CHECK_INT(WORK->tick, 0);
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

static NJS_COLOR uvs[6][9];
static NJS_MESHSET sets[6];

static void begin_wall(void)
{
    static NJS_MODEL *lit[6] = {
        &table_neon_lamp_0_model_2, &table_neon_lamp_1_model_2,
        &table_neon_lamp_2_model_2, &table_neon_lamp_3_model_2,
        &table_neon_lamp_4_model_2, &table_neon_lamp_5_model_2};
    int i;

    world_begin();
    memset(uvs, 0, sizeof uvs);
    for (i = 0; i < 6; i++) {
        sets[i].vertuv = uvs[i];
        lit[i]->meshsets = &sets[i];
    }
    WORK->tick = 0;
    WORK->flags = 0;
    table_neon_wall_step(SELF);
    CHECK_INT(made, 7);
}

TEST(the_walls_lit_tubes_scroll_every_fourth_step)
{
    int step, i, j;

    begin_wall();
    for (step = 1; step <= 9; step++) {
        SELF->step(SELF);
        CHECK_LOG("texture;step children;");
        CHECK(WORK->flags & NEON_ACTIVE);
        for (i = 0; i < 6; i++) {
            for (j = 0; j < 9; j++) {
                CHECK_INT(uvs[i][j].tex.v,
                          j < (i < 2 ? 8 : 4) ? 32 * (step / 4) : 0);
                CHECK_INT(uvs[i][j].tex.u, 0);
            }
        }
    }
    WORK->flags |= 1;
    SELF->draw(SELF);
    CHECK_LOG("texture;step children;");
    CHECK_INT(WORK->flags, 1);
    CHECK_INT(WORK->tick, 9);
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

TEST(its_lamps_blink_then_shine)
{
    int lamp, i;

    begin_wall();
    for (lamp = 0; lamp < 6; lamp++) {
        struct task *task = &MADE(lamp)->task;

        CHECK_INT(task->work->mode, lamp);
        CHECK_PTR(task->step, table_neon_lamp_run);
        WORK->flags = NEON_ACTIVE;
        task->work->tick = 255; /* its byte wraps */
        for (i = 0; i < 256; i++) {
            draws = 0;
            task->step(task);
            CHECK_INT(draws, 1);
            CHECK_PTR(drawn[0].what,
                      table_neon_lamp_models[lamp][i >= 100      ? 2
                                                   : i % 25 > 10 ? 0
                                                                 : 1]);
        }
        WORK->flags = ~NEON_ACTIVE;
        CHECK_INT(task->work->tick, 255);
        task->step(task); /* paused, it draws and doesn't count */
        CHECK_INT(task->work->tick, 255);
        CHECK_PTR(drawn[1].what, table_neon_lamp_models[lamp][2]);
    }
}
