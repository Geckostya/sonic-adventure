/* modules/stg09/roll_prize.c: the word and model for a line on Roll's reels */
#include "check.h"

#include "stg09/roll_prize.c"

#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static int stage_act = STAGE_ACT(STAGE_CASINO, 2);
static Float alpha, shade; /* the overlay's, as last drawn */
static int covers;
static NJS_SPRITE flash; /* the last flash drawn, and its frame */
static int flash_frame;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    if (covers % 2 == 0) {
        alpha = a;
        shade = r;
    } else {
        CHECK_FLOAT(a, 0.0F);
        CHECK_FLOAT(r, 0.0F);
    }
    covers++;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    if (sprite != &card_white_sprite) {
        flash = *sprite;
        flash_frame = n;
        say("flash;");
    } else {
        CHECK_FLOAT(sprite->sx, 80.0F);
    }
}

static void begin(int symbol)
{
    int i;

    world_begin();
    made = 1;
    SELF->child = NULL;
    place(&camera.scl, 100.0F, 200.0F, 300.0F);
    place(&CAMERA_VARS(camera_work)->target, 100.0F, 200.0F, 900.0F);
    for (i = 0; i < 11; i++) {
        roll_prize_places[symbol][i].x = i * 10.0F;
        roll_prize_places[symbol][i].y = -10.0F;
        roll_prize_places[symbol][i].z = 2.0F + i;
    }
    WORK->mode = symbol;
    WORK->flags = PRIZE_WORD | PRIZE_FINAL;
    roll_prize_step(SELF);
}

static void step(int count)
{
    while (count--) {
        covers = draws = 0;
        world_log[0] = 0;
        SELF->step(SELF);
    }
}

TEST(the_screen_dims_then_whitens_and_fades)
{
    static const Float overlay[][3] = {/* step, alpha, shade */
                                       {1, 0.1F, 0.0F},    {6, 0.6F, 0.0F},
                                       {7, 0.6F, 0.0F},    {67, 0.6F, 0.0F},
                                       {68, 0.6F, 0.25F},  {69, 0.6F, 0.5F},
                                       {70, 0.85F, 0.75F}, {71, 1.1F, 1.0F},
                                       {72, 0.9F, 1.0F},   {75, 0.3F, 1.0F}};
    int i, at = 0;

    begin(0);
    CHECK_INT(WORK->flags, PRIZE_OVERLAY);
    for (i = 0; i < 10; i++) {
        step(overlay[i][0] - at);
        at = overlay[i][0];
        CHECK_INT(covers, 2);
        CHECK_NEAR(alpha, overlay[i][1], 1e-5F);
        CHECK_NEAR(shade, overlay[i][2], 1e-5F);
        CHECK_INT(WORK->flags & PRIZE_WORD, at >= 6 && at < 71 ? 0x200 : 0);
        CHECK_INT(WORK->flags & PRIZE_FINAL, at >= 64 && at < 71 ? 0x400 : 0);
    }
    CHECK_LOG("step children;");
    step(1);
    CHECK_LOG("kill;");
}

TEST(the_final_model_grows_then_stretches)
{
    begin(0);
    step(63);
    CHECK_INT(draws, 0);
    step(1);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &roll_prize_final_model);
    CHECK_NEAR(WORK->scl.x, 0.25F, 1e-5F);
    CHECK_NEAR(WORK->scl.y, 0.025F, 1e-5F);
    step(3);
    CHECK_NEAR(WORK->scl.x, 1.0F, 1e-5F);
    CHECK_NEAR(WORK->scl.y, 0.1F, 1e-5F);
    step(3);
    CHECK_NEAR(WORK->scl.x, 1.15F, 1e-5F);
    CHECK_NEAR(WORK->scl.y, 2.5F, 1e-5F);
    CHECK_INT(draws, 1);
    step(1);
    CHECK_INT(draws, 0);
}

TEST(it_stays_before_the_camera)
{
    begin(0);
    step(1);
    CHECK_VEC(WORK->pos, 100.0F, 200.0F, 304.0F, 1e-3F);
    place(&CAMERA_VARS(camera_work)->target, 100.0F, 200.0F, 0.0F);
    step(1);
    CHECK_VEC(WORK->pos, 100.0F, 200.0F, 296.0F, 1e-3F);
    place(&CAMERA_VARS(camera_work)->target, 100.0F, 900.0F, 300.0F);
    step(1);
    CHECK_VEC(WORK->pos, 100.0F, 204.0F, 300.0F, 1e-3F);
}

TEST(a_letter_flashes_in_at_a_time)
{
    static const int counts[6] = {9, 7, 8, 10, 8, 11};
    int symbol, i, steps;

    for (symbol = 0; symbol < 6; symbol++) {
        begin(symbol);
        step(5);
        CHECK_INT(made, 1);
        step(1);
        CHECK_INT(made, 1 + counts[symbol]);
        world_log[0] = 0;
        /* the first letter's flash */
        for (i = 0; i < 8; i++) {
            CHECK_INT(WORK->submode, i >= 3);
            MADE(0)->task.step(&MADE(0)->task);
            CHECK_INT(flash_frame, i);
        }
        CHECK_LOG("flash;flash;flash;flash;flash;flash;flash;flash;kill;");
        CHECK_NEAR(flash.p.x, 320.0F, 1e-4F);
        CHECK_NEAR(flash.p.y, 268.0F, 1e-3F);
        CHECK_FLOAT(flash.sx, 2.0F);
        CHECK_FLOAT(flash.sy, 2.0F);
        /* the last's, two steps later for each before it */
        i = counts[symbol] - 1;
        for (steps = 0; !world_log[0]; steps++) {
            MADE(i)->task.step(&MADE(i)->task);
        }
        CHECK_INT(steps, (i * 2) + 1);
        CHECK_NEAR(flash.p.x, 320.0F + (i * 28.0F), 1e-3F);
        CHECK_FLOAT(flash.sx, 2.0F + i);
        /* and the word as it stands then */
        WORK->submode = counts[symbol];
        step(1);
        CHECK_INT(draws, counts[symbol]);
        for (i = 0; i < draws; i++) {
            CHECK_PTR(drawn[i].what, roll_prize_models[symbol][i]);
        }
        CHECK_POPPED();
        /* it hangs upside down on a camera that faces +z */
        CHECK_NEAR(drawn[1].at.x - drawn[0].at.x, 0.3F, 1e-4F);
        CHECK_NEAR(drawn[0].at.y - WORK->pos.y, 0.3F, 1e-3F);
    }
}

TEST(it_goes_with_the_act)
{
    begin(0);
    frame_step = 1;
    step(20);
    CHECK_INT(WORK->tick, 75);
    frame_step = 0;
    step(1);
    stage_act = STAGE_ACT(STAGE_CASINO, 1);
    step(1);
    CHECK_LOG("kill;");
    CHECK_INT(WORK->tick, 74);
    SELF->destructor(SELF);
    CHECK_LOG("%s", "");
}
