/* modules/al_race/cheer_chao.c: a Chao that cheers over and over */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/cheer_chao.c"
#undef rand

#include "things.h"

static NJS_MOTION cheer;
static Float frame_drawn;

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &dat_0cbd2780);
    note_draw(action);
    frame_drawn = frame;
}

static void begin(Float at)
{
    world_begin();
    cheer.nbFrame = 21;
    dat_0cbd2780.motion = &cheer;
    DICE(at);
    cheer_chao_init(SELF);
}

TEST(a_cheer_starts_anywhere_and_repeats)
{
    begin(0.25);
    CHECK_FLOAT(CHEER_CHAO(SELF)->frame, 5.0F);
    cheer_chao_step(SELF);
    CHECK_FLOAT(frame_drawn, 5.5F);
    CHECK_INT(registers, 1);
    begin(0.96875);
    CHECK_FLOAT(CHEER_CHAO(SELF)->frame, 19.375F);
    cheer_chao_step(SELF);
    cheer_chao_step(SELF);
    CHECK_FLOAT(frame_drawn, 0.375F);
    CHEER_CHAO(SELF)->frame = 19.5F;
    cheer_chao_step(SELF);
    CHECK_FLOAT(frame_drawn, 0.0F);
}

TEST(a_cheer_draws_large_on_a_frame_s_first_step)
{
    begin(0.0);
    WORK->ang.y = 0x4000;
    cheer_chao_step(SELF);
    CHECK_INT(draws, 1);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.3F, 1e-5F);
    CHECK_POPPED();
    frame_step = 1;
    cheer_chao_step(SELF);
    CHECK_INT(draws, 1);
}

TEST(a_cheer_far_away_ends)
{
    begin(0.0);
    far_away = TRUE;
    cheer_chao_step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
}

TEST(a_cheer_in_the_editor_touches_nothing)
{
    world_begin();
    dat_0cbd2780.motion = &cheer;
    cheer.nbFrame = 21;
    editing = TRUE;
    WORK->collision = NULL;
    DICE(0.0);
    cheer_chao_init(SELF);
    CHECK_PTR(WORK->collision, NULL);
    cheer_chao_step(SELF);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 1);
}
