/* src/player/rival.c: what every battle shares, and the rival Sonic */
#include "player/rival.c"

#include "rivals.h"

static NJS_VECTOR knocks[2];
static int knocked[2], knock_count;

void player_knock_back(Uint8 player, Float x, Float y, Float z)
{
    knocked[knock_count % 2] = player;
    knocks[knock_count % 2].x = x;
    knocks[knock_count % 2].y = y;
    knocks[knock_count++ % 2].z = z;
}

struct player *player_get(Uint8 player)
{
    return player_records[player];
}

struct task *player_get_task(Uint8 player)
{
    return player_tasks[player];
}

Float vector_unit_across(NJS_VECTOR *v, NJS_VECTOR *out)
{
    Float size = sqrtf((v->x * v->x) + (v->z * v->z));

    out->x = v->x / size;
    out->y = 0.0F;
    out->z = v->z / size;
    return size;
}

static int histories;

Bool player_set_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    histories |= 1 << player;
    return TRUE;
}

static int shown, quads;

void screen_quad_draw(int texture, Float x, Float y, Float z)
{
    CHECK_FLOAT(x, 560.0F);
    CHECK_FLOAT(y, 32.0F);
    CHECK_FLOAT(z, 10.0F);
    shown = texture;
    quads++;
}

static void setup(int kind)
{
    /* no arena, so he stays where he is */
    stage_act = STAGE_ACT(STAGE_PRACTICE, 1);
    set_battle(kind);
    player_tasks[0] = &players[0];
    player_tasks[1] = &players[1];
    player_records[1] = &player_records_of[1];
    player_works[1].pos.y = 30.0F;
    player_works[0].pos.y = 30.0F;
    e102_time_runs = TRUE;
    begun(rival_sonic_start(&battle));
}

TEST(a_battle_with_knuckles_starts)
{
    setup(BATTLE_SONIC_KNUCKLES);
    CHECK_INT(e102_time_runs, FALSE);
    CHECK_PTR(rival->rival_record, &player_records_of[1]);
    CHECK_PTR(rival->player_record, &player_records_of[0]);
    CHECK_FLOAT(rival->start.y, 30.0F);
    CHECK_INT(rival->face_steps, 60);
    CHECK_INT(rival->charge, 0);
    CHECK_PTR(rival->attacks, sonic_knuckles_attacks);
    CHECK_PTR(rival->aim, NULL);
    CHECK_INT(made, 1);
    CHECK(tasks[0].draw == rival_draw);
    CHECK(tasks[0].destructor == rival_sonic_destroy);
    CHECK_INT(outcome, BATTLE_RUNNING);
    CHECK_INT(cameras, 1);
}

TEST(a_battle_with_e102_starts_an_aim_too)
{
    setup(BATTLE_SONIC_E102);
    CHECK_INT(rival->face_steps, 30);
    CHECK_INT(rival->charge, 30);
    CHECK_PTR(rival->attacks, sonic_e102_attacks);
    CHECK_PTR(rival->aim, &tasks[1]);
    CHECK(tasks[1].step == rival_aim_step);
    CHECK_PTR(AIM(&works[1])->rival_task, &players[1]);
    CHECK_PTR(works[1].collision, &own_collisions[1]);
    rival_sonic_destroy(&tasks[0]);
    CHECK_PTR(destroyed, &tasks[1]);
    CHECK_INT(finishes, 1);
    room = 0;
    CHECK_PTR(rival_sonic_start(&battle), NULL);
}

TEST(it_starts_its_music_and_faces_him)
{
    int i;

    setup(BATTLE_SONIC_KNUCKLES);
    step();
    CHECK_INT(player_works[1].id, RIVAL_ID);
    CHECK_INT(resets, 1);
    CHECK_INT(player_records_of[1].upgrades, PLAYER_SONIC_LIGHT_SHOES);
    CHECK_INT(collisions[0].flags, COLLISION_TARGET);
    step();
    CHECK_INT(music, MUSIC_BOSSEVNT);
    step();
    CHECK_INT(rival->mode, RIVAL_FACE);
    rival->flags = RIVAL_ATTACKING;
    for (i = 0; i < 60; i++) {
        step();
        CHECK_INT(rival->mode, RIVAL_FACE);
        CHECK_INT(rival->flags, 0);
        pad(0, 0, RIVAL_NUDGE, 0);
    }
    player_records_of[1].speed.x = 1.0F;
    step();
    pad(0, 0, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_PAUSE);
    for (i = 0; i < 21; i++) {
        step();
        CHECK_INT(rival->mode, RIVAL_PAUSE);
    }
    step();
    CHECK_INT(rival->mode, RIVAL_JUMP_AT);
    CHECK_INT(rival->flags, RIVAL_ATTACKING);
    CHECK_INT(rival->timer, 0);
}

static int attack(int hits)
{
    rival->mode = RIVAL_PAUSE;
    rival->timer = 21;
    rival->hits = hits;
    step();
    return rival->mode;
}

TEST(its_attack_goes_by_its_hits_and_whom_it_fights)
{
    setup(BATTLE_SONIC_KNUCKLES);
    CHECK_INT(attack(0), RIVAL_JUMP_AT);
    CHECK_INT(attack(1), RIVAL_ACT_AT);
    CHECK_INT(attack(2), RIVAL_HOP_AT);
    rival->attacks = sonic_e102_attacks;
    CHECK_INT(attack(1), RIVAL_ACT_TARGET);
}

TEST(an_event_or_a_missing_record_holds_it)
{
    setup(BATTLE_SONIC_KNUCKLES);
    in_event = TRUE;
    step();
    in_event = FALSE;
    player_motions[1].record = NULL;
    step();
    player_motions[1].record = &player_records_of[1];
    player_motions[0].record = NULL;
    step();
    CHECK_INT(rival->mode, RIVAL_START);
}

TEST(a_battle_is_lost_or_won)
{
    setup(BATTLE_SONIC_KNUCKLES);
    rival->hits = 3;
    in(RIVAL_FACE);
    CHECK_INT(rival->mode, RIVAL_BEATEN);
    step();
    CHECK_INT(outcome, BATTLE_WON);
    CHECK_INT(kills, 1);
    player_works[0].submode = PLAYER_MODE_DOWN;
    CHECK_INT(rival_player_fights(&tasks[0]), FALSE);
    in(RIVAL_FACE);
    CHECK_INT(outcome, BATTLE_LOST);
    CHECK_INT(kills, 1);
    player_works[0].submode = 0;
    CHECK_INT(rival_player_fights(&tasks[0]), TRUE);
    rival->player_task = NULL;
    CHECK_INT(rival_player_fights(&tasks[0]), FALSE);
}

TEST(a_hit_makes_it_recoil_and_speak)
{
    setup(BATTLE_SONIC_KNUCKLES);
    player_works[1].flags = PLAYER_HURT;
    in(RIVAL_IDLE);
    CHECK_INT(voice, VOICE_HIT);
    CHECK_INT(rival->hits, 1);
    CHECK_INT(rival->mode, RIVAL_RECOIL);
    player_works[1].flags = PLAYER_HURT | PLAYER_RECOILING;
    step();
    CHECK_INT(rival->hits, 1);
    pad(0, 0, 1.0F, 0x8000);
    player_works[1].flags = 0;
    step();
    CHECK_INT(rival->mode, RIVAL_FACE);
    CHECK_INT(voice, 0);
    rival->hits = 2;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, VOICE_LAST_KNUCKLES);
    rival->kind = BATTLE_SONIC_E102;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, VOICE_LAST_E102);
    rival->hits = 3;
    in(RIVAL_RECOIL);
    CHECK_INT(voice, 0);
    pad(0, 0, 0.0F, 0);
}

TEST(a_clash_pushes_them_apart_and_hurts_neither)
{
    setup(BATTLE_SONIC_KNUCKLES);
    clash = TRUE;
    player_works[0].flags = player_works[1].flags = PLAYER_HURT | 1;
    in(RIVAL_IDLE);
    CHECK_INT(rival->mode, RIVAL_WAIT);
    CHECK_INT(rival->hits, 0);
    CHECK_INT(player_works[0].flags, 1);
    CHECK_INT(player_works[1].flags, 1);
    CHECK_INT(shakes, 1);
    CHECK_INT(knock_count, 2);
    CHECK_INT(knocked[0], 0);
    CHECK_FLOAT(knocks[0].x, 1.0F);
    CHECK_FLOAT(knocks[0].y, 1.9999999F);
    CHECK_INT(knocked[1], 1);
    CHECK_FLOAT(knocks[1].x, -1.0F);
    CHECK_FLOAT(knocks[1].y, 1.9999999F);
#ifndef SA_US
    CHECK_INT(stub_calls("sound_play"), 1);
#endif
    player_work[1] = NULL;
    rival_push_apart(0, 1, 1.0F);
    CHECK_INT(knock_count, 2);
}

TEST(it_jumps_to_where_he_stood)
{
    setup(BATTLE_SONIC_KNUCKLES);
    far(70.0F);
    in(RIVAL_JUMP_AT);
    pad(0, 0, 1.0F, 0);
    far(45.0F);
    player_works[1].flags = 0;
    step();
    CHECK_INT(rival->mode, RIVAL_JUMP_AT);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    pad(0, JUMP, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_JUMP);
    CHECK_FLOAT(rival->target.x, 45.0F);
    CHECK_NEAR(player_records_of[1].speed.x, 0.75F, 0.0001F);
    player_works[1].flags = 0;
    far(500.0F);
    step();
    pad(JUMP, 0, 1.0F, 0);
    player_works[1].pos.x = 30.0F;
    step();
    pad(0, 0, 0.5F, 0);
    player_works[1].pos.x = 44.95F;
    step();
    pad(0, 0, 0.0F, 0);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    CHECK_INT(rival->mode, RIVAL_FACE);
}

TEST(a_jumps_speed_is_held_between_a_half_and_1)
{
    setup(BATTLE_SONIC_KNUCKLES);
    far(69.0F);
    in(RIVAL_JUMP_AT);
    CHECK_FLOAT(player_records_of[1].speed.x, 1.0F);
    far(10.0F);
    in(RIVAL_JUMP_AT);
    CHECK_FLOAT(player_records_of[1].speed.x, 0.5F);
}

TEST(against_knuckles_it_rolls_after_him)
{
    int i;

    setup(BATTLE_SONIC_KNUCKLES);
    far(50.0F);
    in(RIVAL_ACT_AT);
    pad(0, 0, 1.0F, 0);
    far(49.0F);
    step();
    pad(ACTION, ACTION, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_ACT);
    step();
    pad(0, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_ROLL);
    player_works[1].flags = PLAYER_ATTACKING;
    player_motions[1].speed.z = 1.0F;
    for (i = 0; i < 180; i++) {
        step();
        pad(0, 0, i % 2 ? 0.0F : 1.0F, 0);
        CHECK_INT(rival->mode, RIVAL_ROLL);
    }
    step();
    pad(0, ACTION, 1.0F, -0x4000);
    CHECK_INT(rival->mode, RIVAL_FACE);
    player_works[1].flags = PLAYER_GUARD;
    in(RIVAL_ROLL);
    CHECK_INT(rival->mode, RIVAL_FACE);
}

TEST(a_roll_ends_in_a_leap_at_one_in_the_air_near)
{
    setup(BATTLE_SONIC_KNUCKLES);
    player_works[1].flags = PLAYER_ATTACKING;
    player_works[0].flags = 0;
    far(70.0F);
    rival->mode = RIVAL_ROLL;
    rival->timer = 180;
    step();
    CHECK_INT(rival->mode, RIVAL_FACE);
    far(69.0F);
    rival->mode = RIVAL_ROLL;
    rival->timer = 180;
    step();
    CHECK_INT(rival->mode, RIVAL_LEAP);
    CHECK_INT(pad_records[1].press, JUMP);
    player_works[1].flags = 0;
    step();
    pad(JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_LEAP);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    CHECK_INT(rival->mode, RIVAL_FACE);
    pad(0, 0, 0.0F, 0);
}

TEST(it_presses_action_till_it_curls)
{
    setup(BATTLE_SONIC_KNUCKLES);
    in(RIVAL_ACT_WAIT);
    pad(ACTION, ACTION, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_ACT_WAIT);
    player_works[1].flags = PLAYER_BALL;
    step();
    CHECK_INT(rival->mode, RIVAL_ACT);
    pad(0, 0, 0.0F, 0);
}

TEST(it_hops_over_him_and_strikes)
{
    setup(BATTLE_SONIC_KNUCKLES);
    far(100.0F);
    in(RIVAL_HOP_AT);
    pad(0, 0, 1.0F, 0);
    far(99.0F);
    player_works[1].flags = 0;
    step();
    pad(0, 0, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_HOP_AT);
    player_works[1].flags = PLAYER_ON_LAND;
    step();
    pad(JUMP, JUMP, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_HOP);
    player_works[1].flags = 0;
    player_works[1].pos.y = 49.9F;
    step();
    pad(JUMP, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_HOP);
    player_works[1].pos.y = 50.0F;
    step();
    pad(0, JUMP, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_STRIKE);
    CHECK_INT(collisions[0].flags, COLLISION_TARGET);
    player_works[1].flags = PLAYER_ATTACKING;
    step();
    CHECK_INT(rival->mode, RIVAL_STRIKE);
    player_works[1].flags = PLAYER_BALL;
    step();
    CHECK_INT(rival->mode, RIVAL_FACE);
    CHECK_INT(collisions[0].flags, 0);
    player_works[1].flags = PLAYER_ON_LAND;
    in(RIVAL_HOP);
    CHECK_INT(rival->mode, RIVAL_FACE);
}

TEST(against_e102_it_charges_and_rushes)
{
    int i;

    setup(BATTLE_SONIC_E102);
    far(100.0F);
    in(RIVAL_ACT_TARGET);
    pad(ACTION, ACTION, 0.0F, 0);
    CHECK_FLOAT(rival->target.x, 100.0F);
    CHECK_INT(rival->mode, RIVAL_ACT);
    for (i = 1; i < 30; i++) {
        step();
        pad(ACTION, 0, 1.0F, 0);
        CHECK_INT(rival->mode, RIVAL_ACT);
    }
    far(120.0F);
    step();
    pad(0, 0, 1.0F, 0);
    CHECK_INT(rival->mode, RIVAL_RUSH);
    CHECK_FLOAT(rival->target.x, 120.0F);
    player_works[1].flags = PLAYER_ATTACKING;
    player_works[1].pos.x = 110.0F;
    player_motions[1].speed.x = 3.0F;
    step();
    CHECK_INT(rival->mode, RIVAL_RUSH);
    pad(0, 0, 1.0F, 0);
    player_works[1].pos.x = 111.0F;
    step();
    /* it brakes against its own motion */
    pad(0, ACTION, 1.0F, 0x8000);
    CHECK_INT(rival->mode, RIVAL_FACE);
    player_works[0].flags = 0;
    player_works[1].pos.x = 119.95F;
    in(RIVAL_RUSH);
    pad(0, JUMP, 0.0F, 0);
    CHECK_INT(rival->mode, RIVAL_LEAP);
    player_works[1].pos.x = 0.0F;
    player_works[1].flags = PLAYER_BALL;
    in(RIVAL_RUSH);
    CHECK_INT(rival->mode, RIVAL_FACE);
}

/* the aim on the rival, with the rival at 0, 30, 0 and E-102 at 200, 30, 0 */
static struct task *aim(void)
{
    setup(BATTLE_SONIC_E102);
    records[1].lockon = &lockon;
    player_records_of[1].consts.height = 10.0F;
    return &tasks[1];
}

TEST(his_aim_keeps_to_the_middle_of_him)
{
    struct task *at = aim();

    own_collisions[1].flags = COLLISION_TARGET;
    at->step(at);
    CHECK_FLOAT(works[1].pos.y, 35.0F);
    CHECK_INT(own_collisions[1].flags, 0);
    CHECK_INT(stub_calls("collision_register"), 1);
    player_records[1] = NULL;
    at->step(at);
    CHECK_INT(stub_calls("collision_register"), 1);
}

TEST(only_the_shot_locked_on_to_him_hurts_him)
{
    struct task *at = aim();

    hit_by(at, NULL);
    at->step(at);
    hit_by(at, &shot);
    at->step(at);
    hit_by(at, &lockon);
    shot_collision.kind = COLLISION_PLAYER;
    at->step(at);
    CHECK_PTR(let_go, NULL);
    CHECK_INT(player_works[1].flags, PLAYER_ON_LAND);
    hit_by(at, &lockon);
    at->step(at);
    CHECK_INT(player_works[1].flags, PLAYER_ON_LAND | PLAYER_HURT);
    CHECK_PTR(let_go, at);
    let_go = NULL;
    player_works[1].flags = PLAYER_RECOILING;
    at->step(at);
    CHECK_INT((Uint16)player_works[1].flags, PLAYER_RECOILING);
    CHECK_PTR(let_go, at);
}

TEST(his_guard_sends_the_shot_back_and_knocks_him)
{
    struct task *at = aim();

    player_works[1].flags = PLAYER_GUARD;
    hit_by(at, &lockon);
    at->step(at);
    CHECK_INT(bounces, 1);
    CHECK_FLOAT(bounce.x, 5.0F);
    CHECK_FLOAT(bounce.y, 0.0F);
    CHECK_INT(knocked[0], 1);
    CHECK_FLOAT(knocks[0].x, -1.0F);
    CHECK_PTR(let_go_hit, at);
    CHECK_PTR(let_go, NULL);
    CHECK_INT(player_works[1].flags, PLAYER_GUARD);
}

TEST(the_end_of_a_battle_ends_its_rings_and_bound)
{
    setup(BATTLE_SONIC_KNUCKLES);
    rival_set_battling(TRUE);
    CHECK_INT(rival_battling(), TRUE);
    rival->rings = &tasks[5];
    rival->bound = &tasks[6];
    rival_end(&tasks[0]);
    CHECK_INT(kills, 2);
    CHECK_PTR(killed[0], &tasks[5]);
    CHECK_PTR(killed[1], &tasks[6]);
    CHECK_PTR(rival->rings, NULL);
    CHECK_PTR(rival->bound, NULL);
    CHECK_INT(rival_battling(), FALSE);
    CHECK_INT(finishes, 1);
    rival->finish = NULL;
    rival_end(&tasks[0]);
    CHECK_INT(kills, 2);
    CHECK_INT(finishes, 1);
}

TEST(the_hits_it_can_still_take_are_shown)
{
    setup(BATTLE_SONIC_KNUCKLES);
    rival->hits = 1;
    rival_draw(&tasks[0]);
    CHECK_INT(shown, 2);
    CHECK_INT(rings_shown, 1);
    CHECK_INT(lives_shown, 1);
    CHECK_INT(port_wide_anchor, WIDE_MIDDLE);
    rival->hits = 4;
    rival_draw(&tasks[0]);
    CHECK_INT(shown, 0);
    CHECK_INT(quads, 2);
    frame_step = 1;
    rival_draw(&tasks[0]);
    frame_step = 0;
    tasks[0].extra = NULL;
    rival_draw(&tasks[0]);
    CHECK_INT(quads, 2);
}

TEST(a_rival_is_killed_on_its_next_step)
{
    setup(BATTLE_SONIC_KNUCKLES);
    players[1].draw = finish;
    rival_kill(&tasks[0]);
    CHECK(players[1].step == task_kill);
    CHECK(players[1].draw == NULL);
    rival->rival_task = NULL;
    rival_kill(&tasks[0]);
    players[1].step = players[1].draw = finish;
    rival_remove(&battle);
    CHECK(players[1].step == task_kill);
    CHECK(players[1].draw == NULL);
    CHECK_PTR(battle.rival, NULL);
    rival_remove(&battle);
    players[1].step = players[1].draw = finish;
    rival_remove(NULL);
    CHECK(players[1].step == task_kill);
    CHECK(players[1].draw == NULL);
    player_tasks[1] = NULL;
    rival_remove(NULL);
}

TEST(a_rival_is_made_by_the_battles_kind)
{
    static const struct {
        int kind, character;
        void (*step)(struct task *of);
    } kinds[] = {
        {BATTLE_SONIC_KNUCKLES, CHARACTER_SONIC, sonic_step},
        {BATTLE_SONIC_E102, CHARACTER_SONIC, sonic_step},
        {BATTLE_KNUCKLES_SONIC, CHARACTER_KNUCKLES, knuckles_step},
        {BATTLE_KNUCKLES_TAILS, CHARACTER_KNUCKLES, knuckles_step},
        {BATTLE_E102_SONIC, CHARACTER_E102, e102_step},
        {BATTLE_E102_TAILS, CHARACTER_E102, e102_step},
    };
    int i;

    for (i = 0; i < 6; i++) {
        battle.kind = kinds[i].kind;
        CHECK_PTR(rival_create(&battle), &tasks[i]);
        CHECK_PTR(battle.rival, &tasks[i]);
        CHECK(tasks[i].step == kinds[i].step);
        CHECK_INT(PLAYER_VARS(&works[i])->character, kinds[i].character);
        CHECK_INT(PLAYER_VARS(&works[i])->player, 1);
    }
    battle.kind = 6;
    CHECK_PTR(rival_create(&battle), NULL);
    CHECK_PTR(battle.rival, NULL);
    CHECK_PTR(rival_create(NULL), NULL);
}

static struct task other_driver;

struct task *rival_knuckles_start(struct battle *of)
{
    other_driver.step = task_kill;
    return &other_driver;
}

struct task *rival_e102_start(struct battle *of)
{
    other_driver.step = task_destroy;
    return &other_driver;
}

TEST(a_battle_begins_by_its_kind)
{
    stage_act = STAGE_ACT(STAGE_PRACTICE, 1);
    set_battle(BATTLE_KNUCKLES_TAILS);
    battle.unk_0c = 5;
    CHECK_PTR(rival_begin(&battle), &other_driver);
    CHECK(other_driver.step == task_kill);
    CHECK_INT(battle.unk_0c, 0);
    CHECK_INT(rival_battling(), TRUE);
    battle.kind = BATTLE_E102_SONIC;
    CHECK_PTR(rival_begin(&battle), &other_driver);
    CHECK(other_driver.step == task_destroy);
    rival_set_battling(FALSE);
    battle.kind = 6;
    CHECK_PTR(rival_begin(&battle), NULL);
    CHECK_INT(rival_battling(), TRUE);
    CHECK_INT(made, 0);
    battle.kind = BATTLE_SONIC_KNUCKLES;
    begun(rival_begin(&battle));
    /* the rings' task */
    CHECK_PTR(rival->rings, &tasks[1]);
    CHECK_INT(made, 2);
}

TEST(the_practice_arena_has_a_circle_of_16_rings)
{
    stage_act = STAGE_ACT(STAGE_PRACTICE, 0);
    set_battle(BATTLE_SONIC_KNUCKLES);
    begun(rival_begin(&battle));
    CHECK_FLOAT(player_works[1].pos.x, 72.0F);
    CHECK_FLOAT(player_works[1].pos.y, -56.0F);
    CHECK_FLOAT(rival->start.z, -144.0F);
    CHECK_INT(made, 18);
    CHECK(tasks[2].step == ring_step);
    CHECK_PTR(tasks[2].parent, rival->rings);
    CHECK_NEAR(works[2].pos.x, 72.0F, 0.001F);
    CHECK_FLOAT(works[2].pos.y, -51.0F);
    CHECK_NEAR(works[2].pos.z, -94.0F, 0.001F);
    CHECK_NEAR(works[6].pos.x, 122.0F, 0.001F);
    CHECK_NEAR(works[6].pos.z, -144.0F, 0.01F);
    CHECK_PTR(rival->bound, NULL);
}

static void posts(int act, Float bound_x, Float bound_z, Float size,
                  Float last_x, Float last_y, Float last_z)
{
    stage_act = act;
    set_battle(BATTLE_SONIC_KNUCKLES);
    begun(rival_begin(&battle));
    CHECK_INT(made, 15);
    CHECK_PTR(rival->bound, &tasks[14]);
    CHECK(tasks[14].step == invisible_bound_step);
    CHECK_FLOAT(works[14].pos.x, bound_x);
    CHECK_FLOAT(works[14].pos.z, bound_z);
    CHECK_FLOAT(works[14].scl.x, size);
    CHECK_NEAR(works[10].pos.x, last_x, 0.001F);
    CHECK_FLOAT(works[10].pos.y, last_y);
    CHECK_NEAR(works[10].pos.z, last_z + 10.0F, 0.001F);
    CHECK_NEAR(works[13].pos.x, last_x - 10.0F, 0.001F);
}

TEST(the_mystic_ruins_have_three_posts_and_a_bound)
{
    posts(ARENA_MYSTIC_RUINS, 80.0F, 254.0F, 100.0F, 104.0F, 81.0F, 194.0F);
    CHECK_FLOAT(player_works[1].pos.y, 72.0F);
}

TEST(the_egg_carrier_has_three_posts_and_a_bound)
{
#ifdef SA_US
    posts(ARENA_EGG_CARRIER, -13.0F, 3368.0F, 150.0F, -2.0F, 1533.0F, 3249.0F);
#else
    posts(ARENA_EGG_CARRIER, -13.0F, 3338.0F, 200.0F, -2.0F, 1533.0F, 3249.0F);
#endif
    CHECK_FLOAT(player_works[1].pos.z, 3345.0F);
}

TEST(elsewhere_there_are_no_rings_and_no_rings_task_is_no_matter)
{
    stage_act = STAGE_ACT(STAGE_PRACTICE, 1);
    set_battle(BATTLE_SONIC_KNUCKLES);
    player_works[1].pos.x = 3.0F;
    begun(rival_begin(&battle));
    CHECK_INT(made, 2);
    CHECK_FLOAT(rival->start.x, 3.0F);
    made = 0;
    room = 1;
    stage_act = ARENA_PRACTICE;
    begun(rival_begin(&battle));
    CHECK_PTR(rival->rings, NULL);
}

TEST(the_rings_step_after_six_steps_with_both_players)
{
    int i;

    set_battle(BATTLE_SONIC_KNUCKLES);
    make(rival_rings_step);
    for (i = 0; i < 6; i++) {
        CHECK_INT(works[0].mode, RINGS_WAIT);
        rival_rings_step(&tasks[0]);
    }
    CHECK_INT(works[0].mode, RINGS_STEP);
    CHECK_INT(stub_calls("task_step_children"), 0);
    rival_rings_step(&tasks[0]);
    CHECK_INT(stub_calls("task_step_children"), 1);
    player_work[1] = NULL;
    rival_rings_step(&tasks[0]);
    player_work[1] = player_work[0];
    player_work[0] = NULL;
    rival_rings_step(&tasks[0]);
    CHECK_INT(stub_calls("task_step_children"), 1);
}

TEST(either_player_5_below_the_floor_is_put_back)
{
    setup(BATTLE_SONIC_KNUCKLES);
    player_works[1].pos.y = player_works[0].pos.y = 25.0F;
    CHECK_INT(rival_catch_falls(rival), 0);
    CHECK_INT(histories, 0);
    player_works[1].pos.y = 24.9F;
    CHECK_INT(rival_catch_falls(rival), 0);
    CHECK_FLOAT(player_works[1].pos.y, 30.0F);
    CHECK_INT(histories, 2);
    CHECK_INT(stub_calls("player_set_speed"), 1);
    player_works[0].pos.y = 24.9F;
    CHECK_INT(rival_catch_falls(rival), 0);
    CHECK_FLOAT(player_works[0].pos.y, 30.0F);
    CHECK_INT(histories, 3);
    CHECK_INT(stub_calls("player_set_accel"), 2);
}
