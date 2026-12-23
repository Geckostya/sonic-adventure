/* modules/b_egm2/cannons.c: the Egg Walker's three shells, how he aims them,
 * how they fly and burst, and their trails */
#include "check.h"

#include "b_egm2/cannons.c"

#include "modules/b_egm2/walker.h"

static int sprites;
static Float sprite_frame;

void njDrawSprite3D(NJS_SPRITE *sprite, Int frame, Uint32 attr)
{
    CHECK_PTR(sprite, &egm2_trail_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    sprite_frame = (Float)frame;
    sprites++;
}

static struct task_work camera;

static void begin(void)
{
    walker_begin(EGG_WALKER_CANNONS);
    hero.pos.z -= 260.0F;
    camera_work = &camera;
    frame_step = 0;
    sprites = 0;
}

/* a shell alone: no trails */
static void fly(int child)
{
    int steps = 0;

    while (children[child].task.step == egm2_missile_step) {
        STEP_CHILD(child);
        CHECK(++steps < 500);
    }
}

TEST(three_shells_come_ever_nearer)
{
    static const int angles[3] = {0, 0x1234, 0xc000};
    Float x, z, short_by[3];
    int turned, i, steps;

    for (turned = 0; turned < 3; turned++) {
        begin();
        roll_all(0.9F);
        boss_body.ang.y = angles[turned];
        hero.pos.x += 60.0F;
        for (steps = 0; boss_next_mode == EGG_WALKER_CANNONS; steps++) {
            egg_walker_cannons(&boss);
        }
        CHECK_INT(steps, 3 * 32);
        CHECK_INT(made, 3);
        CHECK_LOG("sound 1d9;sound 1d9;sound 1d9;");
        CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
        CHECK_INT(boss_last_mode, EGG_WALKER_CANNONS);
        CHECK_INT(boss_body.submode, 0);
        for (i = 0; i < 3; i++) {
            fly(i);
            x = CHILD(i)->pos.x - hero.pos.x;
            z = CHILD(i)->pos.z - hero.pos.z;
            short_by[i] = njSqrt((x * x) + (z * z));
        }
        CHECK(short_by[0] > short_by[1]);
        CHECK(short_by[1] > short_by[2]);
        CHECK(short_by[2] < 8.0F);
        CHECK(short_by[0] > 50.0F);
        CHECK_INT(allocated, given_back);
    }
}

TEST(a_shell_bursts_below_the_ground)
{
    begin();
    roll_all(0.9F);
    egm2_missile_shoot(&boss_body.pos, 0.0F, 0.0F, 2.0F);
    CHILD(0)->pos.y = 1.0F;
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->ang.z, 0x10000 / 30);
    CHECK_INT(CHILD(0)->mode, MISSILE_FLY);
    CHECK_NEAR(CHILD(0)->pos.z, WALK_Z_MIDDLE + 2.0F, 1e-3F);
    CHECK_INT(registered, 1);
    while (children[0].task.step == egm2_missile_step) {
        STEP_CHILD(0);
    }
    CHECK_LOG("sound 1db;shake 3;");
    CHECK_INT(blasts, 1);
    CHECK_INT(blast.flags, BLAST_COPY_POS | BLAST_HURTS);
    CHECK_INT(blast.grow_end, 20);
    CHECK_INT(blast.fade_start, 40);
    CHECK_INT(blast.end, 60);
    CHECK_FLOAT(blast.size, 25.0F);
    CHECK(blast_pos.y < 0.0F);
    CHECK_INT(killed, 1);
}

TEST(no_task_or_memory_no_shell)
{
    begin();
    no_memory = TRUE;
    egm2_missile_shoot(&boss_body.pos, 0.0F, 0.0F, 2.0F);
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    egm2_missile_shoot(&boss_body.pos, 0.0F, 0.0F, 2.0F);
    egm2_trail_create(&boss_body.pos);
    CHECK_INT(made, 1);
}

TEST(a_shell_leaves_a_trail_one_step_in_five)
{
    begin();
    egm2_missile_shoot(&boss_body.pos, 0.0F, 0x4000, 9.0F);
    roll_all(0.21F);
    STEP_CHILD(0);
    CHECK_INT(made, 1);
    roll_all(0.19F);
    STEP_CHILD(0);
    CHECK_INT(made, 2);
    CHECK_FLOAT(CHILD(1)->pos.y, CHILD(0)->pos.y);
}

TEST(a_trail_plays_and_ends)
{
    int steps;

    begin();
    egm2_trail_create(&boss_body.pos);
    roll_all(0.5F);
    STEP_CHILD(0);
    CHECK_FLOAT(sprite_frame, 1.0F);
    for (steps = 0; killed == 0; steps++) {
        STEP_CHILD(0);
        CHECK(sprite_frame <= TRAIL_LAST);
        CHECK(steps < 100);
    }
    CHECK_INT(steps, 13); /* 6 frames, half a step, and one more */
    CHECK_FLOAT(sprite_frame, TRAIL_LAST);
    CHECK_INT(sprites, 14);
}
