/* modules/b_e101/boss.c: E-101's intro, his waits, jumps, flights and
 * landings, his missile, his hits and his end */
#include "check.h"

#include "b_e101/boss.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/playing.h"

#define ROBO (&children[0].task)
#define BODY CHILD(0)
#define RECORD ((struct boss *)children[0].record.room)

/* ---- the disc's records -------------------------------------------------- */

static NJS_MOTION motion_of_11 = {.nbFrame = 11};
static NJS_MOTION motion_of_41 = {.nbFrame = 41};
#define ACTION(name) NJS_ACTION name = {NULL, &motion_of_11}
ACTION(stand_action);
ACTION(jump_action);
ACTION(fall_action);
ACTION(land_action);
ACTION(fly_action);
ACTION(action_6);
ACTION(hurt_action);
ACTION(defeat_action);
NJS_ACTION shoot_action = {NULL, &motion_of_41};
static NJS_MATERIAL flame_material;
static NJS_MODEL flame_model = {.mats = &flame_material};
NJS_OBJECT e102_flame[1] = {{.model = &flame_model}};
int e101_missile_count;

/* ---- the fakes ----------------------------------------------------------- */

static NJS_MATRIX stack[16];
static struct lockon_target target;
static struct task shot;
static struct task_work shot_body;
static struct task_motion shot_motion;
static Bool shot_down, walled;
static Float floor_y;
static NJS_VECTOR wall_push, missile_way;
static NJS_POINT3 hit_at;
static int falls, puffs, sparks, hovers, released, flames;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_FLOAT(x, BODY->pos.x);
    CHECK_FLOAT(y, BODY->pos.y);
    CHECK_FLOAT(z, BODY->pos.z);
    say("sound %x;", se);
    return 0;
}

Bool e100_push_from_walls(NJS_POINT3 *pos, Float margin, Float *floor,
                          NJS_VECTOR *push)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(margin, 5.0F);
    *floor = floor_y;
    *push = wall_push;
    return walled;
}

void e100_hover_dust(struct task_work *work, Float floor)
{
    CHECK_PTR(work, BODY);
    CHECK(floor >= 0.0F);
    hovers++;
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
    CHECK_PTR(lockon, target.lockon);
    return shot_down ? &shot : NULL;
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
    hit_at = *pos;
    say("hit;");
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    CHECK(pos != NULL);
    CHECK_FLOAT(size, 1.0F);
    sparks++;
}

void dust_create_from(struct dust_params *params)
{
    CHECK_PTR(params, &smoke_params);
    puffs++;
}

void e101_missile_create(NJS_POINT3 *pos, NJS_VECTOR *dir,
                         struct collision_work *source)
{
    CHECK_PTR(pos, &RECORD->muzzle_pos[1]);
    CHECK_PTR(source, &children[0].collision);
    missile_way = *dir;
    e101_missile_count++;
    say("missile;");
}

void e101_camera_hold_start(NJS_POINT3 *at, NJS_POINT3 *pos)
{
    CHECK_PTR(at, &BODY->pos);
    CHECK_PTR(pos, &camera_pos);
    say("camera;");
}

void camera_start_swing(struct task_work *work, Float height, Float distance,
                        int swing_steps)
{
    CHECK_PTR(work, BODY);
    CHECK_FLOAT(height, 0.0F);
    CHECK_FLOAT(distance, 30.0F);
    CHECK_INT(swing_steps, 240);
    say("swing;");
}

void boss_name_create(const char *text, int x, int y, int delay)
{
    CHECK_PTR(text, boss_title);
    CHECK_INT(x, -1);
    say("name %d %d;", y, delay);
}

void life_gauge_create(int x, int y, int units)
{
    CHECK_INT(x, 0);
    CHECK_INT(y, 0);
    say("gauge %d;", units);
}

void stream_request_music(int music)
{
    CHECK_INT(music, MUSIC_BOSSTRGT);
    say("music;");
}

void time_stop(void)
{
    say("time off;");
}

void time_start(void)
{
    say("time on;");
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

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, &_unit_matrix_);
    CHECK(action != NULL);
    CHECK(frame >= 0.0F);
    njUnitMatrix(out);
    (*out)[13] = (Float)node;
    return TRUE;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    njUnitMatrix(out);
    (*out)[13] = (Float)node;
    return TRUE;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    CHECK_INT(object->model->mats->attr_texId,
              FLAME_TEXTURE + ((RECORD->steps >> 1) & 3));
    flames++;
}

/* ---- the fight ----------------------------------------------------------- */

#define REST_Y CENTER_HEIGHT

static void step_robo(void)
{
    ROBO->step(ROBO);
    BODY->flags &= ~COLLISION_DAMAGED;
}

static int until_mode(int mode)
{
    int steps = 0;

    while (BODY->mode != mode) {
        step_robo();
        CHECK(++steps < 3000);
    }
    return steps;
}

static int until(int submode)
{
    int steps = 0;

    while (BODY->submode != submode) {
        step_robo();
        CHECK(++steps < 3000);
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
    shot.work = &shot_body;
    shot.motion = &shot_motion;
    pad_records[1].on = 0;
    frame_step = 0;
    floor_y = 0.0F;
    walled = shot_down = FALSE;
    memset(&wall_push, 0, sizeof wall_push);
    falls = puffs = sparks = hovers = released = flames = freed_motions = 0;
    camera_swing_done = 0;
    hero.pos.x = -200.0F; /* ahead of him, as he faces at first */
    e101_missile_count = 5; /* left from the fight before */
    e101_create();
}

/* begun, on the floor, and mode's first step not yet run */
static void begin_in(int mode)
{
    begin();
    camera_swing_done = 1;
    until_mode(BOSS_SHOOT);
    BODY->mode = mode;
    BODY->submode = 0;
    BODY->pos.y = REST_Y;
    RECORD->velocity.y = 0.0F;
    RECORD->flags |= BOSS_GROUNDED;
    RECORD->next_mode = mode;
    fight_log[0] = 0;
}

static void hit(void)
{
    BODY->flags |= COLLISION_DAMAGED;
}

TEST(his_intro_waits_for_the_camera)
{
    int i;

    begin();
    CHECK_FLOAT(life_gauge_health, 3.0F);
    CHECK_INT(children[0].collision.count, 2);
    step_robo();
    CHECK_LOG("time off;pads off;");
    CHECK_INT(e101_missile_count, 0);
    CHECK_FLOAT(BODY->pos.y, 10.0F);
    step_robo();
    CHECK_LOG("sound 311;time off;pads off;swing;name 240 120;music;");
    CHECK_FLOAT(BODY->pos.y, REST_Y); /* up on the floor */
    for (i = 0; i < 100; i++) {
        hit(); /* he can't be hurt yet */
        fight_log[0] = 0;
        step_robo();
        CHECK_LOG("time off;pads off;");
    }
    CHECK_INT(released, 102);
    CHECK_INT(children[0].shapes[0].levels & SHAPE_GUARD, SHAPE_GUARD);
    camera_swing_done = 1;
    step_robo();
    CHECK_LOG("time off;pads off;time on;pads on;gauge 3;camera;");
    CHECK_INT(BODY->mode, BOSS_SHOOT);
    CHECK_INT(children[0].shapes[0].levels & SHAPE_GUARD, LOCKABLE_GUARD);
}

TEST(no_task_makes_no_boss)
{
    fight_begin();
    children_begin();
    no_tasks = TRUE;
    e101_create();
    CHECK_INT(records, 0);
}

/* ---- his missile --------------------------------------------------------- */

TEST(he_turns_and_fires_one_missile)
{
    begin_in(BOSS_SHOOT);
    hero.pos.x = 0.0F;
    hero.pos.z = -200.0F; /* a quarter round */
    until(2);
    CHECK_INT(BODY->ang.y, 0);
    step_robo();
    CHECK_INT((Uint16)-BODY->ang.y, SHOOT_TURN);
    until(3);
    CHECK_LOG("missile;sound 99;");
    CHECK_NEAR((Uint16)BODY->ang.y, 0xc000, 0x10);
    CHECK_NEAR(missile_way.z, -1.0F, 0.01F); /* the way he faces */
    until_mode(BOSS_WAIT);
    CHECK_INT(RECORD->countdown, STAND_WAIT);
    CHECK_LOG("");
}

TEST(after_a_shot_he_jumps_or_waits)
{
    begin_in(BOSS_SHOOT);
    roll_all(0.4F);
    until_mode(BOSS_JUMP);
    begin_in(BOSS_SHOOT);
    hero.pos.x = -119.0F; /* near him he always jumps */
    until_mode(BOSS_JUMP);
}

TEST(one_missile_flying_is_enough)
{
    begin_in(BOSS_SHOOT);
    e101_missile_count = 1;
    step_robo();
    CHECK_INT(BODY->mode, BOSS_WAIT);
    CHECK_LOG("");
}

/* ---- his waits ----------------------------------------------------------- */

TEST(he_waits_on_his_missile_and_jumps)
{
    begin_in(BOSS_WAIT);
    RECORD->countdown = STAND_WAIT;
    e101_missile_count = 1;
    CHECK_INT(until_mode(BOSS_JUMP), 1 + STAND_WAIT + 1);
    CHECK_LOG("camera;");
    CHECK_INT(RECORD->countdown, STAND_WAIT);
}

TEST(his_missile_gone_he_soon_fires_again)
{
    begin_in(BOSS_WAIT);
    RECORD->countdown = STAND_WAIT;
    e101_missile_count = 0;
    CHECK_INT(until_mode(BOSS_SHOOT), 1 + 1 + QUICK_WAIT + 1);
}

TEST(player_0_near_makes_him_jump)
{
    begin_in(BOSS_WAIT);
    RECORD->countdown = STAND_WAIT;
    e101_missile_count = 1;
    hero.pos.x = -60.0F;
    step_robo();
    step_robo();
    CHECK_INT(BODY->mode, BOSS_WAIT);
    hero.pos.x = -59.9F;
    step_robo();
    CHECK_INT(BODY->mode, BOSS_JUMP);
}

TEST(the_floor_gone_he_lands)
{
    begin_in(BOSS_WAIT);
    RECORD->countdown = STAND_WAIT;
    BODY->pos.y = REST_Y + 20.0F;
    step_robo();
    step_robo();
    CHECK_INT(BODY->mode, BOSS_LAND);
}

TEST(pad_1_plays_the_intro_again)
{
    begin_in(BOSS_WAIT);
    step_robo();
    pad_records[1].on = PDD_DGT_TA;
    step_robo();
    CHECK_INT(BODY->mode, BOSS_INTRO);
}

TEST(waiting_his_head_follows_player_0)
{
    int i;

    begin_in(BOSS_WAIT);
    RECORD->countdown = 1000;
    e101_missile_count = 1;
    hero.pos.x = -100.0F;
    hero.pos.z = -100.0F;
    step_robo();
    step_robo();
    CHECK_INT(RECORD->aim, -AIM_TURN); /* 2.5 degrees a step */
    for (i = 0; i < 30; i++) {
        step_robo();
    }
    CHECK_NEAR((Sint16)RECORD->aim, -0x2000, 2);
    CHECK_INT(BODY->ang.y, 0);
    until_mode(BOSS_JUMP);
    until_mode(BOSS_FLY);
    CHECK_NEAR((Sint16)RECORD->aim, 0, 2); /* and goes back */
}

/* ---- his flights --------------------------------------------------------- */

TEST(he_never_flies_where_he_is)
{
    int from, share;

    begin_in(BOSS_WAIT);
    for (from = 0; from < 3; from++) {
        for (share = 0; share < 2; share++) {
            RECORD->target_index = from;
            roll_all((16384.0F + share) / 32768.0F);
            CHECK_INT(choose_target(ROBO), (from + 1 + share) % 3);
            CHECK_INT(RECORD->target_index, (from + 1 + share) % 3);
        }
    }
}

TEST(he_jumps_flies_and_lands_by_a_target)
{
    Float top;

    begin_in(BOSS_JUMP);
    until(3);
    CHECK_LOG("sound 30f;");
    CHECK_FLOAT(RECORD->velocity.y, 2.0F);
    CHECK_INT(RECORD->target_index, 2);
    CHECK_NEAR(until_mode(BOSS_FLY), 40, 1);
    top = BODY->pos.y;
    CHECK_NEAR(top, REST_Y + 39.0F, 0.1F); /* 2 falling by 0.05 a step */
    CHECK_INT(RECORD->flags & BOSS_GROUNDED, 0);
    step_robo();
    CHECK(RECORD->flags & BOSS_FLAME);
    CHECK(RECORD->flags & BOSS_GUARDED);
    flames = whirls = 0;
    while (BODY->mode == BOSS_FLY) {
        step_robo();
        CHECK(BODY->ang.x < FLY_TILT + TILT_STEP);
    }
    CHECK_INT(whirls, flames + 1); /* its last step is without its flame */
    CHECK(whirls > 20);
    CHECK_NEAR(BODY->pos.x, 57.0F, 21.0F);
    CHECK_NEAR(BODY->pos.z, 27.0F, 21.0F);
    CHECK_INT(RECORD->flags & (BOSS_FLAME | BOSS_GUARDED), 0);
    until(2);
    CHECK_LOG("sound 311;");
    CHECK_FLOAT(BODY->pos.y, REST_Y);
    until_mode(BOSS_SHOOT);
    CHECK(hovers > whirls);
}

TEST(he_faces_player_0_as_he_lands)
{
    begin_in(BOSS_LAND);
    BODY->pos.y = REST_Y + 100.0F;
    hero.pos.x = 200.0F; /* behind him */
    until(2);
    CHECK_NEAR((Uint16)BODY->ang.y, 0x8000, 0x10);
}

TEST(his_tilt_swings_back_to_level)
{
    Angle angle = FLY_TILT, speed = 0;
    int i, least = 0;

    level_tilt(&angle, &speed);
    CHECK_INT(speed, -TILT_PULL); /* a degree a step at most */
    for (i = 0; i < 300; i++) {
        level_tilt(&angle, &speed);
        least = angle < least ? angle : least;
    }
    CHECK(least < 0); /* past it once or more */
    CHECK_INT(angle, 0);
    CHECK_INT(speed, 0);
}

TEST(a_wall_throws_him_back)
{
    begin_in(BOSS_WAIT);
    RECORD->velocity.x = 2.0F;
    RECORD->velocity.z = -1.0F;
    walled = TRUE;
    wall_push.x = -3.0F;
    move(ROBO);
    CHECK_FLOAT(BODY->pos.x, -3.0F - 2.0F);
    CHECK_FLOAT(BODY->pos.z, 1.0F);
    CHECK_FLOAT(RECORD->velocity.x, -2.0F * DRAG);
    CHECK_FLOAT(RECORD->previous_pos.x, 0.0F);
    walled = FALSE;
    RECORD->velocity.x = 0.05F;
    move(ROBO);
    CHECK_FLOAT(RECORD->velocity.x, 0.0F); /* too slow: he stops */
}

TEST(his_floor_is_kept_in_the_deck)
{
    begin_in(BOSS_WAIT);
    floor_y = -50.0F;
    move(ROBO);
    CHECK_FLOAT(BODY->pos.y, FLOOR_LOW + CENTER_HEIGHT);
    floor_y = 90.0F;
    move(ROBO);
    CHECK_FLOAT(BODY->pos.y, FLOOR_HIGH + CENTER_HEIGHT);
}

/* ---- his hits ------------------------------------------------------------ */

TEST(a_shot_hurts_and_pushes_him)
{
    begin_in(BOSS_WAIT);
    RECORD->countdown = 1000;
    e101_missile_count = 1;
    step_robo();
    shot_down = TRUE;
    shot_body.pos.x = 7.0F;
    shot_motion.speed.x = 10.0F;
    shot_motion.speed.y = 2.0F;
    fight_log[0] = 0;
    hit();
    step_robo();
    CHECK_LOG("sound 9b;hit;release;");
    CHECK_FLOAT(hit_at.x, 7.0F);
    /* the mode he leaves runs once more, and moves him */
    CHECK_NEAR(RECORD->velocity.x, 3.0F * DRAG, 1e-5F);
    CHECK_NEAR(RECORD->velocity.y, 0.6F - FALL_ACCEL, 1e-5F);
    CHECK_FLOAT(BODY->pos.x, 3.0F);
    CHECK_INT(BODY->mode, BOSS_HURT);
    CHECK_FLOAT(RECORD->health, 2.0F);
    CHECK_FLOAT(life_gauge_health, 2.0F);
    hit();
    step_robo(); /* guarded until he is well */
    CHECK_FLOAT(RECORD->health, 2.0F);
    CHECK_INT(RECORD->flags & (BOSS_SMOKE | BOSS_CRACKLE | BOSS_AIMING), 0);
    until_mode(BOSS_SHOOT);
    CHECK_INT(RECORD->flags & BOSS_GUARDED, 0);
    CHECK(BODY->pos.x > 20.0F);
}

TEST(a_blow_hits_him_where_he_is)
{
    begin_in(BOSS_WAIT);
    BODY->pos.x = 4.0F;
    RECORD->health = 2.0F;
    hero.pos.x = -110.0F;
    hit();
    step_robo();
    CHECK_FLOAT(hit_at.x, 4.0F);
    CHECK_FLOAT(RECORD->velocity.x, 0.0F);
    until_mode(BOSS_WAIT); /* with player 0 near */
    CHECK_INT(RECORD->flags & (BOSS_SMOKE | BOSS_CRACKLE),
              BOSS_SMOKE | BOSS_CRACKLE);
    puffs = 0;
    step_robo();
    CHECK_INT(puffs, 2);
}

TEST(one_left_he_crackles_now_and_then)
{
    int i;

    begin_in(BOSS_WAIT);
    roll_all(0.49F);
    RECORD->steps = 0;
    crackle(ROBO);
    CHECK_LOG("sound 9c;");
    CHECK_INT(made, 2);
    RECORD->steps = 1;
    crackle(ROBO);
    CHECK_INT(made, 2);
    RECORD->steps = 180;
    roll_all(0.5F);
    crackle(ROBO);
    CHECK_INT(made, 2);
    roll_all(0.49F);
    for (i = 0; killed == 0; i++) {
        STEP_CHILD(1);
    }
    CHECK_INT(i, CRACKLE_STEPS);
    CHECK_INT(sparks, CRACKLE_STEPS - 1);
    no_tasks = TRUE;
    fight_log[0] = 0;
    crackle_create(&RECORD->core);
    CHECK_LOG("");
}

/* ---- his end ------------------------------------------------------------- */

TEST(the_last_hit_ends_the_fight)
{
    int steps;

    begin_in(BOSS_WAIT);
    RECORD->health = 1.0F;
    hit();
    step_robo();
    CHECK_LOG("camera;sound 9b;hit;release;");
    CHECK_INT(BODY->mode, BOSS_DEFEAT);
    CHECK_FLOAT(life_gauge_health, 0.0F);
    step_robo();
    CHECK_LOG("time off;pads off;");
    CHECK_INT(e101_missile_count, -1); /* none more flies */
    until(2);
    CHECK_INT(until(3), SLUMP_STEPS);
    fight_log[0] = 0;
    until(5);
    steps = until(6);
    CHECK_INT(steps, CLEAR_STEPS);
    roll_all(0.9F);
    fight_log[0] = 0;
    step_robo();
    CHECK_LOG("clear;pads on;");
    CHECK_INT(RECORD->flags & BOSS_SMOKE, 0);
}

TEST(he_falls_before_he_slumps)
{
    begin_in(BOSS_DEFEAT);
    BODY->pos.y = REST_Y + 200.0F;
    until(2);
    CHECK(until(3) > SLUMP_STEPS + 60);
    CHECK_FLOAT(BODY->pos.y, REST_Y);
}

/* ---- the rest ------------------------------------------------------------ */

TEST(player_0_falls_off_the_deck)
{
    begin_in(BOSS_WAIT);
    hero.pos.y = -9.9F;
    step_robo();
    CHECK_INT(falls, 0);
    hero.pos.y = -10.0F;
    step_robo();
    CHECK_INT(falls, 1);
}

TEST(his_guns_turn_with_him)
{
    begin_in(BOSS_WAIT);
    BODY->pos.x = 10.0F;
    BODY->ang.y = 0x8000;
    draw(ROBO);
    CHECK_NEAR(RECORD->muzzle_pos[0].x, 7.0F, 1e-3F);
    CHECK_FLOAT(RECORD->muzzle_pos[0].y, REST_Y + MUZZLE_0_NODE);
    CHECK_FLOAT(RECORD->muzzle_pos[1].y, REST_Y + MUZZLE_1_NODE);
    CHECK_NEAR(RECORD->muzzle_direction[1].x, 1.0F, 1e-5F);
    CHECK_FLOAT(RECORD->smoke_pos[0].y, REST_Y + SMOKE_0_NODE);
    CHECK_FLOAT(RECORD->smoke_pos[1].y, REST_Y + SMOKE_1_NODE);
    CHECK_FLOAT(RECORD->core.y, REST_Y + CORE_NODE);
}

TEST(destroyed_he_leaves_his_mode)
{
    begin_in(BOSS_FLY);
    step_robo();
    step_robo();
    player_work[0] = NULL; /* gone before him */
    RECORD->flags |= BOSS_AIMING;
    ROBO->destructor(ROBO);
    CHECK_INT(RECORD->flags & BOSS_FLAME, 0);
    CHECK_INT(freed_motions, 1);
}
