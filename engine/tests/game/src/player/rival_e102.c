/* src/player/rival_e102.c: the rival E-102 */
#include "player/rival_e102.c"

#include "rivals.h"

static struct e102 own;
static Bool aiming;
static int skates;

Bool e102_is_aiming(struct task *of)
{
    CHECK_PTR(of, &players[1]);
    return aiming;
}

void e102_skate_start(struct task *of)
{
    CHECK_PTR(of, &players[1]);
    skates++;
}

static void setup(void)
{
    set_battle(BATTLE_E102_SONIC);
    PLAYER_VARS(&player_works[0])->character = CHARACTER_SONIC;
    player_records_of[1].own.e102.record[0] = &own;
    e102_time_runs = TRUE;
    battle.unk_0c = 6;
    begun(rival_e102_start(&battle));
}

TEST(a_battle_starts_with_the_countdown_stopped)
{
    setup();
    CHECK_INT(e102_time_runs, FALSE);
    CHECK_PTR(rival->rival_task, &players[1]);
    CHECK_PTR(rival->rival_work, &player_works[1]);
    CHECK_PTR(rival->rival_record, &player_records_of[1]);
    CHECK_PTR(rival->player_task, &players[0]);
    CHECK_PTR(rival->player_motion, &player_motions[0]);
    CHECK_PTR(rival->player_record, &player_records_of[0]);
    CHECK_INT(rival->kind, BATTLE_E102_SONIC);
    CHECK_INT(rival->unk_10, 6);
    CHECK(rival->finish == finish);
    CHECK(tasks[0].draw == rival_draw);
    CHECK(tasks[0].destructor == rival_end);
    CHECK_INT(outcome, BATTLE_RUNNING);
    CHECK_INT(cameras, 1);
    CHECK_INT(stub_calls("rival_place"), 1);
    room = 0;
    e102_time_runs = TRUE;
    CHECK_PTR(rival_e102_start(&battle), NULL);
    CHECK_INT(e102_time_runs, FALSE);
}

TEST(it_starts_its_music_and_readies)
{
    setup();
    step();
    CHECK_INT(player_works[1].id, RIVAL_ID);
    CHECK_INT(resets, 1);
    CHECK_INT(rival->mode, RIVAL_MUSIC);
    pad(0, 0, 0.0F, 0);
    CHECK_INT(player_records_of[1].upgrades, PLAYER_E102_BOOSTER);
    CHECK_INT(collisions[1].flags, COLLISION_TARGET);
    step();
    CHECK_INT(music, MUSIC_BOSSEVNT);
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    step();
    CHECK_INT(mode_set, PLAYER_MODE_READY);
    CHECK_INT(rival->mode, RIVAL_FACE);
    CHECK_INT(kept, 4);
    CHECK_INT(stub_calls("rival_draw"), 4);
    CHECK_INT(stub_calls("task_step_children"), 4);
}

TEST(an_event_or_a_missing_record_holds_it)
{
    setup();
    in_event = TRUE;
    e102_time_runs = TRUE;
    step();
    CHECK_INT(e102_time_runs, FALSE);
    CHECK_INT(rival->mode, RIVAL_START);
    in_event = FALSE;
    player_motions[1].record = NULL;
    step();
    player_motions[1].record = &player_records_of[1];
    player_motions[0].record = NULL;
    step();
    CHECK_INT(rival->mode, RIVAL_START);
    player_motions[0].record = &player_records_of[0];
    PLAYER_VARS(&player_works[0])->character = CHARACTER_TAILS;
    step();
    CHECK_INT(rival->mode, RIVAL_MUSIC);
    CHECK_INT(collisions[1].flags, 0);
}

TEST(it_faces_him_60_steps_and_then_attacks_by_its_hits)
{
    static const int attacks[] = {RIVAL_AIM_AT, RIVAL_LEAP, RIVAL_SKATE};
    int hits, i;

    setup();
    player_works[0].pos.x = 0.0F;
    player_works[0].pos.z = 90.0F;
    for (hits = 0; hits < 3; hits++) {
        rival->mode = RIVAL_FACE;
        rival->hits = hits;
        for (i = 0; i < 60; i++) {
            step();
            CHECK_INT(rival->mode, RIVAL_FACE);
            CHECK_INT(rival->flags, 0);
            pad(0, 0, RIVAL_NUDGE, 0x4000);
        }
        /* only from the ground */
        player_works[1].flags = 0;
        step();
        CHECK_INT(rival->mode, RIVAL_FACE);
        player_works[1].flags = PLAYER_ON_TASK;
        player_records_of[1].speed.x = 0.1F;
        step();
        pad(0, 0, 0.0F, 0);
        CHECK_INT(rival->mode, attacks[hits]);
        CHECK_INT(rival->flags, RIVAL_ATTACKING);
        CHECK_INT(rival->timer, 0);
        player_records_of[1].speed.x = 0.0F;
    }
}

Bool rival_player_fights(struct task *of)
{
    CHECK_PTR(of, &tasks[0]);
    return player_works[0].submode != PLAYER_MODE_DOWN;
}

TEST(a_battle_is_lost_or_won)
{
    setup();
    rival->hits = 3;
    in(RIVAL_FACE);
    CHECK_INT(rival->mode, RIVAL_BEATEN);
    CHECK_INT(outcome, BATTLE_RUNNING);
    step();
    CHECK_INT(outcome, BATTLE_WON);
    CHECK_INT(kills, 1);
    CHECK_PTR(killed[0], &tasks[0]);
    player_works[0].submode = PLAYER_MODE_DOWN;
    in(RIVAL_FACE);
    CHECK_INT(outcome, BATTLE_LOST);
    CHECK_INT(kills, 1);
    in(RIVAL_IDLE);
    CHECK_INT(kills, 0);
    CHECK_INT(rival->mode, RIVAL_IDLE);
}

static int caught;

int rival_catch_falls(struct rival *of)
{
    CHECK_PTR(of, rival);
    return caught;
}

TEST(a_fall_that_counts_would_beat_it)
{
    setup();
    rival->start.y = 40.0F;
    caught = RIVAL_PLAYER_FELL;
    in(RIVAL_IDLE);
    CHECK_INT(kills, 0);
    caught = RIVAL_FELL;
    in(RIVAL_IDLE);
    CHECK_INT(outcome, BATTLE_WON);
    CHECK_FLOAT(player_works[1].pos.y, 40.0F);
}

TEST(a_hit_makes_it_recoil_away)
{
    setup();
    player_works[1].flags = PLAYER_HURT;
    rival->flags = RIVAL_ATTACKING;
    in(RIVAL_IDLE);
    CHECK_INT(rival->hits, 1);
    CHECK_INT(rival->mode, RIVAL_RECOIL);
    CHECK_INT(rival->flags, 0);
    player_works[1].flags = PLAYER_HURT | PLAYER_RECOILING;
    step();
    CHECK_INT(rival->hits, 1);
    CHECK_INT(rival->mode, RIVAL_RECOIL);
    pad(0, 0, 1.0F, 0x8000);
    player_works[1].flags = 0;
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    CHECK_INT(voice, 0);
    rival->hits = 2;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, VOICE_LAST);
    rival->hits = 3;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, 0);
    pad(0, 0, 0.0F, 0);
}

TEST(it_runs_to_within_100_and_aims)
{
    setup();
    player_records_of[1].speed.x = 3.0F;
    far(100.0F);
    in(RIVAL_AIM_AT);
    CHECK_INT(rival->mode, RIVAL_AIM_AT);
    CHECK_FLOAT(player_records_of[1].speed.x, 1.0F);
    pad(0, 0, 1.0F, 0);
    player_records_of[1].speed.x = 0.5F;
    player_motions[1].speed.z = 1.0F;
    far(99.0F);
    step();
    CHECK_FLOAT(player_records_of[1].speed.x, 0.5F);
    CHECK_INT(rival->mode, RIVAL_AIM);
    CHECK_INT(rival->flags, RIVAL_ATTACKING);
    /* against its own motion */
    pad(0, ACTION, 1.0F, 0xc000);
    CHECK_INT(made, 1);
}

TEST(an_aim_goes_out_ahead_of_him_every_16_steps)
{
    int i;

    setup();
    player_motions[0].speed.z = 3.0F;
    player_records_of[0].speed.x = 2.0F;
    rival->mode = RIVAL_AIM;
    rival->flags = RIVAL_ATTACKING;
    for (i = 1; i <= 60; i++) {
        step();
        CHECK_INT(rival->mode, RIVAL_AIM);
        CHECK_INT(made, 1 + (i / 16));
        pad(ACTION, 0, 0.1F, 0);
    }
    CHECK(tasks[1].step == rival_e102_aim_step);
    CHECK_PTR(tasks[1].parent, &tasks[0]);
    CHECK_FLOAT(works[1].pos.x, 200.0F);
    CHECK_FLOAT(works[1].pos.y, 5.0F);
    CHECK_FLOAT(works[1].pos.z, 40.0F);
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    CHECK_INT(rival->flags, 0);
    CHECK_INT(rival->timer, 0);
}

TEST(it_leaps_and_aims_as_it_falls)
{
    setup();
    in(RIVAL_LEAP);
    pad(0, JUMP, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_RISE);
    player_works[1].flags = 0;
    player_motions[1].speed.y = 1.0F;
    step();
    pad(JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_RISE);
    player_motions[1].speed.y = -0.1F;
    step();
    pad(JUMP, ACTION, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_AIM_AIR);
    CHECK_INT(rival->flags, RIVAL_ATTACKING);
    CHECK_INT(made, 2);
    step();
    pad(JUMP | ACTION, 0, 1.0F, 0);
    own.lockon_count = 1;
    step();
    pad(JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_AIM_AGAIN);
    CHECK_INT(rival->flags, 0);
    own.lockon_count = 0;
    step();
    pad(JUMP, ACTION, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_AIM_AIR);
    CHECK_INT(rival->flags, RIVAL_ATTACKING);
    CHECK_INT(made, 3);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    pad(JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_READY);
    CHECK_INT(rival->flags, 0);
    player_motions[1].speed.y = 0.0F;
    in(RIVAL_RISE);
    CHECK_INT(rival->mode, RIVAL_READY);
}

TEST(it_skates_at_him_and_aims)
{
    int i;

    setup();
    in(RIVAL_SKATE);
    CHECK_INT(skates, 1);
    pad(0, 0, 0.1F, 0);
    CHECK_INT(rival->mode, RIVAL_SKATE_AT);
    far(90.0F);
    player_works[0].pos.y = 50.0F;
    step();
    CHECK_INT(rival->mode, RIVAL_SKATE_AT);
    pad(0, 0, 1.0F, 0);
    player_works[0].pos.y = 40.0F;
    step();
    CHECK_INT(rival->mode, RIVAL_SKATE_AIM);
    pad(0, ACTION, 1.0F, 0);
    CHECK_INT(made, 2);
    player_records_of[1].speed.x = 3.0F;
    for (i = 0; i < 300; i++) {
        step();
        CHECK_INT(rival->mode, RIVAL_SKATE_AIM);
        pad(ACTION, 0, 1.0F, 0);
    }
    CHECK_FLOAT(player_records_of[1].speed.x, 2.0F);
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    pad(0, 0, 1.0F, 0);
    CHECK_INT(rival->flags, 0);
    own.lockon_count = 1;
    in(RIVAL_SKATE_AIM);
    CHECK_INT(rival->mode, RIVAL_READY);
}

TEST(a_volley_is_four_aims)
{
    int i;

    setup();
    player_records_of[1].speed.x = 3.0F;
    in(RIVAL_VOLLEY_AT);
    CHECK_INT(rival->mode, RIVAL_VOLLEY_AT);
    CHECK_FLOAT(player_records_of[1].speed.x, 1.0F);
    far(50.0F);
    for (i = 0; i < 4; i++) {
        CHECK_INT(rival->mode, RIVAL_VOLLEY_AT);
        own.lockon_count = 0;
        step();
        CHECK_INT(rival->mode, RIVAL_VOLLEY);
        CHECK_INT(pad_records[1].press, ACTION);
        CHECK_INT(made, 2 + i);
        step();
        pad(ACTION, 0, 0.1F, 0);
        CHECK_INT(rival->flags, RIVAL_ATTACKING);
        own.lockon_count = 1;
        step();
        pad(0, 0, 0.1F, 0);
        CHECK_INT(rival->flags, 0);
    }
    CHECK_INT(rival->mode, RIVAL_READY);
    own.lockon_count = 0;
    rival->mode = RIVAL_VOLLEY;
    rival->timer = 299;
    step();
    CHECK_INT(rival->mode, RIVAL_VOLLEY);
    step();
    CHECK_INT(rival->mode, RIVAL_VOLLEY_AT);
}

TEST(it_hovers_and_descends)
{
    setup();
    in(RIVAL_HOVER_AT);
    CHECK_INT(rival->mode, RIVAL_HOVER_AT);
    far(99.0F);
    step();
    pad(0, ACTION | JUMP, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_HOVER);
    player_works[1].flags = 0;
    aiming = TRUE;
    rival->timer = 60;
    step();
    pad(ACTION | JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_HOVER);
    aiming = FALSE;
    step();
    CHECK_INT(rival->mode, RIVAL_DESCEND);
    pad(JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->flags, 0);
    in(RIVAL_HOVER);
    CHECK_INT(rival->mode, RIVAL_HOVER);
    own.lockon_count = 3;
    step();
    CHECK_INT(rival->mode, RIVAL_DESCEND);
    step();
    CHECK_INT(rival->mode, RIVAL_DESCEND);
    pad(JUMP, 0, 0.0F, 0);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    in(RIVAL_HOVER);
    CHECK_INT(rival->mode, RIVAL_READY);
    pad(JUMP, 0, 1.0F, 0);
    own.lockon_count = 0;
    aiming = TRUE;
    player_works[1].flags = 0;
    rival->mode = RIVAL_HOVER;
    rival->timer = 600;
    step();
    CHECK_INT(rival->mode, RIVAL_DESCEND);
}

/* an aim at 0, 5, 0 with player 0 there, on its second step */
static struct task *aim_at(enum aim_place place)
{
    struct task *aim;

    setup();
    far(0.0F);
    rival->flags = RIVAL_ATTACKING;
    aim = rival_e102_aim(&tasks[0], place, NULL);
    CHECK_PTR(aim, &tasks[1]);
    aim->step(aim);
    CHECK_INT(works[1].mode, AIM_WAIT);
    CHECK_INT(stub_calls("collision_register"), 1);
    return aim;
}

TEST(an_aim_waits_while_the_rival_attacks)
{
    struct task *aim = aim_at(AIM_AHEAD);

    CHECK_FLOAT(works[1].pos.y, 5.0F);
    CHECK(aim->destructor == rival_e102_aim_destroy);
    own_collisions[1].flags = COLLISION_TARGET;
    aim->step(aim);
    CHECK_INT(own_collisions[1].flags, 0);
    CHECK_INT(kills, 0);
    rival->flags = 0;
    aim->step(aim);
    CHECK_INT(kills, 1);
    CHECK_INT(stub_calls("collision_register"), 2);
}

TEST(a_locked_aim_lasts_as_its_lockon_does)
{
    struct task *aim = aim_at(AIM_AHEAD);

    rival->flags = 0;
    records[1].lockon = &lockon;
    aim->step(aim);
    CHECK_INT(works[1].mode, AIM_LOCKED);
    aim->step(aim);
    CHECK_INT(kills, 0);
    records[1].lockon = NULL;
    aim->step(aim);
    CHECK_INT(kills, 1);
}

static struct task *locked(void)
{
    struct task *aim = aim_at(AIM_AHEAD);

    records[1].lockon = &lockon;
    aim->step(aim);
    return aim;
}

TEST(the_aims_own_shot_hurts_him_near_it)
{
    struct task *aim = locked();

    hit_by(aim, NULL);
    aim->step(aim);
    hit_by(aim, &shot);
    aim->step(aim);
    hit_by(aim, &lockon);
    shot_collision.kind = COLLISION_PLAYER;
    aim->step(aim);
    CHECK_INT(kills, 0);
    hit_by(aim, &lockon);
    aim->step(aim);
    CHECK_INT(kills, 1);
    CHECK_INT(player_works[0].flags, PLAYER_ON_LAND | PLAYER_HURT);
    CHECK_PTR(let_go, aim);
    CHECK_INT(bounces, 0);
}

TEST(a_shot_10_away_misses_him)
{
    struct task *aim = locked();

    player_works[0].pos.y = 5.0F;
    player_works[0].pos.x = 10.0F;
    hit_by(aim, &lockon);
    aim->step(aim);
    CHECK_INT(player_works[0].flags, PLAYER_ON_LAND);
    CHECK_PTR(let_go, aim);
    CHECK_INT(kills, 1);
}

TEST(his_guard_sends_the_shot_back)
{
    struct task *aim = locked();

    player_works[0].pos.y = 5.0F;
    player_works[0].pos.x = 9.9F;
    player_works[0].flags = PLAYER_GUARD;
    player_works[1].pos.x = 9.9F;
    player_works[1].pos.y = 5.0F;
    player_works[1].pos.z = 50.0F;
    hit_by(aim, &lockon);
    aim->step(aim);
    CHECK_INT(bounces, 1);
    CHECK_NEAR(bounce.z, 5.0F, 0.001F);
    CHECK_NEAR(bounce.x, 0.0F, 0.001F);
    CHECK_PTR(let_go_hit, aim);
    CHECK_PTR(let_go, NULL);
    CHECK_INT(player_works[0].flags, PLAYER_GUARD);
    CHECK_INT(kills, 1);
}

TEST(an_aim_on_him_follows_him)
{
    struct task *aim = aim_at(AIM_ON);

    player_works[0].pos.z = 7.0F;
    player_records_of[0].consts.height = 10.0F;
    /* the rival's record of him is as its last step left it */
    aim->step(aim);
    CHECK_FLOAT(works[1].pos.z, 7.0F);
    CHECK_FLOAT(works[1].pos.y, 5.0F);
    rival->player_record = NULL;
    aim->step(aim);
    CHECK_FLOAT(works[1].pos.y, 0.0F);
    room = made;
    CHECK_PTR(rival_e102_aim(&tasks[0], AIM_ON, NULL), NULL);
}
