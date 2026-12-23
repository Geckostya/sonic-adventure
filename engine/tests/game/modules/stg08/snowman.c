/* modules/stg08/snowman.c: the snowman's chase and breath, and the head that
 * runs once its body is beaten */
#include "check.h"

#include <ninja.h>

#include "stg08/snowman.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define FLAKES 1024

static NJS_MATRIX stack[16];
static struct lockon_target record;
static struct task_work hero;
static struct collision_work touch;
static struct particle flakes[FLAKES];
static int flaked;
static Bool leaves, editing, sees, struck, viewed, frozen_reach;
static int gone, trees, models, actions, lines, homeward, wall, breaks;
static int blasts, animals, hops, freezes, ended, destroyed;
static int sounds[8];
static Angle bearing, home_bearing;
static int off_by;
static Float home_away;
static NJS_MODEL **broken;
static NJS_POINT3 head_at, head_ahead, blast_at, animal_at;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    gone++;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    task->motion = &record.motion;
    return &record;
}

void enemy_end(struct task *task, struct task_work *work,
               struct lockon_target *target)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(work, task->work);
    CHECK_PTR(target, &record);
    ended++;
}

Sint8 enemy_sees_player(struct task_work *work, struct lockon_target *target)
{
    CHECK_INT(work->ang.y, target->angles[HEAD]);
    return (Sint8)sees;
}

Bool enemy_take_hit(struct task_work *work, struct lockon_target *target)
{
    Bool now = struck;

    (void)work;
    (void)target;
    struck = FALSE;
    return now;
}

/* a floor at y 0 */
void enemy_collide(struct task_work *work, struct lockon_target *target)
{
    target->flags &=
        (Uint16) ~(ENEMY_ON_GROUND | ENEMY_ON_WALL | ENEMY_NO_LEDGE);
    target->flags |= (Uint16)wall;
    if (work->pos.y <= 0.0F) {
        work->pos.y = 0.0F;
        target->motion.speed.y = 0.0F;
        target->flags |= ENEMY_ON_GROUND;
    }
}

void enemy_save_pos(struct task_work *work, struct lockon_target *target)
{
    target->last_pos = work->pos;
}

void enemy_set_home(struct task_work *work, struct lockon_target *target)
{
    target->home = work->pos;
}

Float enemy_home_distance(struct task_work *work, struct lockon_target *target)
{
    (void)work;
    (void)target;
    return home_away;
}

static int turn(struct task_work *work, struct lockon_target *target)
{
    work->ang.y =
        (Sint16)angle_approach(work->ang.y, target->aim_y, target->turn_speed);
    return angle_distance(work->ang.y, target->aim_y);
}

int enemy_turn_to_player(struct task_work *work, struct lockon_target *target,
                         Uint8 player)
{
    CHECK_INT(player, 0);
    target->aim_y = bearing;
    return turn(work, target);
}

int enemy_turn_to_target(struct task_work *work, struct lockon_target *target)
{
    target->aim_y = bearing;
    return turn(work, target);
}

int enemy_turn_home(struct task_work *work, struct lockon_target *target)
{
    (void)work;
    (void)target;
    homeward++;
    return 0;
}

int enemy_aim_at_player(struct task_work *work, struct lockon_target *target,
                        Uint8 player)
{
    (void)work;
    CHECK_INT(player, 0);
    target->aim_y = bearing;
    return off_by;
}

int enemy_aim_at_home(struct task_work *work, struct lockon_target *target)
{
    (void)work;
    target->aim_y = home_bearing;
    return 0;
}

int enemy_aim_at_target(struct task_work *work, struct lockon_target *target)
{
    (void)work;
    target->aim_y = bearing;
    return 0;
}

void enemy_break(struct task_work *work, NJS_MODEL **pieces, NJS_TEXLIST *list)
{
    CHECK(work == CHILD(0) || work == CHILD(1));
    CHECK_PTR(list, &e_snowman_texlist);
    broken = pieces;
    breaks++;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK(scale == 2.0F || scale == 1.4F);
    blast_at.x = x;
    blast_at.y = y;
    blast_at.z = z;
    blasts++;
}

void animal_create_random(int unused, Float x, Float y, Float z)
{
    CHECK_INT(unused, 1);
    animal_at.x = x;
    animal_at.y = y;
    animal_at.z = z;
    animals++;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 7.0F);
    CHECK_FLOAT(z, 0.0F);
    CHECK_PTR(slope, &CHILD(0)->ang);
    return 0.0F;
}

static int note_sound(int se)
{
    CHECK(se >= SE_BEATEN && se <= SE_ALERT);
    sounds[se - SE_BEATEN]++;
    return 0;
}

#define HEARD(se) sounds[(se) - SE_BEATEN]

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    return note_sound(se);
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, se == SE_STEP ? 30 : 50);
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    return note_sound(se);
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    (void)id;
    (void)x;
    (void)y;
    (void)z;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 50);
    CHECK_INT(updates, 2);
    return note_sound(se);
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)id;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    return note_sound(se);
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 2.0F);
    CHECK_FLOAT(z, 0.0F);
    hops++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    (void)pos;
    CHECK_FLOAT(radius, 10.0F);
    return frozen_reach;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_FREEZE);
    freezes++;
}

struct particle *particle_alloc(struct particle_pool *pool,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    (void)pool;
    CHECK(step == snowman_snow_step);
    CHECK(flaked < FLAKES);
    return &flakes[flaked++];
}

void particle_kill(struct particle *particle)
{
    particle->step = NULL;
    destroyed++;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK_PTR(parent, &children[0].task);
    task->parent = parent;
    return task;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    STEP_CHILD(1);
}

void task_destroy(struct task *task)
{
    (void)task;
    destroyed++;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK_FLOAT(radius, 20.0F);
    return viewed;
}

void draw_tree(NJS_OBJECT *object)
{
    if (object == &snowman_head_object) {
        head_at = placed(0.0F, 0.0F, 0.0F);
        head_ahead = placed(0.0F, 0.0F, 1.0F);
    }
    trees++;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(model != NULL);
    models++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &snowman_head_walk_action);
    CHECK_FLOAT(frame, record.frame);
    head_at = placed(0.0F, 0.0F, 0.0F);
    head_ahead = placed(0.0F, 0.0F, 1.0F);
    actions++;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &snowman_range_line);
    CHECK_INT((int)n, 1);
    CHECK_INT((int)attr, 0);
    CHECK_NEAR(njScalor((NJS_VECTOR *)&snowman_range_points[1]),
               CHILD(0)->scl.x, 1e-3F);
    lines++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&record, 0, sizeof record);
    memset(&hero, 0, sizeof hero);
    memset(&touch, 0, sizeof touch);
    memset(flakes, 0, sizeof flakes);
    memset(sounds, 0, sizeof sounds);
    player_work[0] = &hero;
    hero.pos.x = 1000.0F;
    snowman_body_object.model = &snowman_body_model;
    snowman_body_object.child = &snowman_lid_object;
    snowman_lid_object.model = &snowman_lid_model;
    snowman_lid_object.sibling = &snowman_tread_plus_x_object;
    snowman_tread_plus_x_object.model = &snowman_tread_plus_x_model;
    snowman_tread_plus_x_object.sibling = &snowman_tread_minus_x_object;
    snowman_tread_minus_x_object.model = &snowman_tread_minus_x_model;
    leaves = editing = struck = frozen_reach = FALSE;
    sees = viewed = TRUE;
    flaked = gone = trees = models = actions = lines = homeward = wall = 0;
    breaks = blasts = animals = hops = freezes = ended = destroyed = 0;
    bearing = home_bearing = 0;
    off_by = 0;
    home_away = 0.0F;
    broken = NULL;
    task_create(TASK_WORK, 2, snowman_step);
    CHILD(0)->pos.y = 7.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* a snowman already in the mode, at its first submode */
static void begin_in(int mode)
{
    begin();
    step(1);
    CHILD(0)->mode = (Sint8)mode;
}

static int until_mode(int mode)
{
    int count = 0;

    while (CHILD(0)->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 500);
    }
    return count;
}

static int flakes_of(struct dust_params *params)
{
    int i, count = 0;

    for (i = 0; i < flaked; i++) {
        count += DUST(&flakes[i])->params == params;
    }
    return count;
}

TEST(it_starts_on_the_ground)
{
    begin();
    CHILD(0)->ang.y = 0x1234;
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 0.0F);
    CHECK_INT(children[0].shapes[0].flags & SHAPE_OFF, 0);
    CHECK((children[0].shapes[1].flags & SHAPE_OFF) != 0);
    CHECK_INT(record.angles[HEAD], 0x1234);
    CHECK_FLOAT(record.sight_distance, 6400.0F);
    CHECK_FLOAT(RANGE(&record), 50.0F);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.0F);
    leaves = TRUE;
    step(1);
    CHECK_INT(trees, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(ended, 1);
}

TEST(it_waits_for_a_player_within_fifty)
{
    begin();
    hero.pos.y = 900.0F; /* his height doesn't count */
    hero.pos.x = 40.0F;
    hero.pos.z = 30.0F;
    step(20);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_WAIT);
    CHECK_INT(HEARD(SE_ALERT), 0);
    hero.pos.x = 39.9F;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_WAKE);
    CHECK_INT(HEARD(SE_ALERT), 1);
}

TEST(it_wakes_in_six_steps)
{
    begin_in(SNOWMAN_WAKE);
    step(1);
    CHECK_NEAR(LIFT(&record), 0.3F * njSin(0x2000), 1e-3F);
    step(4);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_WAKE);
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_CHASE);
    CHECK_INT(CHILD(0)->submode, 0);
    CHECK_NEAR(record.motion.speed.x, 0.48F, 1e-3F);
    CHECK_FLOAT(CHILD(0)->pos.x, 0.0F);
    /* a spray of two owed each step, thrown a step late */
    CHECK_INT(flakes_of(&snowman_side_snow), 10);
    CHECK_INT(flakes_of(&snowman_trail_snow), 10);
}

TEST(it_chases_what_it_sees)
{
    begin_in(SNOWMAN_CHASE);
    step(100);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_CHASE);
    CHECK_NEAR(record.motion.speed.x, 0.4F, 1e-3F);
    CHECK_NEAR(CHILD(0)->pos.x, 36.4F, 0.2F);
    CHECK_INT(HEARD(SE_SNOWMAN_MOVE), 100);
    sees = FALSE;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_LOOK);
}

TEST(it_blows_once_it_faces_a_player_near)
{
    begin_in(SNOWMAN_CHASE);
    bearing = 0x1000;
    hero.pos.x = 30.0F;
    hero.pos.y = 5.0F;
    CHECK_INT(until_mode(SNOWMAN_BLOW), 9);
    CHECK_FLOAT(record.target.x, 30.0F);
    CHECK_FLOAT(record.target.y, 5.0F);
    begin_in(SNOWMAN_CHASE);
    hero.pos.x = 41.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_CHASE);
}

TEST(it_looks_about_as_it_wanders)
{
    begin_in(SNOWMAN_LOOK);
    sees = FALSE;
    step(32);
    CHECK_INT(record.angles[HEAD], 0x2000);
    CHECK_INT(HEAD_SPEED(&record), -0x100);
    step(32);
    CHECK_INT(record.angles[HEAD], 0);
    step(32);
    CHECK_INT(record.angles[HEAD], -0x2000);
    CHECK_INT(HEAD_SPEED(&record), 0x100);
    CHECK_NEAR(record.motion.speed.x, 0.28F, 1e-3F);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_LOOK);
    sees = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_CHASE);
}

TEST(far_from_home_it_turns_back_once)
{
    begin_in(SNOWMAN_LOOK);
    sees = FALSE;
    home_away = 50.0F;
    record.home.x = 5.0F;
    record.home.z = 6.0F;
    bearing = 0x1800;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_TURN);
    CHECK((CHILD(0)->flags & SNOWMAN_TURNED) != 0);
    CHECK_NEAR(record.target.x, 6.0F, 1e-3F);
    CHECK_NEAR(record.target.z, 6.0F, 1e-2F);
    CHECK_INT(until_mode(SNOWMAN_LOOK), 0x1800 / 0x180);
    CHECK_INT(CHILD(0)->ang.y, 0x1800);
    step(20);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_LOOK);
    home_away = 49.0F;
    step(1);
    CHECK((CHILD(0)->flags & SNOWMAN_HOME) != 0);
    home_away = 51.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_TURN);
    sees = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_CHASE);
}

TEST(a_wall_or_a_ledge_turns_it_home)
{
    static const int stops[] = {ENEMY_ON_WALL, ENEMY_NO_LEDGE};
    int i;

    for (i = 0; i < 2; i++) {
        begin_in(SNOWMAN_CHASE);
        wall = stops[i];
        step(1);
        CHECK_INT(CHILD(0)->mode, SNOWMAN_TURN);
        CHECK_INT(homeward, 1);
    }
}

TEST(its_head_turns_no_further_than_its_reach)
{
    begin_in(SNOWMAN_TURN);
    sees = FALSE;
    bearing = 0x7000;
    step(5);
    CHECK_INT(CHILD(0)->ang.y, 5 * 0x180);
    CHECK_INT(record.angles[HEAD], 5 * 0x280);
    step(25);
    CHECK_INT(record.angles[HEAD], (30 * 0x180) + 0x1e00);
    step(5);
    CHECK_INT(record.angles[HEAD], (35 * 0x180) + HEAD_REACH);
    record.angles[HEAD] = 0;
    CHILD(0)->ang.y = 0x3000;
    snowman_turn_head(CHILD(0), &record);
    CHECK_INT(record.angles[HEAD], 0x1000);
}

TEST(it_draws_a_breath_and_blows)
{
    int i;

    begin_in(SNOWMAN_BLOW);
    record.target.x = 30.0F;
    step(1);
    CHECK_INT(CHILD(0)->submode, 2);
    step(11);
    CHECK_INT(CHILD(0)->submode, 3);
    CHECK_NEAR(SWELL(&record), 1.55F, 1e-3F);
    step(16);
    CHECK_INT(CHILD(0)->submode, 4);
    CHECK_INT(flakes_of(&snowman_breath), 0);
    step(8);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == snowman_blast_step);
    CHECK_AT(CHILD(1)->pos, 4.0F * SWELL(&record), 4.6F * SWELL(&record), 0.0F);
    CHECK_AT(children[1].motion.speed, 3.0F, 0.0F, 0.0F);
    step(53);
    CHECK_INT(CHILD(0)->submode, 5);
    CHECK_FLOAT(SWELL(&record), 1.0F);
    CHECK_INT(flakes_of(&snowman_breath), 122);
    CHECK_INT(HEARD(SE_BLOW), 61);
    CHECK_INT(made, 9);
    CHECK_INT(until_mode(SNOWMAN_LOOK), 31);
    for (i = 0; i < flaked; i++) {
        if (DUST(&flakes[i])->params == &snowman_breath) {
            CHECK_NEAR(flakes[i].speed.x, 4.25F, 1e-2F);
            CHECK_NEAR(flakes[i].speed.y, 0.3F, 1e-2F);
            break;
        }
    }
    begin_in(SNOWMAN_BLOW);
    no_tasks = TRUE;
    step(60);
    CHECK_INT(made, 1);
}

TEST(a_blast_freezes_whom_it_reaches)
{
    int i;

    begin();
    children[0].task.step = snowman_blast_step;
    CHILD(0)->pos.y = 0.0F;
    children[0].motion.speed.x = 3.0F;
    frozen_reach = TRUE;
    step(1);
    CHECK_INT(freezes, 0);
    for (i = 1; i <= 10; i++) {
        step(1);
        CHECK_INT(freezes, i);
        CHECK_NEAR(CHILD(0)->pos.x, 3.0F * (Float)(i + 1), 1e-3F);
    }
    CHECK_INT(destroyed, 0);
    step(1);
    CHECK_INT(destroyed, 1);
    CHECK_INT(freezes, 10);
}

/* its step after the hit's seventeen makes it a head */
static void beat(void)
{
    begin_in(SNOWMAN_CHASE);
    CHILD(0)->pos.x = 3.0F;
    CHILD(0)->ang.y = 0;
    struck = TRUE;
    CHECK_INT(until_mode(SNOWMAN_BEATEN), 17);
}

TEST(a_hit_wobbles_and_beats_it)
{
    begin_in(SNOWMAN_CHASE);
    record.motion.speed.x = 5.0F;
    struck = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, SNOWMAN_HIT);
    CHECK_FLOAT(record.motion.speed.x, 0.0F);
    CHECK_NEAR(CHILD(0)->scl.y, 1.308F, 1e-3F);
    CHECK_NEAR(CHILD(0)->scl.x, 0.692F, 1e-3F);
    step(10);
    struck = TRUE; /* another starts it over */
    CHECK_INT(until_mode(SNOWMAN_BEATEN), 17);
    CHECK_INT(HEARD(SE_BEATEN), 0);
    wall = ENEMY_ON_WALL;
    struck = TRUE;
    step(1);
    CHECK_INT(HEARD(SE_BEATEN), 1);
    CHECK_INT(CHILD(0)->mode, HEAD_START);
    CHECK_NEAR(CHILD(0)->pos.y, 5.8F, 1e-3F);
    CHECK_FLOAT(record.target.y, 0.0F);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == snowman_body_step);
    CHECK_INT(actions, 1);
}

TEST(its_head_hops_out_as_its_body_bursts)
{
    Float top = 0.0F;
    int flipped = 0, count = 0;

    beat();
    step(1);
    step(31);
    CHECK_INT(CHILD(0)->submode, 2);
    CHECK_INT(record.angles[TILT], 0);
    step(16);
    CHECK_INT(record.angles[TILT], 0xc000);
    CHECK_NEAR(CHILD(0)->pos.y, 5.8F, 1e-3F);
    step(11);
    CHECK_FLOAT(record.motion.accel.y, 2.4F);
    CHECK_INT(blasts, 0);
    while (CHILD(0)->mode != HEAD_WALK) {
        step(1);
        if (CHILD(0)->pos.y > top) {
            top = CHILD(0)->pos.y;
        }
        flipped += record.angles[HEAD] != 0;
        CHECK(++count < 200);
    }
    CHECK(top > 15.0F);
    CHECK(flipped > 20);
    CHECK_INT(blasts, 1);
    CHECK_INT(breaks, 1);
    CHECK_PTR(broken, snowman_body_pieces);
    CHECK_AT(blast_at, record.target.x, 5.0F, 0.0F);
    CHECK((CHILD(0)->flags & SNOWMAN_BURST) != 0);
    models = 0;
    step(1);
    CHECK_INT(models, 0);
}

static void begin_head(int mode)
{
    beat();
    step(1);
    CHILD(0)->mode = (Sint8)mode;
    CHILD(0)->submode = 0;
    CHILD(0)->pos.y = 0.0F;
    memset(sounds, 0, sizeof sounds);
}

TEST(its_head_runs_and_stops_to_look)
{
    begin_head(HEAD_WALK);
    step(1);
    step(120);
    CHECK_INT(CHILD(0)->submode, 1);
    CHECK_NEAR(record.motion.speed.x, 0.8F, 1e-2F);
    CHECK_NEAR((Float)HEARD(SE_STEP), 14.0F, 1.0F);
    step(1);
    CHECK_INT(CHILD(0)->submode, 2);
    CHECK_INT(HEARD(SE_ALERT), 1);
    hero.pos.x = CHILD(0)->pos.x + 71.0F;
    hero.pos.x += 10.0F;
    step(60);
    CHECK_INT(CHILD(0)->submode, 2);
    CHECK(record.frame == 0.0F || record.frame == 10.0F);
    CHECK_FLOAT(record.motion.speed.x, 0.0F);
    hero.pos.x = CHILD(0)->pos.x + 69.0F;
    bearing = 0x100;
    step(1);
    CHECK_INT(CHILD(0)->submode, 1);
    CHECK_INT(record.aim_y, 0x8100);
}

TEST(its_head_waits_twenty_steps_and_dodges)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin_head(HEAD_WALK);
        CHILD(0)->submode = 2;
        CHILD(0)->timer = 0;
        record.turn_speed = 0x400;
        record.aim_y = 0;
        hero.pos = CHILD(0)->pos;
        hero.pos.x += 4.0F;
        off_by = 0x7001;
        roll_all(i ? 0.5F : 0.49F);
        step(20);
        CHECK_INT(CHILD(0)->submode, 2);
        step(1);
        CHECK_INT(CHILD(0)->submode, 1);
        CHECK_INT(record.aim_y, i ? -0x3000 : 0x3000);
    }
    begin_head(HEAD_WALK);
    CHILD(0)->submode = 2;
    CHILD(0)->timer = 20;
    hero.pos = CHILD(0)->pos;
    hero.pos.x += 5.0F; /* too far to corner it */
    off_by = 0x7001;
    step(1);
    CHECK_INT(record.aim_y, 0x8000);
}

TEST(a_wall_sends_its_head_back)
{
    begin_head(HEAD_WALK);
    record.motion.speed.x = 1.0F;
    record.motion.speed.z = -2.0F;
    bearing = 0x55;
    wall = ENEMY_ON_WALL;
    step(1);
    CHECK_NEAR(record.motion.speed.x, -0.9F, 1e-3F);
    CHECK_NEAR(record.motion.speed.z, 1.8F, 1e-3F);
    CHECK_INT(record.aim_y, 0x55);
    begin_head(HEAD_WALK);
    record.motion.speed.x = 1.0F;
    bearing = 0x66;
    wall = ENEMY_NO_LEDGE;
    step(1);
    CHECK_NEAR(record.motion.speed.x, 0.9F, 1e-3F);
    CHECK_INT(record.aim_y, 0x66);
}

TEST(a_hit_ends_its_head)
{
    begin_head(HEAD_WALK);
    step(5);
    children[0].collision.hit = &touch;
    touch.kind = COLLISION_PLAYER;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    step(1);
    CHECK_INT(CHILD(0)->mode, HEAD_HIT);
    CHECK_INT(hops, 1);
    CHILD(0)->flags &= ~COLLISION_DAMAGED;
    CHECK_INT(until_mode(SNOWMAN_BEATEN), 16);
    CHECK_INT(gone, 0);
    step(1);
    CHECK_INT(gone, 1);
    CHECK_INT(animals, 1);
    CHECK_AT(animal_at, CHILD(0)->pos.x, CHILD(0)->pos.y + 15.0F, 0.0F);
    CHECK_PTR(broken, snowman_head_pieces);
    begin_head(HEAD_WALK);
    children[0].collision.hit = &touch;
    touch.kind = COLLISION_ITEM;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    step(1);
    CHECK_INT(CHILD(0)->mode, HEAD_HIT);
    CHECK_INT(hops, 0);
}

TEST(it_draws_its_head_where_it_looks)
{
    begin_in(SNOWMAN_WAIT);
    record.angles[HEAD] = 0x4000;
    step(1);
    CHECK_INT(trees, 1);
    CHECK_INT(models, 4);
    CHECK_AT(head_at, 0.0F, 9.0F, 0.0F);
    CHECK_AT(head_ahead, 0.0F, 9.0F, -1.0F);
    SWELL(&record) = 1.5F;
    LIFT(&record) = 0.4F;
    children[0].task.draw(&children[0].task);
    CHECK_AT(head_at, 0.0F, 2.4F + (7.0F * 1.5F), 0.0F);
    viewed = FALSE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(trees, 2);
}

TEST(the_editor_shows_its_range)
{
    begin();
    editing = TRUE;
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 7.0F);
    step(1);
    CHECK_INT(trees, 2);
    CHECK_INT(lines, 16);
    CHECK_AT(head_at, 0.0F, 16.0F, 0.0F);
}

TEST(snow_drifts_and_melts)
{
    struct particle_pool pool;
    struct particle *flake;
    int count = 0;

    memset(&pool, 0, sizeof pool);
    pool.anim = &snowman_snow_anim;
    begin_in(SNOWMAN_WAIT);
    snowman_spray_sides(CHILD(0), &record);
    CHECK_INT(flaked, 2);
    CHECK_AT(flakes[0].pos, 0.0F, 2.0F, -2.0F);
    CHECK_AT(flakes[0].speed, -0.5F, 0.5F, -0.25F);
    CHECK_AT(flakes[1].pos, 0.0F, 2.0F, 2.0F);
    CHECK_AT(flakes[1].speed, -0.5F, 0.5F, 0.25F);
    flake = &flakes[0];
    CHECK_NEAR(flake->scale, 0.125F, 1e-4F);
    CHECK_NEAR(flake->time, 1.0F, 1e-3F);
    snowman_snow_step(flake, &pool);
    CHECK_AT(flake->speed, -0.48F, 0.48F, -0.24F);
    CHECK_AT(flake->pos, -0.48F, 2.48F, -2.24F);
    CHECK_NEAR(flake->scale, 0.145F, 1e-4F);
    while (destroyed == 0) {
        snowman_snow_step(flake, &pool);
        CHECK(++count < 200);
    }
    CHECK_NEAR((Float)count, 70.0F, 1.0F);
    CHECK_INT(flake->frame, 7);
}
