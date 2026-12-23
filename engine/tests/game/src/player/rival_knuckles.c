/* src/player/rival_knuckles.c: the rival Knuckles */
#include "enemy/enemy.h"
#include "player/lockon.h"
#include "player/e102_shot.h"

#include "player/rival_knuckles.c"

#include "rivals.h"

static int caught, pushes;

int rival_catch_falls(struct rival *of)
{
    return caught;
}

Bool rival_player_fights(struct task *of)
{
    return player_works[0].submode != PLAYER_MODE_DOWN;
}

void rival_push_apart(Uint8 player, Uint8 other, Float speed)
{
    CHECK_INT(player, 0);
    CHECK_INT(other, 1);
    CHECK_FLOAT(speed, 1.0F);
    pushes++;
}

static void setup(void)
{
    set_battle(BATTLE_KNUCKLES_SONIC);
    PLAYER_VARS(&player_works[0])->character = CHARACTER_SONIC;
    begun(rival_knuckles_start(&battle));
}

TEST(a_battle_starts_and_waits_120_steps)
{
    int i;

    setup();
    CHECK_PTR(rival->rival_motion, &player_motions[1]);
    CHECK_PTR(rival->player_work, &player_works[0]);
    CHECK(tasks[0].draw == rival_draw);
    CHECK(tasks[0].destructor == rival_end);
    CHECK_INT(outcome, BATTLE_RUNNING);
    CHECK_INT(cameras, 1);
    step();
    CHECK_INT(player_works[1].id, RIVAL_ID);
    CHECK_INT(resets, 1);
    CHECK_INT(collisions[1].flags, COLLISION_TARGET);
    step();
    CHECK_INT(music, MUSIC_BOSSEVNT);
    for (i = 0; i < 120; i++) {
        step();
        CHECK_INT(rival->mode, RIVAL_WAIT);
        pad(0, 0, 0.0F, 0);
    }
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    step();
    CHECK_INT(mode_set, PLAYER_MODE_READY);
    CHECK_INT(rival->mode, RIVAL_FACE);
    room = 0;
    CHECK_PTR(rival_knuckles_start(&battle), NULL);
}

TEST(an_event_or_a_missing_record_holds_it)
{
    setup();
    in_event = TRUE;
    step();
    in_event = FALSE;
    player_motions[1].record = NULL;
    step();
    player_motions[1].record = &player_records_of[1];
    player_motions[0].record = NULL;
    step();
    CHECK_INT(rival->mode, RIVAL_START);
    CHECK_INT(kept, 2);
    player_motions[0].record = &player_records_of[0];
    PLAYER_VARS(&player_works[0])->character = CHARACTER_TAILS;
    step();
    CHECK_INT(rival->mode, RIVAL_MUSIC);
    CHECK_INT(collisions[1].flags, 0);
}

static int face(int hits)
{
    rival->mode = RIVAL_FACE;
    rival->hits = hits;
    rival->timer = 60;
    step();
    return rival->mode;
}

TEST(its_attack_goes_by_its_hits_and_takes_turns_after_one)
{
    setup();
    CHECK_INT(face(0), RIVAL_PUNCH_AT);
    CHECK_INT(rival->flags, RIVAL_ATTACKING);
    pad(0, 0, RIVAL_NUDGE, 0);
    CHECK_INT(face(1), RIVAL_ROLL_AT);
    CHECK_INT(rival->flags, 0);
    CHECK_INT(face(1), RIVAL_PUNCH_AT);
    CHECK_INT(face(1), RIVAL_ROLL_AT);
    CHECK_INT(rival->turn, 3);
    CHECK_INT(face(2), RIVAL_TAKE_OFF);
    CHECK_INT(rival->flags, RIVAL_ATTACKING);
    player_works[1].flags = 0;
    CHECK_INT(face(2), RIVAL_FACE);
    player_works[1].flags = PLAYER_ON_LAND;
    player_records_of[1].speed.x = 1.0F;
    in(RIVAL_FACE);
    CHECK_INT(rival->mode, RIVAL_FACE);
    pad(0, 0, 0.0F, 0);
}

TEST(a_battle_is_lost_or_won)
{
    setup();
    CHECK_INT(face(3), RIVAL_BEATEN);
    step();
    CHECK_INT(outcome, BATTLE_WON);
    CHECK_INT(kills, 1);
    player_works[0].submode = PLAYER_MODE_DOWN;
    in(RIVAL_FACE);
    CHECK_INT(outcome, BATTLE_LOST);
    CHECK_INT(kills, 1);
    in(RIVAL_IDLE);
    CHECK_INT(rival->mode, RIVAL_IDLE);
    rival->start.x = 5.0F;
    caught = RIVAL_FELL;
    step();
    CHECK_INT(outcome, BATTLE_WON);
    CHECK_FLOAT(player_works[1].pos.x, 5.0F);
}

TEST(a_hit_makes_it_recoil_and_speak)
{
    setup();
    player_works[1].flags = PLAYER_HURT;
    in(RIVAL_IDLE);
    CHECK_INT(voice, VOICE_HIT);
    CHECK_INT(rival->hits, 1);
    CHECK_INT(rival->mode, RIVAL_RECOIL);
    player_works[1].flags = PLAYER_HURT | PLAYER_RECOILING;
    step();
    CHECK_INT(voice, 0);
    CHECK_INT(rival->hits, 1);
    pad(0, 0, 1.0F, 0x8000);
    player_works[1].flags = 0;
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    CHECK_INT(voice, 0);
    rival->hits = 2;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, VOICE_LAST_SONIC);
    rival->kind = BATTLE_KNUCKLES_TAILS;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, VOICE_LAST_TAILS);
#ifdef SA_US
    us_voice_language_8c754c00 = 1;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, VOICE_LAST_SONIC);
#endif
    rival->hits = 3;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, 0);
    pad(0, 0, 0.0F, 0);
}

TEST(a_clash_pushes_them_apart_and_hurts_neither)
{
    setup();
    clash = TRUE;
    player_works[0].flags = player_works[1].flags = PLAYER_HURT | 1;
    in(RIVAL_IDLE);
    CHECK_INT(rival->mode, RIVAL_WAIT);
    CHECK_INT(rival->hits, 0);
    CHECK_INT(player_works[0].flags, 1);
    CHECK_INT(player_works[1].flags, 1);
    CHECK_INT(pushes, 1);
    CHECK_INT(shakes, 1);
    CHECK_INT(voice, 0);
}

TEST(it_punches_three_times_and_slows)
{
    int i;

    setup();
    in(RIVAL_PUNCH_AT);
    pad(0, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_PUNCH_AT);
    far(49.0F);
    step();
    CHECK_INT(rival->mode, RIVAL_PUNCH);
    step();
    pad(0, ACTION, 1.0F, 0);
    CHECK_FLOAT(player_records_of[1].speed.x, 0.5F);
    for (i = 0; i < 9; i++) {
        step();
        pad(0, 0, 1.0F, 0);
    }
    step();
    pad(0, ACTION, 1.0F, 0);
    CHECK_INT(rival->phase, PUNCH_THIRD);
    for (i = 0; i < 9; i++) {
        step();
        pad(0, 0, 1.0F, 0);
    }
    step();
    pad(0, ACTION, 1.0F, 0);
    CHECK_INT(rival->phase, PUNCH_FINISH);
    activity = KNUCKLES_PUNCHING;
    player_records_of[1].speed.x = 2.5F;
    step();
    CHECK_FLOAT(player_records_of[1].speed.x, 1.9F);
    CHECK_INT(rival->phase, PUNCH_FINISH);
    activity = 0;
    player_motions[1].speed.z = 1.0F;
    step();
    CHECK_FLOAT(player_records_of[1].speed.x, 0.95F);
    pad(0, 0, 1.0F, 0x4000 + NJM_DEG_ANG(11.25));
    CHECK_INT(rival->phase, PUNCH_SLOW);
    step();
    pad(0, 0, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_PUNCH);
    player_records_of[1].speed.x = 0.02F;
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
    CHECK_INT(rival->phase, PUNCH_FIRST);
    player_records_of[1].speed.x = 1.0F;
    rival->phase = PUNCH_SLOW;
    rival->mode = RIVAL_PUNCH;
    rival->timer = 120;
    step();
    CHECK_INT(rival->mode, RIVAL_PUNCH);
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
}

TEST(it_rolls_at_him)
{
    int i;

    setup();
    in(RIVAL_ROLL_AT);
    pad(0, 0, 1.0F, 0);
    CHECK_FLOAT(player_records_of[1].speed.x, 0.0F);
    far(49.0F);
    step();
    pad(0, ACTION, 1.0F, 0);
    CHECK_FLOAT(player_records_of[1].speed.x, 2.01F);
    CHECK_INT(rival->mode, RIVAL_ROLL);
    player_works[1].flags = PLAYER_ATTACKING;
    player_motions[1].speed.x = -1.0F;
    for (i = 0; i < 120; i++) {
        step();
        pad(0, 0, i % 2, 0);
        CHECK_INT(rival->mode, RIVAL_ROLL);
    }
    step();
    pad(0, ACTION, 1.0F, 0x10000);
    CHECK_INT(rival->mode, RIVAL_READY);
    /* or till it uncurls */
    player_works[1].flags = PLAYER_BALL;
    in(RIVAL_ROLL);
    CHECK_INT(rival->mode, RIVAL_READY);
    CHECK_INT(pad_records[1].press, 0);
    player_records_of[1].speed.x = 3.0F;
    in(RIVAL_ROLL_AT);
    CHECK_FLOAT(player_records_of[1].speed.x, 3.0F);
}

TEST(it_jumps_glides_and_lands)
{
    setup();
    player_works[1].flags = 0;
    in(RIVAL_TAKE_OFF);
    pad(0, 0, RIVAL_NUDGE, 0);
    CHECK_INT(rival->mode, RIVAL_TAKE_OFF);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    pad(0, JUMP, RIVAL_NUDGE, 0);
    CHECK_INT(rival->mode, RIVAL_JUMP);
    player_works[1].flags = 0;
    player_motions[1].speed.y = 1.0F;
    step();
    pad(JUMP, 0, 1.0F, 0);
    player_motions[1].speed.y = 0.0F;
    step();
    pad(0, JUMP, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_GLIDE);
    step();
    pad(JUMP, 0, 0.5F, 0);
    CHECK_INT(rival->mode, RIVAL_GLIDE);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    pad(0, 0, 0.5F, 0);
    CHECK_INT(rival->mode, RIVAL_READY);
}

TEST(it_climbs_a_wall_over_the_top)
{
    setup();
    activity = KNUCKLES_CLIMBING;
    in(RIVAL_GLIDE);
    CHECK_INT(rival->mode, RIVAL_CLIMB);
    step();
    CHECK_INT(pad_records[1].y1, -127);
    pad(0, 0, 1.0F, 0);
    activity = KNUCKLES_CLIMBING_OUT;
    step();
    CHECK_INT(rival->mode, RIVAL_CLIMB);
    activity = KNUCKLES_GLIDING;
    step();
    CHECK_INT(rival->mode, RIVAL_READY);
}
