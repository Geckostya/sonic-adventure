/* src/player/fish.c: what Big's fish share, and the frog */
#include <stdlib.h>

static int random_value;

static int test_rand(void)
{
    return random_value;
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/fish.c"
#undef rand

static NJS_MATRIX stack[4];
static struct task fish, other_fish, lure;
static struct task_work work, other_work, lure_work, player;
static struct fish_motion motion;
static struct task_motion player_moves;
static struct player record;
static NJS_MOTION swim, kick;
static int kills, sounds, sound, shakes, fights, draws, registered, stage_act;
static Bool hit, free_of_fishing;
static NJS_VECTOR swept;
static Float drawn_frame;
static NJS_ACTION *drawn;
static NJS_POINT3 drawn_at;

void task_kill(struct task *of)
{
    CHECK_PTR(of, &fish);
    kills++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_FLOAT(x, work.pos.x);
    sound = se;
    sounds++;
    return 0;
}

int sound_play(int se, int id, int priority, int volume)
{
    sound = se;
    sounds++;
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    shakes = (power * 10000) + (freq * 100) + time;
}

void fishing_start_fight(void)
{
    fights++;
}

Float fishing_get_water(void)
{
    return 77.0F;
}

void fishing_hook_point(NJS_POINT3 *pos)
{
    pos->x = 8.0F;
    pos->y = 9.0F;
}

Bool big_not_fishing(struct task *of)
{
    return free_of_fishing;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void collision_register(struct task_work *of)
{
    CHECK_PTR(of, &work);
    registered++;
}

Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    CHECK_FLOAT(radius, 5.5F);
    CHECK_FLOAT(pos->x, work.pos.x);
    CHECK_INT(ang->x, 0);
    swept = *speed;
    return hit;
}

void draw_action(NJS_ACTION *of, Float frame)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    drawn = of;
    drawn_frame = frame;
    njCalcPoint(NULL, &zero, &drawn_at);
    draws++;
}

static void setup(void)
{
    njInitMatrix(stack, 4, 0);
    fish.work = &work;
    fish.motion = (struct task_motion *)&motion;
    other_fish.work = &other_work;
    lure.work = &lure_work;
    big_lure = &lure;
    big_catch = NULL;
    player_work[0] = &player;
    player_motion[0] = &player_moves;
    player_moves.record = &record;
    swim.nbFrame = 60;
    kick.nbFrame = 50;
    frog_swim_action.motion = &swim;
    frog_kick_action.motion = &kick;
    FISH_VARS(&work)->action = &frog_swim_action;
    random_value = RAND_MAX;
    fishing_flags = FISHING_CAMERA;
}

TEST(a_wandering_fish_turns_a_degree_every_third_step)
{
    int i;

    setup();
    work.ang.y = 0xffff;
    fish_wander(&fish);
    CHECK_INT(work.ang.y, NJM_DEG_ANG(1) - 1);
    for (i = 0; i < 2; i++) {
        fish_wander(&fish);
        CHECK_INT(work.ang.y, NJM_DEG_ANG(1) - 1);
    }
    fish_wander(&fish);
    CHECK_INT(work.ang.y, (2 * NJM_DEG_ANG(1)) - 1);
}

static Bool ahead(Float x, Float z)
{
    NJS_POINT3 point = {x, 0.0F, z};

    motion.aim.y = -1;
    return fish_keep_ahead_of_player(&fish, &point);
}

TEST(a_fish_keeps_within_30_degrees_ahead_of_big)
{
    setup();
    CHECK_INT(ahead(100.0F, 0.0F), TRUE);
    CHECK_INT(ahead(100.0F, 57.0F), TRUE);
    CHECK_INT(ahead(100.0F, -57.0F), TRUE);
    CHECK_INT(motion.aim.y, -1);
    CHECK_INT(ahead(100.0F, 58.5F), FALSE);
    CHECK_NEAR(motion.aim.y, 0x1558 + NJM_DEG_ANG(100), 0x40);
    CHECK_INT(ahead(0.0F, 100.0F), FALSE);
    CHECK_NEAR(motion.aim.y, 0x4000 + NJM_DEG_ANG(100), 2);
    CHECK_INT(ahead(0.0F, -100.0F), FALSE);
    CHECK_NEAR(motion.aim.y, 0xc000 - NJM_DEG_ANG(100), 2);
    CHECK_INT(ahead(100.0F, -58.5F), FALSE);
    CHECK_NEAR(motion.aim.y, 0xeaa8 - NJM_DEG_ANG(100), 0x40);
    /* too far away it heads back */
    CHECK_INT(ahead(301.0F, 0.0F), FALSE);
    CHECK_INT(motion.aim.y, 0x8000);
    CHECK_INT(ahead(299.0F, 0.0F), TRUE);
    player.ang.y = 0x4000;
    CHECK_INT(ahead(0.0F, 100.0F), TRUE);
    CHECK_INT(ahead(0.0F, 301.0F), FALSE);
    CHECK_INT(motion.aim.y, 0xc000);
}

TEST(a_fish_turns_to_the_lure_half_a_degree_at_a_time)
{
    setup();
    /* a heading of 0 faces -x, and 0x4000 faces +z */
    lure_work.pos.x = -10.0F;
    work.ang.y = 0x1000;
    fish_turn_to_lure(&fish);
    CHECK_INT(motion.aim.y, 0);
    CHECK_INT(work.ang.y, 0xf80);
    work.ang.y = 0xffc0;
    fish_turn_to_lure(&fish);
    CHECK_INT(work.ang.y, 0x40);
    lure_work.pos.x = 0.0F;
    lure_work.pos.z = 10.0F;
    fish_turn_to_lure(&fish);
    CHECK_INT(motion.aim.y, 0x4000);
    CHECK_INT(work.ang.y, 0xc0);
    big_lure = NULL;
    fish_turn_to_lure(&fish);
    CHECK_INT(work.ang.y, 0xc0);
}

TEST(a_fish_swims_on_kicks_and_slows)
{
    setup();
    fish_swim(&fish);
    CHECK_NEAR(swept.x, -0.2F, 0.0001F);
    CHECK_NEAR(work.pos.x, -0.1F, 0.0001F);
    CHECK_NEAR(motion.speed.x, -0.1F, 0.0001F);
    fish_swim(&fish);
    CHECK_NEAR(motion.speed.x, -0.096F, 0.0001F);
    FISH_VARS(&work)->frame = 25.1F;
    work.ang.y = 0x4000;
    fish_swim(&fish);
    CHECK_NEAR(motion.speed.x, 0.0F, 0.0001F);
    CHECK_NEAR(motion.speed.z, 0.2F, 0.0001F);
    FISH_VARS(&work)->frame = 45.0F;
    fish_swim(&fish);
    CHECK_NEAR(motion.speed.z, 0.196F, 0.0001F);
    FISH_VARS(&work)->frame = 25.0F;
    fish_swim(&fish);
    CHECK_NEAR(motion.speed.z, 0.192F, 0.0001F);
    /* below 0.05 it swims at 0.1 again */
    motion.speed.z = 0.049F;
    fish_swim(&fish);
    CHECK_NEAR(motion.speed.z, 0.1F, 0.0001F);
    hit = TRUE;
    lure_work.pos = work.pos;
    fish_swim(&fish);
    CHECK_FLOAT(motion.speed.z, 0.0F);
    CHECK_FLOAT(work.pos.z, lure_work.pos.z);
}

static Bool watch(Float x, Float size, Float interest)
{
    lure_work.pos.x = x;
    work.scl.y = size;
    motion.interest = interest;
    return fish_watch_lure(&fish);
}

TEST(a_twitching_lure_draws_a_fish)
{
    setup();
    fishing_flags = FISHING_CAMERA | FISHING_TWITCH;
    CHECK_INT(watch(-20.0F, 0.0F, 0.5F), FALSE);
    CHECK_FLOAT(motion.interest, 2.5F);
    CHECK_INT(watch(-20.0F, 0.0F, 1.0F), TRUE);
    CHECK_FLOAT(motion.interest, 3.0F);
    /* behind it, only by 1 */
    CHECK_INT(watch(20.0F, 0.0F, 1.0F), FALSE);
    CHECK_FLOAT(motion.interest, 2.0F);
    CHECK_INT(watch(20.0F, 0.0F, 2.0F), TRUE);
    /* on top of it, by 1 */
    CHECK_INT(watch(0.0F, 0.0F, 1.0F), FALSE);
    CHECK_FLOAT(motion.interest, 2.0F);
    fishing_flags = FISHING_CAMERA;
    CHECK_INT(watch(-20.0F, 0.0F, 9.0F), FALSE);
    CHECK_INT(watch(20.0F, 0.0F, 9.0F), FALSE);
    CHECK_FLOAT(motion.interest, 9.0F);
    fishing_flags = FISHING_TWITCH;
    CHECK_INT(watch(-20.0F, 0.0F, 9.0F), FALSE);
    fishing_flags = FISHING_CAMERA | FISHING_TWITCH;
    big_lure = NULL;
    CHECK_INT(watch(-20.0F, 0.0F, 9.0F), FALSE);
}

TEST(a_fishs_sight_goes_by_its_size)
{
    setup();
    fishing_flags = FISHING_CAMERA | FISHING_TWITCH;
    CHECK_INT(watch(-99.0F, 0.0F, 1.0F), TRUE);
    CHECK_INT(watch(-100.0F, 0.0F, 1.0F), FALSE);
    CHECK_INT(watch(-59.0F, 1.0F, 1.0F), TRUE);
    CHECK_INT(watch(-60.0F, 1.0F, 1.0F), FALSE);
    CHECK_INT(watch(-29.0F, 2.0F, 1.0F), TRUE);
    CHECK_INT(watch(-30.0F, 2.0F, 1.0F), FALSE);
}

TEST(a_fish_bites_within_1_of_the_lure)
{
    setup();
    lure_work.pos.y = 1.0F;
    CHECK_INT(fish_try_bite(&fish), FALSE);
    CHECK_FLOAT(motion.surface, 0.0F);
    lure_work.pos.y = 0.99F;
    CHECK_INT(fish_try_bite(&fish), TRUE);
    CHECK_FLOAT(motion.surface, 77.0F);
    big_lure = NULL;
    CHECK_INT(fish_try_bite(&fish), FALSE);
}

TEST(the_nearest_fish_holds_the_lure)
{
    setup();
    lure_work.pos.x = 100.0F;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    CHECK_PTR(big_catch, NULL);
    lure_work.pos.x = 99.0F;
    CHECK_INT(fish_claim_lure(&fish), TRUE);
    CHECK_PTR(big_catch, &fish);
    CHECK_INT(fish_claim_lure(&fish), TRUE);
    /* the holder lets it go out of reach, unless a fish is on */
    lure_work.pos.x = 101.0F;
    fishing_flags = FISHING_CAMERA | FISHING_LANDED;
    CHECK_INT(fish_claim_lure(&fish), TRUE);
    fishing_flags = FISHING_CAMERA;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    CHECK_PTR(big_catch, NULL);
    /* a nearer one takes it */
    lure_work.pos.x = 50.0F;
    big_catch = &other_fish;
    other_work.pos.x = 1.0F;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    CHECK_PTR(big_catch, &other_fish);
    other_work.pos.x = -1.0F;
    fishing_flags = FISHING_CAMERA | FISHING_LOST;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    fishing_flags = FISHING_HOOKED;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    CHECK_PTR(big_catch, &other_fish);
    fishing_flags = FISHING_CAMERA;
    CHECK_INT(fish_claim_lure(&fish), TRUE);
    CHECK_PTR(big_catch, &fish);
    fishing_flags = 0;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    CHECK_PTR(big_catch, NULL);
    big_catch = &fish;
    big_lure = NULL;
    CHECK_INT(fish_claim_lure(&fish), FALSE);
    CHECK_PTR(big_catch, &fish);
}

/* the frog, at 0 with the lure 20 ahead of it and Big far off */
static void frog(int mode)
{
    setup();
    work.mode = mode;
    lure_work.pos.x = -20.0F;
    player.pos.z = 200.0F;
}

TEST(a_new_frog_is_set_up)
{
    frog(FROG_INIT);
    FISH_VARS(&work)->action = NULL;
    FISH_VARS(&work)->frame = 5.0F;
    FISH_VARS(&work)->kind = 9;
    work.pos.y = 4.0F;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK(fish.draw == frog_draw);
    CHECK(fish.destructor == frog_destroy);
    CHECK_PTR(FISH_VARS(&work)->action, &frog_swim_action);
    CHECK_FLOAT(FISH_VARS(&work)->frame, 0.0F);
    CHECK_FLOAT(motion.weight, 500.0F);
    CHECK_FLOAT(work.scl.y, 2.0F);
    CHECK_INT(FISH_VARS(&work)->kind, FISH_FROG);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn_at.x, 2.0F);
    CHECK_FLOAT(drawn_at.y, 4.0F);
    CHECK_INT(stub_calls("model_weld"), 1);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_wandering_frog_swims_and_then_gives_chase)
{
    frog(FROG_WANDER);
    FISH_VARS(&work)->frame = 58.0F;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK_PTR(big_catch, &fish);
    CHECK_INT(work.ang.y, NJM_DEG_ANG(1));
    CHECK_NEAR(work.pos.x, -0.1F, 0.001F);
    CHECK_FLOAT(FISH_VARS(&work)->frame, 59.0F);
    CHECK_INT(registered, 1);
    frog_step(&fish);
    CHECK_FLOAT(FISH_VARS(&work)->frame, 0.0F);
    fishing_flags |= FISHING_TWITCH;
    motion.interest = 1.0F;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_CHASE);
    CHECK_FLOAT(motion.surface, 77.0F);
    CHECK_INT(registered, 2);
    CHECK_INT(draws, 3);
}

TEST(a_frog_ends_far_from_the_lure_or_when_another_is_hooked)
{
    frog(FROG_WANDER);
    lure_work.pos.x = 401.0F;
    frog_step(&fish);
    CHECK_INT(kills, 1);
    work.mode = FROG_CARRIED;
    frog_step(&fish);
    CHECK_INT(kills, 1);
    frog(FROG_WANDER);
    fishing_flags |= FISHING_HOOKED;
    big_catch = &other_fish;
    frog_step(&fish);
    CHECK_INT(kills, 2);
    big_catch = &fish;
    frog_step(&fish);
    CHECK_INT(kills, 2);
    draws = 0;
    big_lure = NULL;
    frog_step(&fish);
    CHECK_INT(draws, 0);
}

TEST(the_shelters_frog_waits_till_it_is_ready)
{
    frog(FROG_WANDER);
    stage_act = STAGE_ACT(STAGE_SHELTER, 1);
    frog_step(&fish);
    CHECK_INT(draws, 0);
    fishing_shelter_ready = TRUE;
    frog_step(&fish);
    CHECK_INT(draws, 1);
}

TEST(a_chasing_frog_swims_at_the_lure_under_the_surface)
{
    frog(FROG_CHASE);
    motion.surface = 50.0F;
    big_catch = &fish;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_CHASE);
    CHECK_NEAR(work.pos.x, -0.1F, 0.0001F);
    CHECK_NEAR(swept.x, -0.2F, 0.0001F);
    CHECK_INT(registered, 1);
    work.pos.x = 0.0F;
    work.pos.y = 0.0F;
    lure_work.pos.x = 0.0F;
    lure_work.pos.y = 20.0F;
    motion.speed.x = 0.0F;
    motion.surface = 0.15F;
    frog_chase(&fish);
    CHECK_NEAR(work.pos.y, 0.05F, 0.0001F);
    motion.speed.y = 0.08F;
    motion.surface = 50.0F;
    frog_chase(&fish);
    CHECK_NEAR(work.pos.y, 0.126F, 0.0001F);
    FISH_VARS(&work)->frame = 30.0F;
    frog_chase(&fish);
    CHECK_NEAR(work.pos.y, 0.326F, 0.0001F);
    hit = TRUE;
    CHECK_INT(frog_chase(&fish), TRUE);
    CHECK_NEAR(work.pos.y, 0.326F, 0.0001F);
    CHECK_FLOAT(motion.speed.y, 0.0F);
}

TEST(a_chasing_frog_turns_before_it_swims)
{
    frog(FROG_CHASE);
    motion.surface = 50.0F;
    work.ang.y = NJM_DEG_ANG(23);
    CHECK_INT(frog_chase(&fish), TRUE);
    CHECK_FLOAT(work.pos.x, 0.0F);
    work.ang.y = NJM_DEG_ANG(337);
    CHECK_INT(frog_chase(&fish), TRUE);
    CHECK_FLOAT(work.pos.x, 0.0F);
    work.ang.y = 0;
    motion.aim.y = NJM_DEG_ANG(338);
    CHECK_INT(frog_chase(&fish), TRUE);
    CHECK_NEAR(work.pos.x, -0.1F, 0.0001F);
}

TEST(a_chase_ends_and_the_frog_wanders_again)
{
    frog(FROG_CHASE);
    CHECK_INT(frog_chase(&fish), TRUE);
    fishing_flags |= FISHING_BOTTOM;
    CHECK_INT(frog_chase(&fish), FALSE);
    fishing_flags = 0;
    CHECK_INT(frog_chase(&fish), FALSE);
    fishing_flags = FISHING_CAMERA;
    player.pos.z = 49.0F;
    CHECK_INT(frog_chase(&fish), FALSE);
    big_catch = &fish;
    fishing_flags |= FISHING_KICK;
    motion.interest = 3.0F;
    FISH_VARS(&work)->action = &frog_kick_action;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK_FLOAT(motion.interest, 2.0F);
    CHECK_PTR(big_catch, NULL);
    CHECK_INT(fishing_flags, FISHING_CAMERA);
    CHECK_PTR(FISH_VARS(&work)->action, &frog_swim_action);
    /* or once it can't hold the lure */
    work.mode = FROG_CHASE;
    motion.interest = 1.0F;
    lure_work.pos.x = 120.0F;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK_FLOAT(motion.interest, 1.0F);
    big_lure = NULL;
    CHECK_INT(frog_chase(&fish), FALSE);
}

TEST(a_frog_at_the_lure_bites)
{
    frog(FROG_CHASE);
    lure_work.pos.x = 0.5F;
    lure_work.ang.y = 0x1000;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_BITE);
    CHECK_INT(fishing_flags, FISHING_CAMERA | FISHING_HOOKED);
    CHECK_INT(shakes, 31002);
    CHECK_INT(motion.aim.y, 0x3000);
    CHECK_INT(work.timer, 45);
    CHECK_PTR(FISH_VARS(&work)->action, &frog_kick_action);
}

static void biting(int mode)
{
    frog(mode);
    fishing_flags = FISHING_CAMERA | FISHING_HOOKED;
    big_catch = &fish;
    work.timer = 45;
    FISH_VARS(&work)->turn_steps = 100;
    FISH_VARS(&work)->action = &frog_kick_action;
}

TEST(a_biting_frog_is_lost_unless_big_pulls_in_time)
{
    int i;

    biting(FROG_BITE);
    for (i = 0; i < 45; i++) {
        frog_step(&fish);
        CHECK_INT(work.mode, FROG_BITE);
    }
    CHECK_FLOAT(work.pos.x, 8.0F);
    CHECK_INT(registered, 45);
    fishing_flags |= FISHING_PULL | FISHING_KICK;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK_INT(fishing_flags, FISHING_CAMERA | FISHING_PULL);
    CHECK_INT(fights, 0);
    biting(FROG_BITE);
    fishing_flags |= FISHING_PULL;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_HOOKED);
    CHECK_INT(sound, SE_FROG_HOOKED);
    CHECK_INT(fights, 1);
    CHECK_INT(shakes, 31002);
}

TEST(a_biting_frog_may_lose_the_lure)
{
    biting(FROG_BITE);
    fishing_flags |= FISHING_LOST;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK_INT(fishing_flags, FISHING_CAMERA | FISHING_LOST);
    biting(FROG_BITE);
    big_catch = &other_fish;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    CHECK_INT(fishing_flags, FISHING_CAMERA);
    biting(FROG_BITE);
    fishing_flags |= FISHING_LANDED;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_CARRIED);
}

TEST(a_hooked_frog_pulls_until_landed_or_lost)
{
    biting(FROG_HOOKED);
    work.timer = 1;
    fishing_flags |= FISHING_KICK;
    FISH_VARS(&work)->frame = 10.0F;
    motion.aim.y = 0x100;
    frog_step(&fish);
    CHECK_INT(work.ang.y, 0x100);
#ifdef SA_US
    CHECK_FLOAT(FISH_VARS(&work)->frame, 14.0F);
#else
    CHECK_FLOAT(FISH_VARS(&work)->frame, 11.0F);
#endif
    CHECK_NEAR(motion.speed.x, -0.1F, 0.001F);
    CHECK_INT(fishing_flags & FISHING_KICK, FISHING_KICK);
    frog_step(&fish);
    CHECK_INT(fishing_flags & FISHING_KICK, 0);
    CHECK_PTR(FISH_VARS(&work)->action, &frog_swim_action);
    hit = TRUE;
    frog_step(&fish);
    CHECK_FLOAT(motion.speed.x, 0.0F);
    CHECK_INT(work.mode, FROG_HOOKED);
    fishing_flags |= FISHING_SNAPPED;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_WANDER);
    biting(FROG_HOOKED);
    fishing_flags |= FISHING_LANDED | FISHING_LOST;
    work.ang.x = work.ang.y = 5;
    frog_step(&fish);
    CHECK_INT(work.mode, FROG_CARRIED);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(work.ang.z, 0x4000);
    CHECK_INT(fishing_flags & FISHING_GOAL, FISHING_GOAL);
}

TEST(a_frog_turns_about_every_120_steps_and_may_kick)
{
    biting(FROG_HOOKED);
    FISH_VARS(&work)->turn_steps = 1;
    FISH_VARS(&work)->action = &frog_swim_action;
    motion.aim.y = 0x1000;
    random_value = (int)(0.15F * (RAND_MAX + 1)) + 1;
    frog_kick(&fish);
    CHECK_INT(motion.aim.y, 0x9000);
    CHECK_INT(FISH_VARS(&work)->turn_steps, 120);
    CHECK_INT(fishing_flags & FISHING_KICK, 0);
    CHECK_INT(work.ang.y, 0xff00);
    FISH_VARS(&work)->turn_steps = 1;
    random_value -= 2;
    frog_kick(&fish);
    CHECK_INT(motion.aim.y, 0x1000);
    CHECK_INT(work.timer, 120);
    CHECK_INT(sound, SE_FROG_KICK);
    CHECK_INT(shakes, 51504);
    CHECK_INT(fishing_flags & FISHING_KICK, FISHING_KICK);
    CHECK_PTR(FISH_VARS(&work)->action, &frog_kick_action);
    CHECK_INT(work.ang.y, 0);
    big_lure = NULL;
    work.pos.x = 1.0F;
    frog_pull(&fish);
    CHECK_FLOAT(work.pos.x, 1.0F);
}

TEST(a_landed_frog_rides_in_bigs_hand)
{
    frog(FROG_CARRIED);
    record.weld_point0.x = 1.0F;
    record.weld_point0.y = 2.0F;
    record.weld_point0.z = 3.0F;
    record.consts.center_y = 4.0F;
    player.pos.x = 100.0F;
    player.ang.y = 0x8000;
    frog_step(&fish);
    CHECK_NEAR(work.pos.x, 101.0F, 0.001F);
    CHECK_NEAR(work.pos.y, 6.0F, 0.001F);
    CHECK_NEAR(work.pos.z, 205.0F, 0.001F);
    CHECK_INT(work.ang.y, -0x4000);
    CHECK_INT(work.ang.z, 0);
    CHECK_INT(kills, 0);
    player.ang.y = 0;
    free_of_fishing = TRUE;
    frog_step(&fish);
    CHECK_NEAR(work.pos.x, 99.0F, 0.001F);
    CHECK_NEAR(work.pos.z, 195.0F, 0.001F);
    CHECK_INT(kills, 1);
}

static struct world_object objects[3];
static NJS_OBJECT models[3];
static struct polygon_ball seen;
static int looks, hit_at;

int polygon_collect_near(struct polygon_ball *ball)
{
    seen = *ball;
    return 0;
}

Bool polygon_sweep(struct polygon_ball *ball, NJS_OBJECT *object, Uint32 flags)
{
    CHECK_PTR(object, &models[looks]);
    CHECK_INT(flags, looks + 5);
    return looks++ == hit_at;
}

TEST(a_ball_sweeps_through_the_worlds_objects)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};
    struct angles ang = {0, 0, 0x4000};
    int i;

    setup();
    memcpy(world_objects, objects, sizeof objects);
    for (i = 0; i < 3; i++) {
        world_objects[i].object = &models[i];
        world_objects[i].flags = i + 5;
    }
    world_count = 3;
    hit_at = 9;
    CHECK_INT(fish_sweep(&pos, &speed, NULL, 2.0F), FALSE);
    CHECK_INT(looks, 3);
    CHECK_FLOAT(seen.radius, 2.0F);
    CHECK_FLOAT(seen.pos.z, 3.0F);
    CHECK_FLOAT(seen.speed.x, 4.0F);
    CHECK_FLOAT(seen.normal.y, 1.0F);
    CHECK_FLOAT(speed.y, 5.0F);
    looks = 0;
    hit_at = 1;
    CHECK_INT(fish_sweep(&pos, &speed, &ang, 2.0F), TRUE);
    CHECK_INT(looks, 2);
    CHECK_NEAR(seen.normal.x, -1.0F, 0.001F);
    CHECK_FLOAT(speed.x, 0.0F);
    CHECK_FLOAT(speed.y, 0.0F);
    CHECK_FLOAT(speed.z, 0.0F);
    CHECK_FLOAT(pos.x, 1.0F);
    world_count = 0;
    looks = 0;
    CHECK_INT(fish_sweep(&pos, &speed, &ang, 2.0F), FALSE);
}
