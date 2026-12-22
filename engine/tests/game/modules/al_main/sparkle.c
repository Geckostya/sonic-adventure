/* modules/al_main/sparkle.c: glints, what leaves them behind, and glitter */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/sparkle.c"
#undef rand

#include "src/object/objects.h"

static int sprite_frame;
static NJS_SPRITE *sprite;
static Float material, drawn_material;

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material = alpha;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    sprite = sp;
    sprite_frame = n;
    drawn_material = material;
    note_draw(sp);
}

static NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

/* the task last made, and a step of it */
#define LAST (&units[made - 1])
#define LAST_WORK (&LAST->body.work)

static void step(struct unit *unit)
{
    world_log[0] = 0;
    unit->task.step(&unit->task);
}

TEST(no_task_no_sparkle)
{
    world_begin();
    no_tasks = TRUE;
    alife_sparkle_create(&pos, 1.0F);
    alife_sparkle_spiral_create(&pos);
    alife_sparkle_gather_create(&pos);
    alife_sparkle_burst_create(&pos);
    alife_glitter_create(&pos);
    alife_glitter_create_slow(&pos);
    CHECK_INT(made, 1);
}

TEST(a_glint_plays_four_frames_and_sinks)
{
    int i;

    world_begin();
    frame_step = 0;
    alife_sparkle_create(&pos, 2.5F);
    /* nine thirds in floats fall a hair short of 3, and twelve of 4. so each
     * of the last two frames starts or ends a step late */
    for (i = 1; i < 13; i++) {
        step(LAST);
        CHECK_INT(draws, i);
        CHECK_INT(sprite_frame, i == 9 ? 2 : i == 12 ? 3 : i / 3);
        CHECK_LOG("%s", "");
    }
    CHECK_PTR(sprite, &glint_sprite);
    CHECK_FLOAT(drawn_material, 0.3F);
    CHECK_FLOAT(material, 0.0F);
    CHECK_VEC(drawn[0].at, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_VEC(drawn[2].at, 1.0F, 1.97F, 3.0F, 1e-5F);
    CHECK_FLOAT(drawn[0].x.x, 2.5F);
    CHECK_INT(leave_asks, 12);
    CHECK_POPPED();
    step(LAST);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 12);
    frame_step = 1;
    step(LAST);
    CHECK_LOG("%s", "");
}

TEST(a_spiral_leaves_three_turns_of_glints)
{
    struct unit *spiral;
    int i;

    world_begin();
    alife_sparkle_spiral_create(&pos);
    spiral = LAST;
    DICE(0.5);
    for (i = 1; i <= 48; i++) {
        made = 2;
        step(spiral);
        CHECK_INT(made, 3);
        CHECK_NEAR(LAST_WORK->pos.y, 2.0F + i / 16.0F, 1e-4F);
        CHECK_LOG(i == 48 ? "kill;" : "%s", "");
        if (i == 4) {
            CHECK_VEC(LAST_WORK->pos, 1.0F, 2.25F, 6.0F, 1e-4F);
        }
    }
    CHECK_FLOAT(SCALE(LAST_WORK), 1.0F);
}

TEST(ten_trails_gather_in)
{
    struct unit *trail;
    int i, glints = 0;

    world_begin();
    /* a quarter turn round, level */
    DICE(0.25, 0.0, 0.0);
    alife_sparkle_gather_create(&pos);
    CHECK_INT(made, 11);
    trail = &units[1];
    CHECK_VEC(trail->body.work.pos, 1.0F, 2.0F, 8.0F, 1e-3F);
    CHECK_VEC(*SPEED(&trail->body.work), 0.0F, 0.0F, -4.0F / 30.0F, 1e-4F);
    for (i = 1; i < 30; i++) {
        made = 11;
        step(trail);
        glints += made - 11;
        CHECK_LOG("%s", "");
        CHECK_INT(made - 11, i == 16);
    }
    CHECK_NEAR(trail->body.work.pos.z, 8.0F - 29 * 4.0F / 30.0F, 1e-3F);
    step(trail);
    CHECK_LOG("kill;");
    CHECK_INT(glints, 1);
}

TEST(a_trail_starts_up_or_down)
{
    world_begin();
    DICE(0.0, 0.125, 1.0 - 1.0 / 32768.0);
    alife_sparkle_gather_create(&pos);
    CHECK_VEC(units[1].body.work.pos, 1.0F + 3.5355F, 2.0F + 3.5355F, 3.0F,
              1e-3F);
    CHECK_INT(units[1].body.work.tick, 254);
}

TEST(ten_trails_burst_and_fall)
{
    struct unit *trail;
    int i;

    world_begin();
    DICE(0.0, 0.5, 1.0 - 1.0 / 32768.0, 0.0);
    alife_sparkle_burst_create(&pos);
    CHECK_INT(made, 11);
    trail = &units[1];
    CHECK_VEC(*SPEED(&trail->body.work), 0.5F, 0.5F, -0.5F, 1e-4F);
    CHECK_VEC(trail->body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    step(trail);
    CHECK_VEC(trail->body.work.pos, 1.5F, 2.4F, 2.5F, 1e-3F);
    for (i = 2; i < 15; i++) {
        made = 11;
        step(trail);
        CHECK_INT(made - 11, i == 8);
        CHECK_LOG("%s", "");
    }
    CHECK_NEAR(SPEED(&trail->body.work)->y, -0.9F, 1e-5F);
    SPEED(&trail->body.work)->y = -0.95F;
    TASK_TIMER(&trail->body.work) = 3;
    step(trail);
    CHECK_FLOAT(SPEED(&trail->body.work)->y, -1.0F);
    step(trail);
    step(trail);
    CHECK_LOG("kill;");
}

TEST(glitter_drifts_and_plays_eight_frames)
{
    int i;

    world_begin();
    frame_step = 0;
    DICE(0.0, 0.5, 0.75);
    alife_glitter_create(&pos);
    CHECK_VEC(LAST_WORK->pos, 1.5F, 2.0F, 2.75F, 1e-6F);
    CHECK_VEC(*SPEED(LAST_WORK), 0.5F, 0.0F, -0.25F, 1e-6F);
    step(LAST);
    CHECK_VEC(*SPEED(LAST_WORK), 0.495F, -0.001F, -0.2475F, 1e-6F);
    CHECK_VEC(drawn[0].at, 1.995F, 1.999F, 2.5025F, 1e-5F);
    CHECK_PTR(sprite, &fleck_sprite);
    CHECK_FLOAT(material, 0.0F);
    CHECK_POPPED();
    for (i = 2; i < 29; i++) {
        step(LAST);
    }
    CHECK_LOG("%s", "");
    CHECK_INT(sprite_frame, 7);
    VARS(LAST_WORK)->frame = 7.8F;
    step(LAST);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 28);
    DICE(0.0);
    alife_glitter_create_slow(&pos);
    CHECK_VEC(LAST_WORK->pos, 1.5F, 2.5F, 3.5F, 1e-6F);
    CHECK_VEC(*SPEED(LAST_WORK), 0.05F, 0.05F, 0.05F, 1e-6F);
    CHECK_FLOAT(VARS(LAST_WORK)->rate, 8.0F / 90.0F);
    frame_step = 1;
    step(LAST);
    CHECK_INT(draws, 28);
}
