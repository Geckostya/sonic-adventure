/* modules/b_e101_r/e101_mk2.c: E-101 mk2's choice of attack, his hover and
 * how he meets a shot, his leaps, warps, missiles, dashes and beams, his
 * hits and his end */
#include "check.h"

#include "b_e101_r/e101_mk2.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/playing.h"
#include "modules/b_chaos0/reckon.h"

#define ROBO (&children[0].task)
#define BODY CHILD(0)
#define RECORD ((struct e101_mk2 *)children[0].record.room)
#define SHAPE(n) children[0].shapes[n]
#define MIDDLE_Z (-385.89F)

/* ---- the disc's records: long enough for each frame he waits for --------- */

static NJS_MOTION motion_of_11 = {.nbFrame = 11};
static NJS_MOTION motion_of_51 = {.nbFrame = 51};
static NJS_MOTION motion_of_71 = {.nbFrame = 71};
static NJS_MOTION motion_of_101 = {.nbFrame = 101};
NJS_ACTION e101_mk2_hover_action = {NULL, &motion_of_11};
NJS_ACTION e101_mk2_swat1_action = {NULL, &motion_of_11};
NJS_ACTION e101_mk2_swat0_action = {NULL, &motion_of_11};
NJS_ACTION e101_mk2_defeat_action = {NULL, &motion_of_11};
NJS_ACTION e101_mk2_dash_end_action = {NULL, &motion_of_51};
NJS_ACTION e101_mk2_hurt_action = {NULL, &motion_of_71};
NJS_ACTION e101_mk2_hurt_dashing_action = {NULL, &motion_of_71};
NJS_ACTION e101_mk2_beam_action = {NULL, &motion_of_71};
NJS_ACTION e101_mk2_dash_action = {NULL, &motion_of_101};
static Uint8 models[0x10000];
Uint8 *e101_r_models = models;
Sint32 e101_mk2_missiles_flying;

/* ---- the fakes ----------------------------------------------------------- */

static NJS_MATRIX stack[16];
static struct lockon_target target;
static struct task lock, shot, hero_task, beam_task;
static struct task_work shot_body;
static struct task_motion shot_motion, hero_motion;
static PDS_PERIPHERAL pad;
static Angle camera_turn, camera_heading;
static Bool camera_wide;
static int clock_minutes, retries, falls, released, puffs, near_bolts, bursts,
    bombs, sparks, missiles, blur_draws, trail_draws;
static NJS_VECTOR missile_speeds[16];
static NJS_VECTOR beam_dir;
static Float beam_size;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    (void)y;
    CHECK_FLOAT(x, BODY->pos.x);
    CHECK_FLOAT(z, BODY->pos.z);
    say("sound %x;", se);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_INT(se, SE_BOSS_DASH);
    CHECK_INT(updates, 4);
    whirls++;
    return 0;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    task->motion = &target.motion;
    return &target;
}

struct task *lockon_get_shot(struct task *lockon)
{
    return lockon == &lock ? &shot : NULL;
}

void lockon_release(struct task *task)
{
    CHECK_PTR(task, ROBO);
    say("release;");
}

void lockon_release_hit(struct task *task)
{
    CHECK_PTR(task, ROBO);
    released++;
}

void e102_hit_create(NJS_POINT3 *pos, Float depth)
{
    CHECK_FLOAT(depth, -15.0F);
    say("hit %.0f;", pos->x);
}

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_task;
}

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

/* the deck, as high as he may hover at the least */
Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK_PTR(work, BODY);
    CHECK_FLOAT(scale, 4.0F);
    return MIN_HOVER_Y - HOVER_HEIGHT;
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

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(adjust, CAMERA_ADJUST_NONE);
    say("override %d;", mode - CAMERA_MODE_E101R);
}

void e101_r_camera_set_mode(int mode)
{
    say("camera %d;", mode);
}

void e101_r_camera_set_target_rise(Float rise)
{
    say("rise %.0f;", rise);
}

void e101_r_camera_set_wide(Bool wide)
{
    camera_wide = wide;
}

Angle e101_r_camera_get_turn(void)
{
    return camera_turn;
}

Angle e101_r_camera_get_heading(void)
{
    return camera_heading;
}

void e101_mk2_lightning_create(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &BODY->pos);
    say("lightning;");
}

void e101_mk2_lightning_near(NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(range, 10.0F);
    near_bolts++;
}

void e101_mk2_light_burst(NJS_POINT3 *pos, Float length)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(length, 80.0F);
    bursts++;
}

void e101_mk2_bomb_near(NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(range, 20.0F);
    bombs++;
}

void e101_mk2_thrust_puff(NJS_POINT3 *pos, NJS_VECTOR *dir)
{
    CHECK_PTR(pos, &RECORD->thrust_pos);
    CHECK_PTR(dir, &RECORD->thrust_dir);
    puffs++;
}

void e101_mk2_beam_sparks(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &RECORD->cannon);
    sparks++;
}

void e101_mk2_swat_sparks(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &shot_body.pos);
    say("swat;");
}

void e101_mk2_jets_create(NJS_POINT3 *pos, NJS_VECTOR *dirs)
{
    CHECK_PTR(pos, RECORD->jets);
    CHECK_PTR(dirs, RECORD->jet_dirs);
    say("jets;");
}

void e101_mk2_jets_destroy(void)
{
    say("jets off;");
}

void e101_mk2_jets_set_state(int state)
{
    say("jets %d;", state);
}

void e101_mk2_glow_show(Bool on)
{
    say("glow %d;", on);
}

void e101_mk2_missiles_explode(void)
{
    say("explode;");
}

void e101_mk2_missile_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Angle ang)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_INT(ang, BODY->ang.y);
    CHECK(missiles < 16);
    missile_speeds[missiles++] = *speed;
}

struct task *e101_mk2_beam_create(NJS_POINT3 *origin)
{
    CHECK_PTR(origin, &RECORD->cannon);
    say("beam;");
    return &beam_task;
}

void e101_mk2_beam_set_state(struct task *task, int state)
{
    CHECK_PTR(task, &beam_task);
    say("beam %d;", state);
}

void e101_mk2_beam_aim(struct task *task, NJS_VECTOR *dir, Float size)
{
    CHECK_PTR(task, &beam_task);
    beam_dir = *dir;
    beam_size = size;
}

/* a copy more a step up to 6, and a copy less without the flag */
void e101_mk2_trail_grow(struct e101_mk2 *record, Sint32 flag, Sint32 *copies)
{
    if (record->flags & flag) {
        *copies += *copies < 6;
    } else {
        *copies -= *copies > 0;
    }
}

void e101_mk2_afterimage_create(struct e101_mk2 *record, NJS_ACTION *action)
{
    CHECK_PTR(record, RECORD);
    CHECK(action != NULL);
    say("afterimage;");
}

void e101_mk2_blur_draw(struct e101_mk2 *record, NJS_ACTION *action)
{
    CHECK(record->blur_copies > 0);
    CHECK(action != NULL);
    blur_draws++;
}

void e101_mk2_trail_draw(struct e101_mk2 *record, int arm, int color)
{
    CHECK_INT(color, record->trail_color);
    CHECK(record->trail_copies[arm] > 0);
    trail_draws++;
}

/* ---- the fight ----------------------------------------------------------- */

static void step(void)
{
    ROBO->step(ROBO);
    BODY->flags &= ~COLLISION_DAMAGED;
}

static int until_mode(int mode)
{
    int steps = 0;

    while (BODY->mode != mode) {
        step();
        CHECK(++steps < 5000);
    }
    return steps;
}

static int until(int submode)
{
    int steps = 0;

    while (BODY->submode != submode) {
        step();
        CHECK(++steps < 5000);
    }
    return steps;
}

static void begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&target, 0, sizeof target);
    memset(&shot_body, 0, sizeof shot_body);
    memset(&shot_motion, 0, sizeof shot_motion);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&pad, 0, sizeof pad);
    shot.work = &shot_body;
    shot.motion = &shot_motion;
    hero_task.work = &hero;
    player_motion[0] = &hero_motion;
    per_info[0] = &pad;
    camera_turn = camera_heading = 0;
    clock_minutes = retries = falls = released = puffs = near_bolts = 0;
    bursts = bombs = sparks = missiles = blur_draws = trail_draws = 0;
    freed_motions = 0;
    e101_mk2_missiles_flying = 0;
    hint_done = FALSE;
    camera_swing_done = 0;
    hero.pos.x = -60.0F; /* ahead of him, as he faces at first */
    hero.pos.y = 752.09F;
    hero.pos.z = MIDDLE_Z;
    e101_mk2_create();
    CHECK_LOG("name 240 120;");
}

/* begun, with units of health, and mode's first step not yet run */
static void begin_in(int mode, int units)
{
    begin();
    camera_swing_done = 1;
    until_mode(E101_MK2_HOVER);
    step();
    BODY->pos.x = 0.0F;
    BODY->pos.z = MIDDLE_Z;
    RECORD->velocity.x = RECORD->velocity.z = 0.0F;
    RECORD->health = units;
    RECORD->health_units = units;
    e101_mk2_set_missiles(ROBO);
    RECORD->missile_chance = 0.0F;
    BODY->mode = mode;
    BODY->submode = 0;
    RECORD->next_mode = mode;
    fight_log[0] = 0;
    released = whirls = 0;
}

static void shoot_at_him(Float x, Float z)
{
    target.lockon = &lock;
    shot_body.pos = BODY->pos;
    shot_body.pos.x += x;
    shot_body.pos.z += z;
}

TEST(no_task_makes_no_boss)
{
    fight_begin();
    children_begin();
    no_tasks = TRUE;
    e101_mk2_create();
    CHECK_LOG("");
    CHECK_INT(records, 0);
}

TEST(his_intro_waits_for_the_camera)
{
    int i;

    begin();
    step();
    CHECK_LOG("time off;pads off;override -3;jets;");
    CHECK_FLOAT(BODY->pos.y, MIN_HOVER_Y);
    for (i = 0; i < 10; i++) {
        step();
        CHECK_LOG("time off;pads off;");
    }
    hero.pos.z += 100.0F;
    step();
    CHECK_INT(BODY->ang.y, 0); /* he keeps still */
    camera_swing_done = 1;
    fight_log[0] = 0;
    step();
    CHECK_LOG("time off;pads off;time on;pads on;gauge 4;override 0;camera 0;");
    CHECK_INT(BODY->mode, E101_MK2_HOVER);
    CHECK_FLOAT(life_gauge_health, 4.0F);
    CHECK_INT(RECORD->flags & E101_MK2_STILL, 0);
}

/* ---- his choice ---------------------------------------------------------- */

TEST(his_attacks_go_by_his_health)
{
    static const int rows[5][8] = {
        {0},
        {E101_MK2_LEAP, E101_MK2_WARP, E101_MK2_BEAMS, E101_MK2_LEAP,
         E101_MK2_MISSILES, E101_MK2_LEAP, E101_MK2_DASH, E101_MK2_HOVER},
        {E101_MK2_LEAP, E101_MK2_MISSILES, E101_MK2_WARP, E101_MK2_BEAM,
         E101_MK2_LEAP, E101_MK2_DASH, E101_MK2_HOVER},
        {E101_MK2_LEAP, E101_MK2_MISSILES, E101_MK2_DASH, E101_MK2_HOVER},
        {E101_MK2_LEAP, E101_MK2_DASH, E101_MK2_HOVER},
    };
    int units, i;

    for (units = 1; units <= 4; units++) {
        begin_in(E101_MK2_PAUSE, units);
        for (i = 0; RECORD->next_mode != E101_MK2_HOVER; i++) {
            e101_mk2_next_attack(ROBO);
            CHECK_INT(RECORD->next_mode, rows[units][i]);
        }
        CHECK_INT(RECORD->attack_index, 0); /* and round again */
        CHECK_FLOAT(RECORD->damage, (4 - units) * 30.0F);
    }
}

TEST(his_missiles_go_by_his_health)
{
    begin_in(E101_MK2_PAUSE, 4);
    e101_mk2_set_missiles(ROBO);
    CHECK_FLOAT(RECORD->missile_chance, 0.0F);
    RECORD->health_units = 3;
    e101_mk2_set_missiles(ROBO);
    CHECK_FLOAT(RECORD->missile_chance, 0.5F);
    CHECK_INT(RECORD->missiles, 4);
    RECORD->health_units = 1;
    e101_mk2_set_missiles(ROBO);
    CHECK_FLOAT(RECORD->missile_chance, 0.8F);
    CHECK_INT(RECORD->missiles, 8);
}

/* ---- his hover ----------------------------------------------------------- */

TEST(he_hovers_200_steps_and_attacks)
{
    begin_in(E101_MK2_HOVER, 4);
    CHECK_INT(until_mode(E101_MK2_LEAP), 1 + ATTACK_WAIT);
    CHECK_INT(RECORD->attack_index, 1);
}

TEST(he_may_fire_missiles_first)
{
    begin_in(E101_MK2_HOVER, 3);
    RECORD->missile_chance = 0.5F;
    until_mode(E101_MK2_MISSILES);
    CHECK_FLOAT(RECORD->missile_chance, 0.4F); /* less each time */
    CHECK_INT(RECORD->attack_index, 0);
}

TEST(he_keeps_100_from_player_0)
{
    Float x, z;
    int i;

    begin_in(E101_MK2_HOVER, 4);
    for (i = 0; i < 190; i++) {
        step();
        RECORD->hover_steps = 0;
    }
    for (i = 0; i < 1000; i++) {
        step();
        RECORD->hover_steps = 0;
        x = BODY->pos.x - hero.pos.x;
        z = BODY->pos.z - hero.pos.z;
        CHECK(njSqrt((x * x) + (z * z)) < 130.0F);
        CHECK(njSqrt((x * x) + (z * z)) > 60.0F);
        CHECK_FLOAT(BODY->pos.y, MIN_HOVER_Y);
    }
}

TEST(he_goes_round_faster_with_a_fast_player)
{
    begin_in(E101_MK2_PAUSE, 4);
    RECORD->orbit = 0;
    RECORD->orbit_aim = NJM_DEG_ANG(45);
    RECORD->orbit_turn = 5;
    orbit_step(ROBO);
    CHECK_INT(RECORD->orbit, 5); /* near enough: as he went */
    RECORD->orbit = 0;
    RECORD->orbit_aim = 0x4000;
    RECORD->player_speed = 0.0F;
    orbit_step(ROBO);
    CHECK_INT(RECORD->orbit, NJM_DEG_ANG(0.1));
    RECORD->orbit = 0;
    RECORD->orbit_aim = 0xc000;
    RECORD->player_speed = 4.0F;
    orbit_step(ROBO);
    CHECK_INT(RECORD->orbit, -455);
    CHECK_NEAR(RECORD->target.x, hero.pos.x + 100.0F, 0.2F);
    CHECK_NEAR(RECORD->target.z, hero.pos.z - 4.36F, 0.01F);
}

/* ---- a shot at him ------------------------------------------------------- */

TEST(he_dodges_a_shot_as_it_comes_near)
{
    begin_in(E101_MK2_HOVER, 4);
    roll_all(0.49F);
    step();
    shoot_at_him(-200.0F, 0.0F);
    step();
    CHECK_INT(BODY->submode, 2);
    CHECK_INT(SHAPE(0).levels & SHAPE_GUARD, SHAPE_GUARD);
    shoot_at_him(-31.0F, 0.0F);
    step();
    CHECK_INT(BODY->mode, E101_MK2_HOVER);
    shoot_at_him(-29.0F, 0.0F);
    step();
    CHECK_INT(BODY->mode, E101_MK2_LEAP);
    CHECK(RECORD->flags & E101_MK2_DODGED);
    target.lockon = NULL;
    RECORD->attack_index = 1;
    until_mode(E101_MK2_HOVER); /* a dodge starts no attack */
    CHECK_INT(RECORD->attack_index, 0);
    until_mode(E101_MK2_LEAP); /* his next is his row's first */
    CHECK_INT(RECORD->flags & E101_MK2_DODGED, 0);
}

TEST(a_shot_gone_he_leaps_all_the_same)
{
    begin_in(E101_MK2_HOVER, 4);
    roll_all(0.49F);
    step();
    shoot_at_him(-200.0F, 0.0F);
    step();
    target.lockon = NULL;
    step();
    CHECK_INT(BODY->mode, E101_MK2_LEAP);
}

TEST(he_swats_a_shot_back_with_the_nearer_arm)
{
    int side;

    for (side = 0; side < 2; side++) {
        begin_in(E101_MK2_HOVER, 4);
        step();
        shoot_at_him(-200.0F, 0.0F);
        step();
        CHECK_INT(BODY->mode, E101_MK2_SWAT);
        step();
        step();
        CHECK_INT(BODY->submode, 1);
        shoot_at_him(-90.0F, side ? 20.0F : -20.0F);
        step();
        CHECK_INT(RECORD->motion.wanted,
                  side ? ACTION_SWAT_ARM1 : ACTION_SWAT_ARM0);
        CHECK_INT(RECORD->flags & (E101_MK2_TRAIL_ARM0 | E101_MK2_TRAIL_ARM1),
                  side ? E101_MK2_TRAIL_ARM1 : E101_MK2_TRAIL_ARM0);
        until(3); /* once the hover has blended in */
        CHECK_INT(RECORD->trail_color, 2);
        shoot_at_him(-3.0F, 0.0F);
        shot_body.pos.y -= 4.0F;
        shot_body.pos.x = -3.0F + BODY->pos.x;
        step();
        CHECK_LOG("swat;sound 208;");
        CHECK_NEAR(njScalor(&shot_motion.speed), 8.0F, 1e-3F);
        CHECK(shot_motion.speed.y > 6.0F); /* up, though it came from under */
        CHECK(shot_motion.speed.x < 0.0F);
        CHECK_INT(released, 1);
        target.lockon = NULL;
        BODY->flags |= COLLISION_DAMAGED;
        step(); /* no hit counts as he swats */
        CHECK_INT(released, 1);
        until_mode(E101_MK2_HOVER);
        CHECK_INT(RECORD->flags & (E101_MK2_TRAIL_ARM0 | E101_MK2_TRAIL_ARM1),
                  0);
        CHECK(RECORD->hover_steps > 10); /* he waits no longer for it */
    }
}

/* ---- his leaps and warps ------------------------------------------------- */

TEST(he_leaps_across_the_middle_from_player_0)
{
    begin_in(E101_MK2_LEAP, 4);
    until(2);
    CHECK_LOG("sound 206;jets 1;");
    CHECK_FLOAT(RECORD->destination.x, 140.0F);
    CHECK_FLOAT(RECORD->destination.z, MIDDLE_Z);
    CHECK_NEAR(BODY->pos.x, 130.0F, 1.0F);
    CHECK(released > 30); /* locked on by none on the way */
    CHECK(SHAPE(1).flags & SHAPE_OFF);
    CHECK(blur_draws > 30);
    RECORD->attack_index = 1;
    CHECK_INT(until_mode(E101_MK2_DASH), 6); /* the blur's 6 copies go */
    CHECK_LOG("jets 2;");
    CHECK_INT(SHAPE(1).flags & SHAPE_OFF, 0);
    hero.pos.x = floor_middle.x; /* and from the middle, along x */
    hero.pos.z = floor_middle.z;
    set_leap_destination(ROBO);
    CHECK_FLOAT(RECORD->destination.x, 140.0F);
}

TEST(he_warps_far_behind_and_above)
{
    begin_in(E101_MK2_WARP, 2);
    camera_heading = 0x4000;
    until(2);
    CHECK_LOG("sound 206;afterimage;camera 1;");
    CHECK_NEAR(BODY->pos.x, 0.0F, 0.01F);
    CHECK_NEAR(BODY->pos.z, MIDDLE_Z - 380.0F, 0.01F);
    CHECK_FLOAT(BODY->pos.y, 752.09F + 180.0F);
    CHECK_INT(RECORD->flags & (E101_MK2_BLUR | E101_MK2_WARPING), 0);
    RECORD->attack_index = 3;
    CHECK_INT(until_mode(E101_MK2_BEAM), 40);
    CHECK_FLOAT(BODY->pos.y, 752.09F + 180.0F); /* he stays up there */
    step();
    CHECK_FLOAT(BODY->pos.y, 752.09F + 180.0F);
}

/* ---- his missiles -------------------------------------------------------- */

TEST(his_missiles_fan_out_10_steps_apart)
{
    int i;

    begin_in(E101_MK2_MISSILES, 3);
    camera_turn = NJM_DEG_ANG(31);
    for (i = 0; i < 20; i++) {
        step(); /* till the camera is round */
    }
    CHECK_INT(BODY->submode, 1);
    camera_turn = NJM_DEG_ANG(30);
    step();
    CHECK_LOG("camera 2;rise 10;");
    RECORD->attack_index = 2;
    for (i = 0; i < 40; i++) {
        CHECK_INT(missiles, (i + 9) / 10);
        step();
    }
    CHECK_LOG("sound 1fe;sound 1fe;sound 1fe;sound 1fe;camera 0;rise 0;");
    CHECK_INT(BODY->mode, E101_MK2_DASH);
    for (i = 0; i < 4; i++) {
        CHECK_NEAR(missile_speeds[i].y,
                   3.0F * njSin(NJM_DEG_ANG(30.0F + (30.0F * i))), 0.01F);
        CHECK_NEAR(njScalor(&missile_speeds[i]), 3.0F, 0.01F);
    }
    CHECK(missile_speeds[0].z > 2.0F);
    CHECK_NEAR(missile_speeds[3].z, -1.5F, 0.01F); /* over to the other side */
}

TEST(a_shot_stops_his_missiles)
{
    begin_in(E101_MK2_MISSILES, 3);
    until(2);
    shoot_at_him(-200.0F, 0.0F);
    step();
    CHECK_INT(BODY->mode, E101_MK2_HOVER);
    CHECK_INT(missiles, 1);
    e101_mk2_missiles_flying = 1;
    step();
    CHECK_INT(camera_wide, TRUE);
    e101_mk2_missiles_flying = 0;
    step();
    CHECK_INT(camera_wide, FALSE);
}

/* ---- his dash ------------------------------------------------------------ */

TEST(he_dashes_at_player_0_and_past)
{
    begin_in(E101_MK2_DASH, 4);
    hero.pos.x = -170.0F;
    camera_turn = NJM_DEG_ANG(40);
    step();
    CHECK_LOG("camera 2;glow 1;sound 207;");
    CHECK_INT(SHAPE(2).levels & SHAPE_ATTACK, SHAPE_ATTACK);
    step();
    CHECK_INT(BODY->submode, 1);
    camera_turn = 0;
    until(3);
    CHECK_INT(SHAPE(1).push & PUSH_PLAYERS, 0);
    CHECK_FLOAT(RECORD->lead, 5.0F);
    until(4);
    CHECK_LOG("camera 3;jets 1;");
    CHECK_NEAR(RECORD->move_speed, -170.0F / DASH_STEPS, 0.3F);
    until(5);
    CHECK_LOG("glow 0;camera 4;");
    CHECK(RECORD->flags & E101_MK2_THRUST);
    CHECK_INT(RECORD->flags & E101_MK2_GUARDED, 0); /* he can be hit */
    CHECK_NEAR(BODY->pos.x, -5.0F * 24.0F, 10.0F);
    puffs = 0;
    CHECK_INT(until(6), 60);
    CHECK_INT(puffs, 2 * 59);
    CHECK_LOG("jets 2;");
    CHECK(BODY->pos.x < -180.0F);
    until(8);
    CHECK_FLOAT(RECORD->velocity.x, 0.0F);
    RECORD->attack_index = 2;
    until_mode(E101_MK2_HOVER);
    CHECK_LOG("jets 2;camera 0;glow 0;");
    CHECK(RECORD->flags & E101_MK2_GUARDED);
    CHECK(SHAPE(1).push & PUSH_PLAYERS);
    CHECK_INT(SHAPE(2).levels & SHAPE_ATTACK, 0);
}

TEST(his_glow_swats_shots_away)
{
    begin_in(E101_MK2_DASH, 4);
    step();
    fight_log[0] = 0;
    shoot_at_him(-36.0F, 0.0F);
    step();
    CHECK_LOG("");
    shoot_at_him(-34.0F, 0.0F);
    step();
    CHECK_LOG("swat;sound 208;");
    until(5);
    fight_log[0] = 0;
    shoot_at_him(-5.0F, 0.0F);
    step();
    CHECK_LOG(""); /* no more once it is gone */
}

/* ---- his beams ----------------------------------------------------------- */

TEST(his_one_beam_grows_with_his_damage)
{
    begin_in(E101_MK2_BEAM, 2);
    RECORD->damage = 60.0F;
    CHECK_INT(until(2), 40 - 0);
    CHECK_LOG("camera 5;");
    until(4);
    CHECK_LOG("beam;beam 1;");
    CHECK_FLOAT(RECORD->wobble, 5.0F);
    CHECK_INT(RECORD->wobble_step.x, WOBBLE_CHARGE);
    CHECK_INT(RECORD->wobble_step.z, WOBBLE_STEP); /* his roll's never does */
    until(5);
    CHECK_INT(until(6), 60); /* frozen by his damage */
    CHECK(whirls >= 60);
    until(7);
    CHECK_LOG("beam 2;");
    CHECK_FLOAT(beam_size, 100.0F);
    CHECK(RECORD->flags & E101_MK2_STILL);
    CHECK_INT(RECORD->wobble_step.x, WOBBLE_STEP);
    until(9);
    RECORD->attack_index = 6;
    CHECK_INT(until_mode(E101_MK2_HOVER), 120);
    CHECK_LOG("camera 0;camera 0;");
    CHECK_INT(
        RECORD->flags & (E101_MK2_STILL | E101_MK2_LEADS | E101_MK2_FROZEN), 0);
}

TEST(his_beam_goes_at_player_0)
{
    begin_in(E101_MK2_BEAM, 4);
    until(7);
    CHECK_NEAR(beam_dir.x, -60.0F / njSqrt(3600.0F + (50.0F * 50.0F)), 0.05F);
    CHECK_NEAR(beam_dir.z, 0.0F, 0.02F);
    CHECK_NEAR(njScalor(&beam_dir), 1.0F, 1e-3F);
    CHECK_NEAR(RECORD->cannon.y,
               BODY->pos.y + ((NODE_ARM0_HAND + NODE_ARM1_HAND) * 0.5F) - 15.0F,
               2.0F);
}

TEST(with_one_left_he_fires_seven)
{
    int shots = 0, submode;

    begin_in(E101_MK2_BEAMS, 1);
    RECORD->damage = 90.0F;
    while (BODY->mode == E101_MK2_BEAMS && BODY->submode != 8) {
        submode = BODY->submode;
        step();
        if (submode == 6 && BODY->submode == 7) {
            shots++;
            CHECK_FLOAT(beam_size, shots < 7 ? 60.0F : 130.0F);
        }
        CHECK(BODY->submode >= 0);
    }
    CHECK_INT(shots, 7);
}

/* ---- his hits ------------------------------------------------------------ */

static void hit(void)
{
    BODY->flags |= COLLISION_DAMAGED;
}

TEST(guarded_a_hit_only_frees_the_lock)
{
    begin_in(E101_MK2_HOVER, 4);
    step();
    hit();
    step();
    CHECK_INT(released, 1);
    CHECK_FLOAT(RECORD->health, 4.0F);
    BODY->mode = E101_MK2_DASH; /* and as he dashes not even that */
    RECORD->next_mode = E101_MK2_DASH;
    BODY->submode = 0;
    hit();
    step();
    CHECK_INT(released, 1);
}

TEST(hit_after_a_dash_he_reels)
{
    begin_in(E101_MK2_DASH, 4);
    until(5);
    fight_log[0] = 0;
    target.lockon = &lock;
    shot_body.pos.x = 77.0F;
    hit();
    step();
    CHECK_LOG("release;hit 77;jets 2;camera 0;glow 0;");
    CHECK_FLOAT(RECORD->health, 3.0F);
    CHECK_INT(RECORD->health_units, 3);
    CHECK_FLOAT(life_gauge_health, 3.0F);
    CHECK_INT(BODY->mode, E101_MK2_HURT);
    target.lockon = NULL;
    RECORD->attack_index = 2;
    step();
    CHECK_LOG("sound 200;sound 201;lightning;");
    CHECK_INT(RECORD->motion.wanted, ACTION_HURT_DASHING); /* ever */
    CHECK_INT(RECORD->missiles, 4);
    CHECK(RECORD->flags & E101_MK2_STILL);
    hit();
    step();
    CHECK_FLOAT(RECORD->health, 3.0F);
    CHECK_NEAR(until_mode(E101_MK2_HOVER), 128, 3); /* half a frame a step */
    CHECK_INT(RECORD->attack_index, 0);
    CHECK_INT(RECORD->flags & E101_MK2_STILL, 0);
}

TEST(with_one_left_he_crackles)
{
    int i, bolts = 0;

    begin_in(E101_MK2_PAUSE, 1);
    RECORD->steps = 0;
    for (i = 0; i < 900; i++) {
        step();
        bolts += fight_log[0] != 0;
        fight_log[0] = 0;
    }
    CHECK_INT(bolts, 10);
    roll_all(0.61F);
    for (i = 0; i < 180; i++) {
        step();
    }
    CHECK_LOG("");
}

/* ---- his end ------------------------------------------------------------- */

TEST(the_last_hit_ends_the_fight)
{
    int i;

    begin_in(E101_MK2_DASH, 1);
    until(5);
    fight_log[0] = 0;
    roll_all(0.61F);
    hit();
    step();
    CHECK_INT(BODY->mode, E101_MK2_DEFEAT);
    CHECK_FLOAT(RECORD->health, 0.0F);
    fight_log[0] = 0;
    step();
    CHECK_LOG("camera 2;explode;time off;");
    CHECK_INT(until(2), 200);
    fight_log[0] = 0;
    for (i = 0; i < 100; i++) {
        step();
    }
    CHECK_INT(near_bolts, 25);
    CHECK(bursts > 3);
    CHECK_INT(bombs, bursts);
    CHECK_NEAR(RECORD->velocity.x, 0.11F, 0.06F); /* he drifts */
    until(3);
    bursts = near_bolts = 0;
    fight_log[0] = 0;
    CHECK_INT(until(4), 180);
    CHECK(bursts > 20);
    CHECK_INT(near_bolts, 180);
    fight_log[0] = 0;
    CHECK_INT(until(5), 200);
    CHECK_LOG("sound 201;sound 201;sound 201;");
    CHECK_INT(RECORD->flags & E101_MK2_BLUR, 0);
    step();
    CHECK_LOG("clear;pads on;");
}

/* ---- how he sways -------------------------------------------------------- */

TEST(he_leans_as_he_moves)
{
    int i;

    begin_in(E101_MK2_PAUSE, 4);
    RECORD->flags |= E101_MK2_TILTS;
    RECORD->wobble = 0.0F;
    RECORD->velocity.x = 9.0F;
    RECORD->velocity.z = -9.0F;
    for (i = 0; i < 200; i++) {
        tilt_step(ROBO);
    }
    CHECK_NEAR(RECORD->roll, -TILT_MOST, 0x10);
    CHECK_NEAR(RECORD->pitch, -TILT_MOST, 0x10);
    RECORD->velocity.x = -1.5F;
    RECORD->velocity.z = 3.0F;
    for (i = 0; i < 200; i++) {
        tilt_step(ROBO);
    }
    CHECK_NEAR(RECORD->roll, TILT_MOST / 2, 0x10);
    CHECK_NEAR(RECORD->pitch, TILT_MOST, 0x10);
    RECORD->flags &= ~E101_MK2_TILTS;
    for (i = 0; i < 200; i++) {
        tilt_step(ROBO);
    }
    CHECK_NEAR(RECORD->roll, 0, 0x10);
}

TEST(he_bobs_for_ever)
{
    Float most = 0.0F, least = 0.0F;
    int i;

    begin_in(E101_MK2_PAUSE, 4);
    RECORD->bob = 0.0F;
    RECORD->bob_speed = 5.0F; /* as after a leap from high up */
    RECORD->bob_damping = 0.115F;
    for (i = 0; i < 300; i++) {
        bob_step(ROBO);
    }
    for (i = 0; i < 1000; i++) {
        bob_step(ROBO);
        most = RECORD->bob > most ? RECORD->bob : most;
        least = RECORD->bob < least ? RECORD->bob : least;
    }
    CHECK_NEAR(most, 1.0F, 0.15F);
    CHECK_NEAR(least, -1.0F, 0.15F);
}

TEST(his_turn_springs_to_its_aim)
{
    Angle ang = 0, speed = 0, last;
    int i;

    for (i = 0; i < 300; i++) {
        last = ang;
        turn_spring(0x4000, &ang, &speed, TURN_SPRING_MOST, 0.06F, 0.85F);
        CHECK(ang - last <= TURN_SPRING_MOST);
    }
    CHECK_INT(ang, 0x4000);
    CHECK_INT(speed, 0);
}

/* ---- the rest ------------------------------------------------------------ */

TEST(tikal_helps_after_a_minute_of_a_retry)
{
    begin_in(E101_MK2_PAUSE, 4);
    clock_minutes = 2;
    step();
    CHECK_LOG("");
    retries = 1;
    clock_minutes = 1;
    step();
    CHECK_LOG("");
    clock_minutes = 2;
    step();
    step();
    CHECK_LOG("hint 822;");
    begin_in(E101_MK2_PAUSE, 3);
    clock_minutes = 2;
    retries = 1;
    step();
    CHECK_LOG("");
}

TEST(pad_0_ends_the_pause)
{
    begin_in(E101_MK2_PAUSE, 4);
    step();
    CHECK_INT(BODY->mode, E101_MK2_PAUSE);
    pad.press = PDD_DGT_TB;
    step();
    CHECK_INT(BODY->mode, E101_MK2_HOVER);
    CHECK_LOG("override 0;override 0;");
}

TEST(player_0_falls_off_the_deck)
{
    begin_in(E101_MK2_PAUSE, 4);
    hero.pos.y = FALL_Y;
    step();
    CHECK_INT(falls, 1);
}

TEST(his_end_ends_his_parts)
{
    begin_in(E101_MK2_PAUSE, 4);
    ROBO->destructor(ROBO);
    CHECK_LOG("jets off;hint off;");
    CHECK_INT(freed_motions, 1);
}
