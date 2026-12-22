/* modules/b_chaos4/hit.c: a hit bursts Chaos 4 into drops, which come back
 * and make him again */
#include "check.h"

#include "b_chaos4/hit.c"

#define OWN_TASK_KILL
#include "modules/b_chaos4/chaos4.h"

static struct task drops[32];
static struct task_work drop_works[32];
static struct burst_drop drop_records[32];
static int made, records, killed, splashes;
static Bool no_memory;
static NJS_POINT3 splash_at;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 3);
    CHECK_PTR(step, burst_drop_step);
    CHECK(made < 32);
    memset(&drops[made], 0, sizeof drops[made]);
    memset(&drop_works[made], 0, sizeof drop_works[made]);
    drops[made].work = &drop_works[made];
    drops[made].step = step;
    return &drops[made++];
}

void *heap_calloc(int count, int size)
{
    CHECK_INT(count, 1);
    CHECK_INT(size, sizeof(struct burst_drop));
    if (no_memory) {
        return NULL;
    }
    memset(&drop_records[records], 0, sizeof drop_records[records]);
    return &drop_records[records++];
}

void task_kill(struct task *task)
{
    CHECK(task >= drops && task < drops + 32);
    killed++;
}

void chaos4_emeralds_create(void)
{
    say("emeralds;");
}

void chaos_emerald_return_all(void)
{
    say("emeralds back;");
}

void chaos4_splash_create(NJS_POINT3 *pos)
{
    splash_at = *pos;
    splashes++;
}

static void begin(Float health)
{
    swamp_begin(BOSS_HIT);
    chaos.health = health;
    own.draw = DRAW_BODY;
    boss_body.pos.y = 50.0F;
    boss_collision.flags = COLLISION_TARGET;
    chaos4_pos = &boss_body.pos;
    chaos4_scale = &boss_body.scl;
    brain_shown = 1;
    made = records = killed = splashes = 0;
    no_memory = FALSE;
}

static void hit(void)
{
    chaos4_hit(&boss_body, &boss_motion, &chaos);
}

TEST(a_hit_bursts_him_into_25_drops)
{
    int i;

    begin(3.0F);
    hit();
    CHECK_FLOAT(chaos.health, 2.0F);
    CHECK_INT(chaos.blink, 1);
    CHECK_INT(made, 25);
    CHECK_INT(brain_shown, 0);
    CHECK_INT(own.draw, 0);
    CHECK_FLOAT(own.speed.y, -2.0F);
    CHECK(!(boss_collision.flags & COLLISION_TARGET));
    CHECK_FLOAT(drop_works[24].pos.y, 50.0F);
    CHECK_LOG("shapes 0;emeralds;held 16d;");
    for (i = 0; i < 120; i++) {
        hit();
    }
    CHECK_LOG("");
    hit();
    CHECK_LOG("emeralds back;");
    CHECK_INT(own.draw, DRAW_BLOB);
    CHECK_FLOAT(boss_body.scl.x, 0.0F);
    boss_body.scl.x = 0.95F; /* as the drops make him grow */
    hit();
    CHECK_INT(boss_next_mode, BOSS_HIT);
    boss_body.scl.x = 0.96F;
    boss_shapes[6].levels = 3 | SHAPE_HURTS_PLAYERS;
    hit();
    MODES(BOSS_SWIM, BOSS_HIT);
    CHECK_INT(own.draw, DRAW_BODY);
    CHECK_INT(brain_shown, 1);
    CHECK_INT(boss_shapes[6].levels, 1 | SHAPE_HURTS_PLAYERS);
    CHECK_LOG("stop 16d;");
}

TEST(his_last_hit_clears_the_stage)
{
    int i;

    begin(1.0F);
    hit();
    CHECK_LOG("shapes 0;emeralds;fade 0;clear;");
    for (i = 0; i < 200; i++) {
        hit();
    }
    CHECK_LOG("");
    CHECK_INT(boss_next_mode, BOSS_HIT);
}

TEST(without_memory_a_drop_goes)
{
    begin(3.0F);
    no_memory = TRUE;
    burst_drop_create(&boss_body.pos);
    CHECK_INT(killed, 1);
}

/* a drop thrown out with a pitch and a yaw, shares of a turn */
static void throw_out(Float y, Float pitch, Float yaw)
{
    begin(3.0F);
    boss_body.pos.y = y;
    roll_all(0.5F);
    rolls[1] = pitch; /* the first is its wobble */
    rolls[2] = yaw;
    burst_drop_create(&boss_body.pos);
    drops[0].step(&drops[0]);
}

TEST(a_drop_flies_out_and_falls_into_the_swamp)
{
    int i;

    throw_out(50.0F, 0.0F, 0.25F);
    CHECK_INT(drop_works[0].mode, DROP_FALLING);
    CHECK_NEAR(drop_works[0].pos.x, 11.0F, 1e-3F); /* 10, and a step */
    CHECK_NEAR(drop_works[0].pos.y, 50.0F, 1e-3F);
    CHECK_NEAR(drop_records[0].speed.y, -9.8F / 360.0F, 1e-5F);
    for (i = 1; i < 47; i++) { /* it falls 30 in 47 steps */
        drops[0].step(&drops[0]);
    }
    CHECK_INT(splashes, 0);
    drops[0].step(&drops[0]);
    drops[0].step(&drops[0]);
    CHECK_INT(splashes, 5);
    CHECK_LOG("sound 16e;");
    CHECK_NEAR(splash_at.x, drop_works[0].pos.x - 1.0F, 1e-3F);
    for (; drop_works[0].mode == DROP_FALLING; i++) {
        drops[0].step(&drops[0]);
        CHECK(i < 200);
    }
    CHECK_INT(splashes, 5); /* once */
    CHECK_FLOAT(drop_works[0].pos.y, -30.0F);
    CHECK_FLOAT(drop_records[0].speed.x, 0.0F);
    CHECK_INT(i + 2, 121);
}

TEST(a_drop_that_starts_in_the_swamp_makes_no_splash)
{
    throw_out(15.0F, 0.0F, 0.0F);
    drops[0].step(&drops[0]);
    CHECK_INT(splashes, 0);
    CHECK_LOG("");
}

TEST(a_drop_comes_back_and_he_grows)
{
    throw_out(0.0F, 0.0F, 0.0F);
    memset(&boss_body.scl, 0, sizeof boss_body.scl);
    drop_works[0].mode = DROP_RETURN;
    drop_works[0].pos.x = 100.0F;
    drop_works[0].pos.y = drop_works[0].pos.z = 0.0F;
    drops[0].step(&drops[0]);
    CHECK_FLOAT(drop_works[0].pos.x, 99.0F);
    CHECK_INT(killed, 0);
    CHECK_FLOAT(boss_body.scl.x, 0.0F);
    drop_works[0].pos.x = 10.0F;
    drops[0].step(&drops[0]);
    CHECK_INT(killed, 1);
    CHECK_NEAR(boss_body.scl.x, 0.04F, 1e-6F);
    CHECK_NEAR(boss_body.scl.y, 0.04F, 1e-6F);
    CHECK_NEAR(boss_body.scl.z, 0.04F, 1e-6F);
    /* once he is whole, the rest go from wherever they are */
    boss_body.scl.x = boss_body.scl.y = boss_body.scl.z = 0.96F;
    drop_works[0].pos.x = 100.0F;
    drops[0].step(&drops[0]);
    CHECK_INT(killed, 2);
}
