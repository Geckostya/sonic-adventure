/* modules/b_robo/erobo.c: ZERO's intro, his choice of attack, his turns,
 * walks and leaps, the beam and the thrown hand, the spin, the shock of the
 * fence, his hurts and his end */
#include "check.h"

#include "b_robo/erobo.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/playing.h"

#define ROBO (&children[0].task)
#define BODY CHILD(0)
#define RECORD ((struct erobo *)children[0].record.room)
#define SHAPE(n) children[0].shapes[n]

/* ---- the disc's records: 10 steps an action, but the beam's and throw's -- */

static NJS_MOTION motion_of_11 = {.nbFrame = 11};
static NJS_MOTION motion_of_21 = {.nbFrame = 21};
#define ACTION(name) NJS_ACTION name = {NULL, &motion_of_11}
ACTION(erobo_stand_action);
ACTION(erobo_walk_action);
ACTION(erobo_wind_up_action);
ACTION(erobo_throw_end_action);
ACTION(erobo_hand_out_action);
ACTION(erobo_hand_home_action);
ACTION(erobo_hit_front_action);
ACTION(erobo_hit_front_land_action);
ACTION(erobo_hit_behind_action);
ACTION(erobo_hit_behind_land_action);
ACTION(erobo_turn_around_action);
ACTION(erobo_leap_action);
ACTION(erobo_leap_fall_action);
ACTION(erobo_spin_action);
ACTION(erobo_shocked_action);
ACTION(erobo_knocked_down_action);
ACTION(erobo_hurt_action);
ACTION(erobo_get_up_action);
NJS_ACTION erobo_beam_action = {NULL, &motion_of_21};
NJS_ACTION erobo_throw_action = {NULL, &motion_of_21};
static union {
    NJS_OBJECT object;
    Uint8 bytes[0x10000];
} models;
Uint8 *erobo_models = models.bytes;
#define NECK ((NJS_OBJECT *)(models.bytes + NECK_OBJECT))

/* ---- the fakes ----------------------------------------------------------- */

static NJS_MATRIX stack[16];
static struct task_motion hero_motion;
static struct collision_work toucher;
static int beam, arms, zaps, bolts, beams, dust, falls, clock_minutes, retries;
static Bool reached;
static NJS_POINT3 marker_at;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    (void)y;
    CHECK_FLOAT(x, BODY->pos.x);
    CHECK_FLOAT(z, BODY->pos.z);
    say("sound %d;", se);
    return 0;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    (void)priority;
    (void)volume;
    say("held %d;", se);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)se;
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_INT(updates, 4);
    whirls++;
    return 0;
}

void sound_stop(int se)
{
    say("stop %d;", se);
}

#undef angle_distance
Angle angle_distance(Angle from, Angle to)
{
    int turn = (Sint16)(to - from);

    return turn < 0 ? -turn : turn;
}

Angle angle_arc_tan2(Float y, Float x)
{
    return y == 0.0F && x == 0.0F
               ? (Angle)0x80000000
               : (Angle)(atan2f(y, x) * 32768.0F / 3.14159265F);
}

Float point_distance_squared_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = to->x - from->x, z = to->z - from->z;

    return (x * x) + (z * z);
}

Float point_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return njSqrt(point_distance_squared_across(from, to));
}

/* each node a step ahead of him by its number */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK(action != NULL);
    CHECK(frame >= 0.0F);
    njGetMatrix(out);
    (*out)[13] += (Float)node;
    return TRUE;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    njGetMatrix(out);
    (*out)[13] += (Float)node;
    return TRUE;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK_PTR(work, BODY);
    CHECK_FLOAT(scale, 3.0F);
    return FLOOR_START;
}

void boss_name_create(const char *text, int x, int y, int delay)
{
    CHECK_PTR(text, boss_name);
    CHECK_INT(x, -1);
    say("name %d %d;", y, delay);
}

void time_get(Uint8 *minutes, Uint8 *seconds, Uint8 *frames)
{
    *minutes = clock_minutes;
    *seconds = 0;
    *frames = 1;
}

void time_stop(void)
{
    say("time off;");
}

void time_start(void)
{
    say("time on;");
}

void life_gauge_create(int x, int y, int units)
{
    CHECK_INT(x, 0);
    CHECK_INT(y, 0);
    say("gauge %d;", units);
}

int stage_get_retries(void)
{
    return retries;
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    CHECK_PTR(pages, hint_pages);
    say("hint %d;", voice);
    return NULL;
}

void tikal_hint_end(void)
{
    say("hint off;");
}

void pad_enable(void)
{
    say("pads on;");
}

void pad_disable(void)
{
    say("pads off;");
}

void player_fall(Uint8 player)
{
    CHECK_INT(player, 0);
    falls++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(pos->y, BODY->pos.y + 10.0F);
    say("bomb %.1f;", scale);
}

void erobo_beam_init(NJS_POINT3 *origin, NJS_VECTOR *velocity, Angle *angle)
{
    CHECK_PTR(origin, &RECORD->beam_origin);
    CHECK_PTR(velocity, &RECORD->beam_velocity);
    CHECK_PTR(angle, &BODY->ang.y);
}

void erobo_beam_detach(void)
{
    say("beam off;");
}

void erobo_beam_set_mode(enum erobo_beam_mode mode)
{
    beam = mode;
}

Bool erobo_beam_reached(void)
{
    return reached;
}

void erobo_arms_set_mode(enum erobo_arms_mode mode)
{
    arms = mode;
    say("arms %d;", mode);
}

int erobo_arms_get_mode(void)
{
    return arms;
}

void erobo_marker_create(void)
{
    say("marker;");
}

void erobo_marker_lose(void)
{
    say("lose;");
}

void erobo_marker_wind_up(void)
{
    say("wind up;");
}

void erobo_marker_get_lock(NJS_POINT3 *lock)
{
    *lock = marker_at;
}

void erobo_camera_set_mode(enum erobo_camera_mode mode)
{
    say("camera %d;", mode);
}

void erobo_glow_set_mode(enum erobo_glow_mode mode)
{
    say("glow %d;", mode);
}

void erobo_sparkles_set_mode(enum erobo_sparkles_mode mode)
{
    say("sparkles %d;", mode);
}

void erobo_sparkles_set_points(NJS_POINT3 *points)
{
    CHECK_PTR(points, RECORD->arm_ends);
}

void erobo_zap_create(NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(radius, 7.0F);
    zaps++;
}

void erobo_lightning_create(NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK(range > 0.0F);
    bolts++;
}

void erobo_beams_create(NJS_POINT3 *pos, Float length, Angle speed)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(length, 60.0F);
    CHECK_INT(speed, 0xb6);
    beams++;
}

void erobo_dust_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(pos->y, BODY->pos.y + 10.0F);
    CHECK_FLOAT(scale, 1.0F);
    dust++;
}

void erobo_shock_wave_create(struct task_work *work)
{
    CHECK_PTR(work, BODY);
    say("wave;");
}

int erobo_explosion_start(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &BODY->pos);
    say("explosion;");
    return 160;
}

void erobo_debris_create(NJS_POINT3 *origin, NJS_ACTION *action, Float frame)
{
    CHECK_PTR(origin, &BODY->pos);
    CHECK(action != NULL);
    CHECK(frame >= 0.0F);
    say("debris;");
}

/* ---- the fight ----------------------------------------------------------- */

#define FLOOR_Y (FLOOR_START + FLOOR_OFFSET)

static void step(void)
{
    ROBO->step(ROBO);
    BODY->flags &= ~COLLISION_DAMAGED;
}

/* step until his mode or submode, and count the steps */
static int until_mode(int mode)
{
    int steps = 0;

    while (BODY->mode != mode) {
        step();
        CHECK(++steps < 3000);
    }
    return steps;
}

static int until(int submode)
{
    int steps = 0;

    while (BODY->submode != submode) {
        step();
        CHECK(++steps < 3000);
    }
    return steps;
}

static void begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&models, 0, sizeof models);
    player_motion[0] = &hero_motion;
    frame_step = 0;
    beam = EROBO_BEAM_IDLE;
    arms = EROBO_ARMS_IDLE;
    zaps = bolts = beams = dust = falls = retries = freed_motions = 0;
    clock_minutes = 0;
    reached = FALSE;
    hint_given = FALSE;
    camera_swing_done = 0;
    hero.pos.x = -60.0F; /* ahead of him, as he faces at first */
    hero.pos.y = DECK_FLOOR_Y;
    hero.pos.z = DECK_MIDDLE_Z;
    erobo_create();
    CHECK_LOG("name 240 120;");
}

/* begun, and mode's first step not yet run */
static void begin_in(int mode, int attack)
{
    begin();
    camera_swing_done = 1;
    until_mode(EROBO_DECIDE);
    step(); /* his own floor under him */
    RECORD->attack = attack;
    RECORD->choose = FALSE;
    RECORD->target = &RECORD->aim;
    BODY->mode = mode;
    BODY->submode = 0;
    RECORD->next_mode = mode;
    fight_log[0] = 0;
    whirls = 0;
}

static void hit_by(int kind)
{
    toucher.kind = kind;
    children[0].collision.hit = &toucher;
    BODY->flags |= COLLISION_DAMAGED;
}

TEST(no_task_makes_no_boss)
{
    fight_begin();
    children_begin();
    no_tasks = TRUE;
    erobo_create();
    CHECK_LOG("");
    CHECK_INT(records, 0);
}

TEST(he_waits_for_the_camera_and_then_fights)
{
    int i;

    begin();
    CHECK_INT(children[0].collision.count, SHAPES);
    CHECK_FLOAT(children[0].collision.radius, 1000.0F);
    for (i = 0; i < 5; i++) {
        step();
        CHECK_LOG("time off;");
        CHECK_INT(BODY->mode, EROBO_INTRO);
    }
    CHECK_FLOAT(BODY->pos.y, FLOOR_Y); /* 12 over the shadow's floor */
    CHECK_FLOAT(BODY->pos.z, DECK_MIDDLE_Z);
    CHECK_FLOAT(RECORD->health, 3.0F);
    CHECK_FLOAT(life_gauge_health, 3.0F);
    camera_swing_done = 1;
    step();
    CHECK_LOG("time off;time on;gauge 3;camera 2;");
    CHECK_INT(BODY->mode, EROBO_DECIDE);
    CHECK_INT(BODY->submode, 0);
    CHECK_INT(registered, 6);
    step();
    CHECK_INT(RECORD->attack, ATTACK_BEAM); /* always first */
    step();
    CHECK_INT(BODY->mode, EROBO_TURN);
}

/* ---- his choice ---------------------------------------------------------- */

static int choice(void)
{
    RECORD->choose = TRUE;
    choose_attack(ROBO);
    CHECK_INT(RECORD->choose, FALSE);
    return RECORD->attack;
}

TEST(his_attacks_go_by_his_health)
{
    int i;

    begin_in(EROBO_DECIDE, ATTACK_NONE);
    RECORD->leaps = 0;
    for (i = 0; i < 3; i++) {
        CHECK_INT(choice(), ATTACK_LEAP);
        CHECK_INT(choice(), ATTACK_BEAM);
    }
    RECORD->health = 2.0F;
    for (i = 0; i < 12; i++) {
        CHECK_INT(choice(), i % 6 == 5 ? ATTACK_BEAM : ATTACK_LEAP);
    }
    RECORD->health = 1.0F;
    for (i = 0; i < 12; i++) {
        CHECK_INT(choice(), i % 6 == 5 ? ATTACK_SPIN : ATTACK_LEAP);
    }
}

TEST(he_spins_only_near_the_middle)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    RECORD->health = 1.0F;
    RECORD->leaps = 5;
    BODY->pos.x = 90.0F;
    CHECK_INT(choice(), ATTACK_LEAP);
    CHECK_INT(choice(), ATTACK_LEAP);
    CHECK_INT(RECORD->leaps, 5);
    BODY->pos.x = 89.0F;
    CHECK_INT(choice(), ATTACK_SPIN);
    CHECK_INT(RECORD->leaps, 0);
    RECORD->attack = ATTACK_NONE;
    choose_attack(ROBO); /* one not due keeps the last */
    CHECK_INT(RECORD->attack, ATTACK_NONE);
}

/* ---- moving -------------------------------------------------------------- */

TEST(he_bounces_once_he_falls_fast)
{
    int steps = 0;

    begin_in(EROBO_DECIDE, ATTACK_NONE);
    BODY->pos.y = FLOOR_Y + 5.0F;
    do {
        fall(BODY, RECORD);
        CHECK(++steps < 100);
    } while (!(RECORD->flags & EROBO_BOUNCED));
    CHECK_INT(steps, 10); /* 0.1 more a step: 5.5 in 10 */
    CHECK_NEAR(RECORD->velocity.y, 0.5F, 1e-4F);
    CHECK_FLOAT(BODY->pos.y, FLOOR_Y);
    do {
        fall(BODY, RECORD);
        CHECK(!(RECORD->flags & EROBO_BOUNCED) || RECORD->velocity.y < 0.5F);
        CHECK(++steps < 200);
    } while (!(RECORD->flags & EROBO_LANDED));
    CHECK_FLOAT(RECORD->velocity.y, 0.0F);
    BODY->pos.y = FLOOR_Y + 5.0F;
    RECORD->flags |= EROBO_NO_BOUNCE;
    do {
        fall(BODY, RECORD);
        CHECK(!(RECORD->flags & EROBO_BOUNCED));
    } while (!(RECORD->flags & EROBO_LANDED));
    CHECK_FLOAT(RECORD->velocity.y, 0.0F);
}

TEST(not_falling_he_only_slows)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    RECORD->flags = 0;
    RECORD->velocity.y = 1.0F;
    fall(BODY, RECORD);
    CHECK_FLOAT(RECORD->velocity.y, 0.9F);
    BODY->pos.y = FLOOR_Y - 3.0F; /* under his floor he is put on it */
    fall(BODY, RECORD);
    CHECK_FLOAT(BODY->pos.y, FLOOR_Y);
    CHECK_FLOAT(RECORD->velocity.y, 0.0F);
    CHECK(RECORD->flags & EROBO_LANDED);
}

TEST(a_leap_of_no_steps_goes_at_once)
{
    NJS_POINT3 target;

    begin_in(EROBO_DECIDE, ATTACK_NONE);
    target = BODY->pos;
    target.x += 3.0F;
    target.y += 4.0F;
    leap_to(ROBO, &target, 0);
    CHECK_FLOAT(RECORD->velocity.x, 3.0F);
    CHECK_NEAR(RECORD->velocity.y, 4.0F, 1e-3F);
    leap_to(ROBO, &target, 10);
    CHECK_NEAR(RECORD->velocity.x, 0.3F, 1e-5F);
    CHECK_NEAR(RECORD->velocity.y, 0.4F + 0.5F, 1e-4F);
}

/* ---- turning ------------------------------------------------------------- */

TEST(aimed_already_he_fires_at_once)
{
    begin_in(EROBO_TURN, ATTACK_BEAM);
    step();
    CHECK_INT(BODY->mode, EROBO_BEAM);
    begin_in(EROBO_TURN, ATTACK_LEAP); /* a leap goes through every step */
    step();
    CHECK_INT(BODY->mode, EROBO_TURN);
    until_mode(EROBO_LEAP);
}

TEST(his_head_turns_and_then_he)
{
    Angle most = 0, turn;

    begin_in(EROBO_TURN, ATTACK_BEAM);
    hero.pos.x = 0.0F;
    hero.pos.z = DECK_MIDDLE_Z - 60.0F; /* 90 degrees round, or a little less */
    hero.pos.x = -1.0F;
    until(2);
    CHECK_INT(BODY->ang.y, 0);
    CHECK_NEAR(-NECK->ang[1], 0x4000, 0x800);
    while (BODY->submode == 2) {
        turn = -NECK->ang[1];
        most = turn > most ? turn : most;
        step();
    }
    CHECK_INT(RECORD->motion.wanted == ACTION_TURN_AROUND, FALSE);
    until_mode(EROBO_BEAM);
    CHECK_INT(NECK->ang[1], 0);
    CHECK(angle_distance(BODY->ang.y, RECORD->target_angle) <= NJM_DEG_ANG(20));
}

TEST(from_behind_he_turns_round_whole)
{
    begin_in(EROBO_TURN, ATTACK_LEAP);
    hero.pos.x = 60.0F;
    hero.pos.z += 5.0F;
    until(3);
    CHECK_INT(RECORD->motion.wanted, ACTION_TURN_AROUND);
    CHECK(RECORD->turn_size >= NJM_DEG_ANG(90));
    until(4);
    CHECK_INT(BODY->ang.y & 0xffff, RECORD->target_angle & 0xffff);
    CHECK_INT(RECORD->motion.wanted, ACTION_SETTLE);
    step();
    CHECK_INT(BODY->mode, EROBO_LEAP);
}

TEST(to_spin_he_turns_to_the_middle_and_goes_there)
{
    begin_in(EROBO_DECIDE, ATTACK_SPIN);
    BODY->pos.x = -100.0F; /* the middle is behind him */
    until_mode(EROBO_TURN);
    CHECK_PTR(RECORD->target, &deck_middle);
    while (BODY->mode == EROBO_TURN) {
        CHECK(BODY->submode != 3); /* no turn around but at player 0 */
        step();
    }
    CHECK_INT(BODY->mode, EROBO_WALK);
    until_mode(EROBO_LEAP); /* once within 70 */
    CHECK_NEAR(BODY->pos.x, -68.75F, SPEED_MOST);
    CHECK_FLOAT(RECORD->speed, SPEED_MOST);
    until_mode(EROBO_DECIDE);
    CHECK_NEAR(BODY->pos.x, 0.0F, 6.0F); /* 70 at most, and none short */
}

TEST(back_in_the_middle_he_spins_at_once)
{
    begin_in(EROBO_DECIDE, ATTACK_SPIN);
    RECORD->target = (NJS_POINT3 *)&deck_middle; /* as after his leap there */
    BODY->pos.x = 4.9F;
    step();
    step();
    CHECK_INT(BODY->mode, EROBO_SPIN);
    begin_in(EROBO_DECIDE, ATTACK_SPIN);
    BODY->pos.x = 4.9F;
    step();
    step();
    CHECK_INT(BODY->mode, EROBO_TURN); /* it is player 0's distance yet */
    until_mode(EROBO_WALK);
    until_mode(EROBO_SPIN);
}

TEST(a_walk_ends_in_a_leap_or_a_spin)
{
    begin_in(EROBO_WALK, ATTACK_SPIN);
    RECORD->target = (NJS_POINT3 *)&deck_middle;
    BODY->pos.x = 14.0F; /* too near to leap, too far to spin */
    step();
    CHECK_LOG("sound 304;");
    step();
    CHECK_INT(BODY->mode, EROBO_WALK);
    CHECK_FLOAT(RECORD->speed, SPEED_GAIN);
    until_mode(EROBO_SPIN);
    CHECK_NEAR(BODY->pos.x, 5.0F, SPEED_MOST);
}

/* ---- the beam and the hand ----------------------------------------------- */

TEST(a_beam_that_finds_none_goes_off)
{
    begin_in(EROBO_BEAM, ATTACK_BEAM);
    until(2);
    CHECK_INT(beam, EROBO_BEAM_FIRE);
    CHECK_FLOAT(RECORD->motion.frame, 20.0F);
    whirls = 0;
    CHECK_INT(until(3), BEAM_STEPS);
    CHECK_INT(whirls, BEAM_STEPS);
    CHECK_INT(until(4), 1);
    CHECK_INT(beam, EROBO_BEAM_STOP);
    until_mode(EROBO_DECIDE);
    CHECK_LOG("");
    CHECK_INT(RECORD->choose, TRUE);
}

TEST(he_walks_on_as_he_fires_but_not_near)
{
    begin_in(EROBO_BEAM, ATTACK_BEAM);
    until(2);
    step();
    CHECK_FLOAT(RECORD->speed, 0.04F);
    CHECK_NEAR(RECORD->velocity.x, -0.04F, 1e-5F);
    hero.pos.x = BODY->pos.x - 49.0F;
    step();
    CHECK_FLOAT(RECORD->speed, 0.0F);
}

TEST(a_beam_that_locks_on_ends_in_a_throw)
{
    begin_in(EROBO_BEAM, ATTACK_BEAM);
    until(2);
    reached = TRUE;
    step();
    CHECK_LOG("marker;sound 306;");
    CHECK_INT(BODY->submode, 3);
    CHECK_INT(RECORD->timer, LOCKED_STEPS - 1);
    marker_at = BODY->pos;
    marker_at.x -= 60.0F; /* he walks some of it yet */
    CHECK_INT(until(4), 59);
    until_mode(EROBO_THROW);
    CHECK_LOG("wind up;");
    until(2);
    CHECK_LOG("");
    CHECK_PTR(RECORD->target, &RECORD->lock);
    CHECK(SHAPE(SHAPE_HAND0).flags & SHAPE_OFF);
    until(3);
    CHECK_LOG("lose;arms 1;");
    step();
    CHECK_INT(SHAPE(SHAPE_HAND0).flags & SHAPE_OFF, 0);
    CHECK_INT(SHAPE(SHAPE_HAND0).levels & SHAPE_ATTACK, SHAPE_ATTACK);
    until(5);
    CHECK_INT(RECORD->motion.wanted, ACTION_HAND_OUT);
    for (beams = 0; beams < 100; beams++) {
        step();
        CHECK_INT(BODY->submode, 5); /* till the hand is back */
    }
    arms = EROBO_ARMS_IDLE;
    step();
    CHECK(SHAPE(SHAPE_HAND0).flags & SHAPE_OFF);
    CHECK_INT(SHAPE(SHAPE_HAND0).levels & SHAPE_ATTACK, 0);
    until_mode(EROBO_DECIDE);
    CHECK_INT(RECORD->choose, TRUE);
    CHECK_PTR(RECORD->target, &RECORD->aim);
}

TEST(locked_on_near_him_he_leaps_instead)
{
    begin_in(EROBO_BEAM, ATTACK_BEAM);
    until(2);
    reached = TRUE;
    marker_at = BODY->pos;
    marker_at.x -= 19.0F;
    until_mode(EROBO_LEAP);
    CHECK_LOG("marker;sound 306;lose;");
}

TEST(a_late_lock_keeps_the_time_left)
{
    begin_in(EROBO_BEAM, ATTACK_BEAM);
    until(2);
    while (RECORD->timer > 10) {
        step();
    }
    reached = TRUE;
    step();
    CHECK_INT(RECORD->timer, 9);
    while (BODY->submode == 2) {
        step();
    }
    CHECK_INT(until(4), 9);
}

/* ---- the leap ------------------------------------------------------------ */

TEST(a_leap_lands_short_of_player_0)
{
    Float top = 0.0F;
    int steps;

    begin_in(EROBO_LEAP, ATTACK_LEAP);
    until(2);
    CHECK_LOG("sound 771;");
    CHECK_FLOAT(RECORD->lead, LEAP_LEAD);
    until(3);
    CHECK_INT(SHAPE(SHAPE_HAND0).flags & SHAPE_OFF, 0);
    CHECK_INT(SHAPE(SHAPE_HAND1).flags & SHAPE_OFF, 0);
    CHECK_INT(SHAPE(SHAPE_BODY).push & PUSH_PLAYERS, 0);
    CHECK_FLOAT(SHAPE(SHAPE_HAND1).center.y, RECORD->arm_ends[1].y);
    for (steps = 0; BODY->submode == 3; steps++) {
        top = BODY->pos.y > top ? BODY->pos.y : top;
        step();
    }
    CHECK_LOG("wave;sound 762;sound 710;");
    CHECK_NEAR(top - FLOOR_Y, 0.025F * 55.0F * 55.0F / 4.0F, 0.5F);
    /* twice the arc he meant, as move and fall both raise him */
    CHECK_NEAR(BODY->pos.x, -45.0F, 1.5F);
    CHECK_FLOAT(RECORD->velocity.x, 0.0F);
    CHECK(SHAPE(SHAPE_HAND0).flags & SHAPE_OFF);
    CHECK(SHAPE(SHAPE_BODY).push & PUSH_PLAYERS);
    until_mode(EROBO_DECIDE);
    CHECK_INT(RECORD->choose, TRUE);
    CHECK_FLOAT(RECORD->gravity, GRAVITY);
    CHECK_INT(RECORD->flags & EROBO_NO_BOUNCE, 0);
}

TEST(a_leap_leads_player_0_and_has_a_limit)
{
    begin_in(EROBO_LEAP, ATTACK_LEAP);
    hero.pos.x = -30.0F;
    hero_motion.speed.x = -1.0F;
    until(4);
    CHECK_NEAR(BODY->pos.x, -35.0F, 1.5F); /* 30 + 20 - 15 */
    begin_in(EROBO_LEAP, ATTACK_LEAP);
    hero.pos.x = -500.0F;
    until(4);
    CHECK_NEAR(BODY->pos.x, -55.0F, 1.5F); /* 70 - 15 */
    begin_in(EROBO_LEAP, ATTACK_LEAP);
    hero.pos.x = -1.0F;
    until(4);
    CHECK_NEAR(BODY->pos.x, 0.0F, 0.1F); /* 15 - 15: on the spot */
}

/* ---- the spin ------------------------------------------------------------ */

TEST(his_spin_grows_holds_and_dies)
{
    begin_in(EROBO_SPIN, ATTACK_SPIN);
    RECORD->speed = 0.25F;
    CHECK_INT(until(1), 3); /* he stops first */
    CHECK_LOG("camera 4;camera 4;camera 4;sparkles 1;");
    CHECK_INT(SHAPE(SHAPE_BODY).levels & SHAPE_ATTACK, SHAPE_ATTACK);
    CHECK_INT(RECORD->flags & EROBO_RECOILS, 0);
    until(2);
    CHECK_LOG("held 770;held 769;");
    until(3);
    CHECK_LOG("glow 1;arms 2;");
    CHECK_INT(zaps, 0);
    CHECK_INT(until(4), SPIN_STEPS);
    CHECK_INT(zaps, SPIN_STEPS);
    CHECK_INT(RECORD->spin, SPIN_MOST);
    CHECK_INT(until(5), 73); /* 509 by 7 */
    CHECK_INT(RECORD->spin, 0);
    CHECK_LOG("stop 770;sparkles 2;arms 3;");
    step();
    CHECK_INT(BODY->submode, 5); /* till the hands are home */
    arms = EROBO_ARMS_IDLE;
    step();
    CHECK_LOG("glow 3;stop 769;");
    CHECK_INT(SHAPE(SHAPE_BODY).levels & SHAPE_ATTACK, 0);
    until_mode(EROBO_DECIDE);
    CHECK_LOG("glow 3;sparkles 2;stop 770;camera 2;");
    CHECK_INT(RECORD->attack, ATTACK_BEAM);
    CHECK_INT(RECORD->choose, FALSE); /* the beam comes next */
}

TEST(a_shocked_spin_calls_his_hands_back)
{
    begin_in(EROBO_SPIN, ATTACK_SPIN);
    until(3);
    step();
    fight_log[0] = 0;
    hit_by(COLLISION_OBJECT);
    step();
    CHECK_INT(BODY->mode, EROBO_SHOCKED);
    CHECK_LOG("glow 3;arms 3;sparkles 2;stop 770;camera 2;");
}

/* ---- his hits ------------------------------------------------------------ */

TEST(a_hit_knocks_him_away_from_player_0)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    step();
    CHECK(RECORD->flags & EROBO_RECOILS);
    hit_by(COLLISION_PLAYER);
    step();
    CHECK_INT(BODY->mode, EROBO_KNOCKED);
    CHECK_INT(RECORD->flags & EROBO_RECOILS, 0);
    step();
    CHECK_LOG("lose;sound 762;sound 775;");
    CHECK_INT(RECORD->motion.wanted, ACTION_HIT_FRONT);
    step();
    CHECK_FLOAT(RECORD->velocity.x, KNOCK_SPEED); /* back, still facing */
    hit_by(COLLISION_PLAYER); /* no more till he decides again */
    step();
    CHECK_INT(BODY->mode, EROBO_KNOCKED);
    until_mode(EROBO_DECIDE);
    CHECK(BODY->pos.x > 20.0F);
    CHECK_FLOAT(RECORD->velocity.x, 0.0F);
    CHECK_FLOAT(RECORD->health, 3.0F);
}

TEST(a_hit_from_behind_throws_him_on)
{
    begin_in(EROBO_KNOCKED, ATTACK_NONE);
    hero.pos.x = 60.0F;
    step();
    CHECK_INT(RECORD->motion.wanted, ACTION_HIT_BEHIND);
    CHECK_INT((Uint16)(BODY->ang.y + 0x10) < 0x20, TRUE);
    step();
    CHECK_NEAR(RECORD->velocity.x, -KNOCK_SPEED, 1e-3F);
    until_mode(EROBO_DECIDE);
    CHECK(BODY->pos.x < -20.0F);
}

TEST(the_fence_shocks_him_open)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    BODY->pos.x = 100.0F;
    hit_by(COLLISION_OBJECT);
    step();
    CHECK_INT(BODY->mode, EROBO_SHOCKED);
    hit_by(COLLISION_OBJECT); /* and only once */
    step();
    CHECK_INT(BODY->mode, EROBO_SHOCKED);
    CHECK_LOG("glow 2;");
    CHECK_INT(until(2), SHOCK_STEPS);
    CHECK_INT(bolts, SHOCK_STEPS);
    CHECK_INT(whirls, SHOCK_STEPS);
    CHECK_LOG("glow 3;sound 765;");
    CHECK(RECORD->flags & EROBO_OPEN);
    CHECK_INT(SHAPE(SHAPE_WEAK_POINT).flags & SHAPE_OFF, 0);
    CHECK_INT(SHAPE(SHAPE_OPEN_BODY).flags & SHAPE_OFF, 0);
    CHECK(SHAPE(SHAPE_BODY).flags & SHAPE_OFF);
    CHECK_NEAR(RECORD->velocity.x, -SHOCK_SPEED, 1e-3F); /* to the middle */
    until(3);
    CHECK_INT(dust, 8 * 8);
    CHECK_INT(until(4), LIE_STEPS);
    until_mode(EROBO_DECIDE);
    CHECK_INT(RECORD->flags & EROBO_OPEN, 0);
    CHECK(SHAPE(SHAPE_WEAK_POINT).flags & SHAPE_OFF);
    CHECK_INT(SHAPE(SHAPE_BODY).flags & SHAPE_OFF, 0);
    CHECK_INT(RECORD->choose, TRUE);
}

TEST(a_hit_while_open_hurts)
{
    begin_in(EROBO_SHOCKED, ATTACK_NONE);
    until(3);
    fight_log[0] = 0;
    hit_by(COLLISION_PLAYER);
    step();
    CHECK_INT(BODY->mode, EROBO_HURT);
    step();
    CHECK_LOG("bomb 0.3;sound 767;");
    CHECK_FLOAT(RECORD->health, 2.0F);
    CHECK_FLOAT(life_gauge_health, 2.0F);
    until_mode(EROBO_LEAP);
    CHECK_INT(RECORD->leaps, 0);
    CHECK_INT(RECORD->choose, TRUE);
}

TEST(a_hit_more_only_knocks_him)
{
    begin_in(EROBO_HURT, ATTACK_NONE);
    RECORD->flags |= EROBO_RECOILS; /* since he last decided */
    step();
    hit_by(COLLISION_PLAYER);
    step();
    CHECK_INT(BODY->mode, EROBO_KNOCKED);
    CHECK_FLOAT(RECORD->health, 2.0F);
}

TEST(with_one_left_he_spins_soon)
{
    begin_in(EROBO_HURT, ATTACK_NONE);
    RECORD->health = 2.0F;
    until_mode(EROBO_LEAP);
    CHECK_INT(RECORD->leaps, 50);
}

/* ---- his end ------------------------------------------------------------- */

TEST(the_third_hurt_blows_him_up)
{
    int i;

    begin_in(EROBO_HURT, ATTACK_NONE);
    RECORD->health = 1.0F;
    step();
    CHECK_INT(BODY->mode, EROBO_DEFEAT);
    CHECK_FLOAT(RECORD->health, 0.0F);
    CHECK_LOG("bomb 0.3;sound 767;");
    step();
    CHECK_LOG("time off;");
    bolts = 0;
    for (i = 0; i < 100; i++) {
        step();
    }
    CHECK(beams > 10);
    CHECK_INT(bolts, beams);
    until(2);
    CHECK_LOG("pads off;explosion;camera 5;");
    CHECK(beams > 40); /* one each step at the last */
    CHECK_INT(until(3), 60);
    CHECK_LOG("debris;");
    CHECK(RECORD->flags & EROBO_HIDDEN);
    CHECK_INT(until(4), BREAK_LEFT);
    CHECK_INT(until(MODE_DONE), CLEAR_WAIT);
    CHECK_LOG("clear;pads on;");
    step();
    CHECK_LOG("pads on;");
}

/* ---- the rest ------------------------------------------------------------ */

TEST(tikal_helps_after_a_minute_of_a_retry)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    clock_minutes = 2;
    step();
    CHECK_LOG(""); /* not the first time */
    retries = 1;
    clock_minutes = 1;
    step();
    CHECK_LOG(""); /* over a minute, not at it */
    clock_minutes = 2;
    step();
    CHECK_LOG("hint 573;");
    step();
    CHECK_LOG("");
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    clock_minutes = 2;
    retries = 1;
    RECORD->health = 2.0F; /* player 0 knows by now */
    step();
    CHECK_LOG("");
    CHECK_INT(hint_given, TRUE);
}

TEST(player_0_falls_off_the_deck)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    hero.pos.y = FALL_Y + 0.1F;
    step();
    CHECK_INT(falls, 0);
    hero.pos.y = FALL_Y;
    step();
    CHECK_INT(falls, 1);
}

TEST(his_parts_ask_where_he_is)
{
    NJS_POINT3 pos;

    begin_in(EROBO_DECIDE, ATTACK_NONE);
    step();
    BODY->ang.y = 0x1234;
    CHECK_INT(erobo_get_heading(), 0x1234);
    erobo_get_arm_end(0, &pos);
    CHECK_FLOAT(pos.y, FLOOR_Y + NODE_ARM0_END);
    erobo_get_arm_end(1, &pos);
    CHECK_FLOAT(pos.y, FLOOR_Y + NODE_ARM1_END);
}

TEST(his_end_ends_his_parts)
{
    begin_in(EROBO_DECIDE, ATTACK_NONE);
    ROBO->destructor(ROBO);
    CHECK_LOG("beam off;hint off;");
    CHECK_INT(freed_motions, 1);
}
