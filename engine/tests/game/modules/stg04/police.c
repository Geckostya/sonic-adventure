/* modules/stg04/police.c: the patrol car's hover, chase and return, its
 * lights, and how a hit ends it */
#include "check.h"

#include <ninja.h>

#include "stg04/police.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct lockon_target record;
static struct task_work hero, camera, struck_by;
static struct collision_work touch;
static struct task other;
static NJS_MOTION motion;
static Bool leaves, editing, viewed, on_screen, hit_counts;
static int gone, ended, dust, blasts, debris, animals, sirens, spots;
static int actions, drivers, sprites, lines, labels, taken, sought, springs;
static int panlights, wall;
static Float along_route, floor_at, land;
static Bool has_floor;
static struct angles floor_slope, land_slope;
static Float alphas[16], line_length;
static NJS_POINT3 glows[16], driver_at, driver_ahead;
static struct dust_params flames[2];
static char label[32];

/* highway_act2_route and traffic_act2_nearest are other files' */
struct route_nearest traffic_act2_nearest;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 700.0F * 700.0F);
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

void present_read(struct task *task, void *block, Uint32 bytes)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(block, &record.frame);
    CHECK_INT((int)bytes, (int)sizeof record.frame);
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

void enemy_set_home(struct task_work *work, struct lockon_target *target)
{
    target->home = work->pos;
}

void enemy_save_pos(struct task_work *work, struct lockon_target *target)
{
    target->last_pos = work->pos;
}

void enemy_collide(struct task_work *work, struct lockon_target *target)
{
    struct surface *below = &target->ground.sides[SIDE_BELOW];

    (void)work;
    target->flags &= (Uint16)~ENEMY_ON_WALL;
    target->flags |= (Uint16)wall;
    below->found = has_floor;
    below->level = floor_at;
    below->ang_x = floor_slope.x;
    below->ang_z = floor_slope.z;
}

Float enemy_home_distance2(struct task_work *work, struct lockon_target *target)
{
    return point_distance_squared(&work->pos, &target->home);
}

Float enemy_target_distance2(struct task_work *work,
                             struct lockon_target *target)
{
    return point_distance_squared(&work->pos, &target->target);
}

Float enemy_player_distance2(struct task_work *work, int player)
{
    CHECK_INT(player, 0);
    return point_distance_squared(&work->pos, &hero.pos);
}

int enemy_aim_at_target(struct task_work *work, struct lockon_target *target)
{
    target->aim_y = (Angle)(atan2f(-(target->target.z - work->pos.z),
                                   target->target.x - work->pos.x) *
                            ANGLE_PER_RADIAN);
    return angle_distance(work->ang.y, target->aim_y);
}

int enemy_turn_to_target(struct task_work *work, struct lockon_target *target)
{
    enemy_aim_at_target(work, target);
    work->ang.y =
        angle_approach(work->ang.y, target->aim_y, target->turn_speed);
    return angle_distance(work->ang.y, target->aim_y);
}

Sint8 enemy_on_screen(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    return (Sint8)on_screen;
}

void enemy_target_near_player(struct task_work *work,
                              struct lockon_target *target, int player,
                              int spot)
{
    (void)work;
    CHECK_INT(player, 0);
    CHECK_INT(spot, POLICE_SPOT(target));
    spots++;
}

Bool enemy_take_hit(struct task_work *work, struct lockon_target *target)
{
    (void)work;
    (void)target;
    return hit_counts;
}

void enemy_spring_scale(struct task_work *work, struct lockon_target *target)
{
    work->scl.y += target->scale_speed;
    work->scl.x = 2.0F - work->scl.y;
    springs++;
}

void enemy_scatter_debris(struct task_work *work, Uint8 count)
{
    CHECK_PTR(work, CHILD(0));
    debris += count;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y + 5.0F);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK_FLOAT(scale, 1.4F);
    blasts++;
}

void animal_create_random(int unused, Float x, Float y, Float z)
{
    CHECK_INT(unused, 15);
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y + 15.0F);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    animals++;
}

Bool knuckles_find_piece(int id, NJS_POINT3 *pos)
{
    CHECK_INT(id, 3);
    CHECK_PTR(pos, &CHILD(0)->pos);
    sought++;
    return TRUE;
}

Bool knuckles_take_piece(int id, NJS_POINT3 *pos)
{
    CHECK_INT(id, 3);
    CHECK_PTR(pos, &CHILD(0)->pos);
    taken++;
    return TRUE;
}

Float shadow_draw_slope(struct task_work *work, Float scale,
                        struct angles *slope)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_FLOAT(scale, 1.0F);
    *slope = floor_slope;
    return floor_at;
}

Float path_find_nearest(struct path *path, NJS_POINT3 *pos, NJS_POINT3 *nearest,
                        Float *along)
{
    CHECK_PTR(path, &highway_act2_route);
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_PTR(nearest, NULL);
    *along = along_route;
    return 0.0F;
}

Float ground_nearest_land(Float x, Float y, Float z, struct angles *slope)
{
    (void)x;
    (void)y;
    (void)z;
    *slope = land_slope;
    return land;
}

int sound_play_around(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, Float radius, int updates)
{
    (void)id;
    CHECK_INT(se, SE_SIREN);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 48);
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK_FLOAT(radius, 200.0F);
    CHECK_INT(updates, 2);
    sirens++;
    return 0;
}

void dust_create_glow(struct dust_params *params)
{
    CHECK_PTR(params, &police_downwash);
    dust++;
}

void panlight_create(struct dust_params *params)
{
    CHECK_PTR(params, panlights & 1 ? &police_exhaust_low : &police_exhaust);
    flames[panlights & 1] = *params;
    panlights++;
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    (void)r;
    (void)g;
    (void)b;
    alphas[sprites % 16] = a;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, sprites % 6 == 1 ? &police_spot : &police_glow);
    CHECK_INT((int)n, 0);
    CHECK((int)attr == (NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR));
    glows[sprites % 16] = placed(0.0F, 0.0F, 0.0F);
    sprites++;
    alphas[sprites % 16] = 0.0F;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK_FLOAT(radius, 50.0F);
    return viewed;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &police_action);
    CHECK(frame >= 0.0F && frame < (Float)motion.nbFrame);
    actions++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, edit_mode ? &police_object : &police_driver_object);
    driver_at = placed(0.0F, 0.0F, 0.0F);
    driver_ahead = placed(-1.0F, 0.0F, 0.0F);
    drivers++;
}

void draw_line_v(NJS_POINT3 *from, NJS_POINT3 *to)
{
    CHECK_NEAR(point_distance_across(from, &CHILD(0)->pos),
               CHILD(0)->scl.z + 300.0F, 0.05F);
    line_length = point_distance_across(from, to);
    lines++;
}

void njPrintC(Int loc, const char *text)
{
    if (loc == NJM_LOCATION(8, 8)) {
        strcpy(label, text);
    }
    labels++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&record, 0, sizeof record);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    memset(&struck_by, 0, sizeof struck_by);
    memset(&touch, 0, sizeof touch);
    memset(&floor_slope, 0, sizeof floor_slope);
    memset(&land_slope, 0, sizeof land_slope);
    memset(&traffic_act2_nearest, 0, sizeof traffic_act2_nearest);
    other.work = &struck_by;
    touch.owner = &other;
    motion.nbFrame = 10;
    police_action.motion = &motion;
    player_work[0] = &hero;
    hero.pos.x = 5000.0F;
    camera_work = &camera;
    camera.pos.x = 0.0F;
    camera.pos.z = 100.0F;
    leaves = editing = hit_counts = FALSE;
    viewed = FALSE; /* the drawing tests set it */
    on_screen = has_floor = TRUE;
    edit_mode = frame_step = 0;
    gone = ended = dust = blasts = debris = animals = sirens = spots = 0;
    actions = drivers = sprites = lines = labels = taken = sought = 0;
    springs = panlights = wall = 0;
    along_route = 900.0F;
    floor_at = land = 0.0F;
    task_create(TASK_WORK, 2, police_init);
    CHILD(0)->ang.z = 3;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void start(void)
{
    begin();
    step(1);
    children[0].collision.hit = &touch;
}

static int until_mode(int mode)
{
    int count = 0;

    while (CHILD(0)->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 2000);
    }
    return count;
}

/* ---- the start ----------------------------------------------------------- */

TEST(it_starts_on_the_floor)
{
    begin();
    CHILD(0)->ang.y = 0x4000;
    floor_at = 12.0F;
    floor_slope.x = 0x100;
    floor_slope.z = 0x200;
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 12.5F);
    CHECK_INT(CHILD(0)->ang.x, 0x100);
    CHECK_INT(CHILD(0)->ang.z, 0x200);
    CHECK_INT(POLICE_PIECE(&record), 3);
    CHECK_INT(record.heading, 0x4000);
    CHECK_FLOAT(record.home.y, 12.5F);
    CHECK_INT(children[0].collision.count, 4);
    CHECK((CHILD(0)->flags & POLICE_CHASING) != 0);
    CHECK((CHILD(0)->flags & POLICE_UNK_1000) != 0);
    CHECK(children[0].task.step == police_step);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(ended, 1);
    begin();
    CHILD(0)->scl.z = 40.0F;
    step(1);
    CHECK((CHILD(0)->flags & POLICE_UNK_1000) == 0);
}

TEST(it_knows_its_stretch_of_the_road)
{
    static const struct {
        Float along;
        int stretch;
    } roads[] = {{4150.0F, 0},  {2640.0F, 0}, {2639.0F, 1}, {2100.0F, 2},
                 {1900.0F, 3},  {1500.0F, 4}, {900.0F, 5},  {0.0F, 6},
                 {4151.0F, -1}, {-1.0F, -1}};
    int i;

    for (i = 0; i < 10; i++) {
        begin();
        along_route = roads[i].along;
        step(1);
        CHECK_INT(CHILD(0)->submode, roads[i].stretch);
    }
}

/* ---- the modes ----------------------------------------------------------- */

TEST(it_waits_hovering_over_its_home)
{
    start();
    step(600);
    CHECK_INT(CHILD(0)->mode, POLICE_WAIT);
    CHECK_INT(sirens, 0);
    CHECK_INT(dust, 0);
    CHECK_FLOAT(CHILD(0)->pos.x, 0.0F);
    CHECK_NEAR(record.motion.speed.y, 0.0F, 0.01F);
    /* the thrust 2 * 1.1 / (3 + 1.4 * clearance) holds up a pull of 0.22 */
    CHECK_NEAR(CHILD(0)->pos.y, 1.5F, 0.1F);
    CHECK_INT(registered, 600);
    CHECK_INT(sought, 600);
    CHECK_INT(POLICE_SIREN(&record), 600 * 0x700);
    leaves = TRUE;
    step(1);
    CHECK_INT(registered, 600);
}

TEST(a_player_within_two_hundred_starts_it)
{
    start();
    hero.pos.x = 200.0F;
    hero.pos.y = CHILD(0)->pos.y;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_WAIT);
    hero.pos.x = 199.0F;
    CHILD(0)->flags &= ~POLICE_CHASING;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_START);
    CHECK((CHILD(0)->flags & POLICE_CHASING) != 0);
    CHECK_FLOAT(record.target.x, 199.0F);
    roll_all(0.9999F);
    police_siren_1_materials[0].attrflags = (Uint32)SIREN_DARK;
    CHECK_INT(until_mode(POLICE_CHASE), 21);
    CHECK_INT(POLICE_SPOT(&record), 3);
    CHECK_INT(record.last_mode, POLICE_START);
    CHECK_NEAR(POLICE_THRUST(&record), 3.05F, 1e-3F);
    CHECK_NEAR(POLICE_GLOW(&record), 0.42F, 1e-3F);
    CHECK_INT(sirens, 21);
    CHECK_INT((int)police_siren_1_materials[0].attrflags, 0);
    CHECK_NEAR(record.frame, 21 * 0.4F, 1e-3F);
}

TEST(it_flies_at_the_player_it_chases)
{
    Float nearest = 1000.0F;
    int i;

    start();
    hero.pos.x = 100.0F;
    hero.pos.z = -100.0F;
    until_mode(POLICE_CHASE);
    for (i = 0; i < 300; i++) {
        Float away;

        step(1);
        CHECK_INT(CHILD(0)->mode, POLICE_CHASE);
        away = point_distance_across(&CHILD(0)->pos, &hero.pos);
        nearest = away < nearest ? away : nearest;
    }
    CHECK(nearest < 15.0F);
    CHECK_INT(spots, 0);
    CHECK(dust > 0);
    on_screen = FALSE;
    step(1);
    CHECK_INT(spots, 1);
    CHECK_FLOAT(record.target.x, 100.0F);
}

TEST(a_player_gone_sends_it_home)
{
    start();
    hero.pos.x = 150.0F;
    until_mode(POLICE_CHASE);
    CHILD(0)->pos.x = 100.0F;
    hero.pos.x = 5000.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_CHASE);
    CHECK_FLOAT(record.target.x, 0.0F);
    until_mode(POLICE_RETURN);
    CHECK(njAbs(CHILD(0)->pos.x) < 31.0F);
    POLICE_GLOW(&record) = 1.0F;
    step(10);
    CHECK_NEAR(POLICE_GLOW(&record), 0.95F, 1e-3F);
    CHECK((police_siren_1_materials[0].attrflags & (Uint32)SIREN_DARK) != 0);
    until_mode(POLICE_WAIT);
    CHECK(enemy_home_distance2(CHILD(0), &record) < 100.0F);
    CHECK_INT(CHILD(0)->timer, 1);
}

TEST(out_of_its_range_it_drops_the_chase)
{
    start();
    CHILD(0)->mode = POLICE_CHASE;
    CHILD(0)->scl.z = 20.0F;
    CHILD(0)->pos.x = 319.0F;
    hero.pos.x = 320.0F;
    step(1);
    CHECK((CHILD(0)->flags & POLICE_CHASING) != 0);
    CHECK_FLOAT(record.target.x, 320.0F);
    CHILD(0)->pos.x = 321.0F;
    step(1);
    CHECK((CHILD(0)->flags & POLICE_CHASING) == 0);
    CHECK_FLOAT(record.target.x, 0.0F);
    CHECK_INT(CHILD(0)->mode, POLICE_CHASE);
    CHILD(0)->scl.z = -299.0F; /* near home, but out of a range of 1 */
    CHILD(0)->pos.x = 9.0F;
    CHILD(0)->pos.y = 0.5F;
    record.motion.speed.x = record.motion.speed.y = 0.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_RETURN);
}

TEST(on_its_way_home_it_may_start_again)
{
    start();
    CHILD(0)->mode = POLICE_RETURN;
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->ang.y = 0x1000;
    step(1);
    CHECK_INT(CHILD(0)->ang.y, 0xe00);
    CHECK(CHILD(0)->pos.x < 100.0F); /* home pulls it */
    CHECK_INT(CHILD(0)->mode, POLICE_RETURN);
    hero.pos.x = 150.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_START);
    CHILD(0)->mode = POLICE_RETURN;
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->timer = 151;
    hero.pos.x = 5000.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_WAIT);
}

/* ---- flight -------------------------------------------------------------- */

TEST(it_banks_toward_its_aim)
{
    start();
    record.target.z = -100.0F; /* a quarter turn to its left */
    record.turn_speed = 0;
    police_turn(CHILD(0), &record);
    CHECK_INT((Sint16)POLICE_BANK(&record), -48);
    police_turn_hard(CHILD(0), &record);
    CHECK_INT((Sint16)POLICE_BANK(&record), -48 - 96);
    record.target.z = 100.0F;
    POLICE_BANK(&record) = 0;
    police_turn(CHILD(0), &record);
    CHECK_INT((Sint16)POLICE_BANK(&record), 48);
    police_turn_hard(CHILD(0), &record);
    CHECK_INT((Sint16)POLICE_BANK(&record), 48 + 96);
    record.target.x = 100.0F;
    record.target.z = 0.0F;
    POLICE_BANK(&record) = 0x400;
    police_turn(CHILD(0), &record);
    CHECK_INT(POLICE_BANK(&record), 0x400 - 128);
    police_turn_hard(CHILD(0), &record);
    CHECK_INT(POLICE_BANK(&record), 0x400 - 128 - 192);
}

TEST(its_thrust_falls_with_the_distance)
{
    static const struct {
        Float x, y, thrust;
        int turn;
        Float dive;
    } aims[] = {{150.0F, 0.0F, 0.0765F, 0x140, 0.0F},
                {100.0F, 0.0F, 0.0714F, 0x160, 0.0F},
                {50.0F, 9.0F, 0.03315F, 0x1b0, 0.0F},
                {50.0F, 10.0F, 0.0765F, 0x1b0, 0.0F},
                {20.0F, 9.0F, 0.0255F, 0x210, 0.0F},
                {20.0F, 10.0F, 0.0765F, 0x210, -0.08F}};
    int i;

    for (i = 0; i < 6; i++) {
        start();
        record.target.x = aims[i].x;
        record.target.y = aims[i].y + 2.0F;
        traffic_act2_nearest.pos.y = 2.0F;
        police_accelerate(CHILD(0), &record);
        CHECK_NEAR(record.motion.accel.x, aims[i].thrust, 1e-5F);
        CHECK_NEAR(record.motion.accel.z, 0.0F, 1e-6F);
        CHECK_FLOAT(record.motion.accel.y, aims[i].dive);
        CHECK_INT(record.turn_speed, aims[i].turn);
        CHECK_FLOAT(POLICE_THROTTLE(&record), 0.1F);
    }
}

TEST(off_its_aim_it_thrusts_less)
{
    static const struct {
        int away;
        Float share, throttle;
    } turns[] = {{0x1fff, 1.0F, 0.1F},
                 {0x2100, 0.7F, 0.1F},
                 {0x4100, 0.4F, 0.1F},
                 {0x6100, 0.2F, 0.1F},
                 {0x7fff, 0.2F, 0.1F}};
    int i;

    for (i = 0; i < 5; i++) {
        start();
        record.target.x = 200.0F;
        CHILD(0)->ang.y = turns[i].away;
        police_accelerate(CHILD(0), &record);
        CHECK_NEAR(njScalor(&record.motion.accel), 0.0765F * turns[i].share,
                   1e-5F);
        CHECK_FLOAT(POLICE_THROTTLE(&record), turns[i].throttle);
        POLICE_THROTTLE(&record) = 0.95F;
        police_accelerate(CHILD(0), &record);
        CHECK_NEAR(POLICE_THROTTLE(&record), 0.85F, 1e-5F);
    }
}

TEST(a_bank_pushes_it_sideways)
{
    static const struct {
        Angle bank;
        Float push;
    } banks[] = {{NJM_DEG_ANG(5), 0.014F},
                 {NJM_DEG_ANG(10), 0.028F},
                 {NJM_DEG_ANG(40), 0.028F},
                 {-NJM_DEG_ANG(5), -0.014F},
                 {-NJM_DEG_ANG(40), -0.028F}};
    int i;

    for (i = 0; i < 5; i++) {
        start();
        record.target.x = 200.0F;
        POLICE_BANK(&record) = banks[i].bank;
        police_accelerate(CHILD(0), &record);
        CHECK_NEAR(record.motion.accel.z, banks[i].push, 1e-5F);
        CHILD(0)->flags &= ~POLICE_CHASING;
        record.motion.accel.x = record.motion.accel.z = 0.0F;
        police_accelerate(CHILD(0), &record);
        CHECK_NEAR(record.motion.accel.z, banks[i].push * 0.35F, 1e-5F);
        CHECK_NEAR(record.motion.accel.x, 0.0765F * 0.35F, 1e-5F);
    }
}

TEST(it_pitches_as_its_speed_changes)
{
    start();
    record.motion.accel.x = 1.0F;
    police_fly(CHILD(0), &record);
    CHECK_FLOAT(CHILD(0)->pos.x, 1.0F);
    CHECK_FLOAT(CHILD(0)->pos.y, 0.5F - 0.22F);
    CHECK_FLOAT(record.motion.accel.x, 0.0F);
    CHECK_INT((Sint16)POLICE_PITCH(&record), -112);
    record.motion.accel.x = 0.01F; /* hardly a change */
    police_fly(CHILD(0), &record);
    CHECK_INT((Sint16)POLICE_PITCH(&record), 0);
    record.motion.speed.x = 0.5F;
    police_fly(CHILD(0), &record);
    CHECK_INT(POLICE_PITCH(&record), 112);
}

TEST(it_drifts_home_slower)
{
    start();
    record.home.x = 100.0F;
    record.home.z = -100.0F;
    record.motion.speed.x = 0.0009F;
    record.motion.speed.y = 0.009F;
    record.motion.speed.z = -1.0F;
    police_fly_home(CHILD(0), &record);
    CHECK_NEAR(record.motion.speed.x, 0.01F, 1e-4F);
    CHECK_NEAR(record.motion.speed.y, -0.22F, 1e-3F);
    CHECK_NEAR(record.motion.speed.z, -0.962F, 1e-5F);
    CHECK_INT((Sint16)POLICE_PITCH(&record), -112);
    record.motion.speed.z = -0.95F; /* a fall of 0.02 pitches it here */
    CHILD(0)->mode = POLICE_RETURN;
    police_fly_home(CHILD(0), &record);
    CHECK_INT((Sint16)POLICE_PITCH(&record), 0);
    CHECK_INT(CHILD(0)->mode, POLICE_RETURN);
    CHILD(0)->pos = record.home;
    record.motion.speed.x = record.motion.speed.z = 0.0F;
    police_fly_home(CHILD(0), &record);
    CHECK_INT(CHILD(0)->mode, POLICE_WAIT);
    CHECK_INT(record.last_mode, POLICE_RETURN);
}

/* ---- the hover ----------------------------------------------------------- */

TEST(it_leans_with_the_floor)
{
    start();
    floor_slope.x = 0x400;
    floor_slope.z = -0x100;
    police_hover(CHILD(0), &record);
    CHECK_INT((Sint16)CHILD(0)->ang.x, 0xe0);
    CHECK_INT((Sint16)CHILD(0)->ang.z, -0xe0);
    CHECK_NEAR(record.motion.accel.y, 2.0F * 1.1F / 8.6F, 1e-5F);
    has_floor = FALSE;
    record.motion.accel.y = 0.0F;
    CHILD(0)->mode = POLICE_CHASE;
    police_hover(CHILD(0), &record);
    CHECK_INT(CHILD(0)->ang.x, 0);
    CHECK_INT(CHILD(0)->ang.z, 0);
    /* half a unit over the last floor */
    CHECK_NEAR(record.motion.accel.y, 2.0F * 0.85F / 7.3F, 1e-5F);
    CHECK_INT(dust, 0);
}

TEST(over_a_drop_it_holds_its_height)
{
    start();
    floor_at = -100.0F;
    police_hover(CHILD(0), &record);
    CHECK_FLOAT(POLICE_FLOOR(&record), 0.5F);
    CHECK_NEAR(record.motion.accel.y, 2.0F * 0.85F / 6.8F, 1e-5F);
    record.motion.accel.y = 0.0F;
    CHILD(0)->pos.y = -6.0F; /* it sinks, and the thrust has its limit */
    police_hover(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.8F);
    has_floor = FALSE;
    record.motion.accel.y = 0.0F;
    police_hover(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.8F);
    has_floor = TRUE;
    CHILD(0)->pos.y = -100.0F;
    police_hover(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.7F);
    CHECK_FLOAT(POLICE_FLOOR(&record), -100.0F);
}

TEST(its_speed_lifts_it_to_a_limit)
{
    start();
    POLICE_SPEED2(&record) = 1.0F;
    police_hover(CHILD(0), &record);
    CHECK_NEAR(record.motion.accel.y, 2.0F * 1.36F / 8.6F, 1e-5F);
    POLICE_SPEED2(&record) = 100.0F;
    record.motion.accel.y = 0.0F;
    police_hover(CHILD(0), &record);
    CHECK_NEAR(record.motion.accel.y, 2.0F * 1.9F / 8.6F, 1e-5F);
}

TEST(its_downwash_blows_dust_near_the_floor)
{
    start();
    CHILD(0)->mode = POLICE_CHASE;
    CHILD(0)->pos.y = 1.5F;
    roll_all(1.0F / 4.0F);
    police_hover(CHILD(0), &record);
    CHECK_INT(dust, 1);
    CHECK_NEAR(police_downwash.scale, 0.9F, 1e-5F);
    CHECK_NEAR(police_downwash.speed.x, -1.0F, 1e-4F);
    CHECK_AT(police_downwash.pos, -4.0F, 1.5F, -4.0F);
    CHILD(0)->pos.y = 9.4F;
    police_hover(CHILD(0), &record);
    CHECK_INT(dust, 1);
    CHILD(0)->pos.y = -6.5F;
    police_hover(CHILD(0), &record);
    CHECK_INT(dust, 1);
    CHILD(0)->pos.y = 1.5F;
    CHILD(0)->mode = POLICE_WAIT;
    wall = ENEMY_ON_WALL;
    police_hover(CHILD(0), &record);
    CHECK_INT(dust, 1);
    CHECK_FLOAT(record.scale_speed, 0.3F);
}

/* ---- touches ------------------------------------------------------------- */

TEST(an_object_it_touches_lifts_it)
{
    start();
    touch.kind = COLLISION_OBJECT;
    hero.pos.x = 30.0F;
    hero.pos.y = 39.0F;
    police_touch(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.0F);
    children[0].collision.flags |= COLLISION_HIT;
    police_touch(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.02F);
    hero.pos.y = 40.0F;
    police_touch(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.22F);
    touch.kind = COLLISION_PLAYER;
    police_touch(CHILD(0), &record);
    CHECK_FLOAT(record.motion.accel.y, 0.22F);
}

TEST(a_hit_blows_it_up)
{
    start();
    CHILD(0)->mode = POLICE_CHASE;
    children[0].collision.flags |= COLLISION_HIT;
    touch.kind = COLLISION_PLAYER;
    hit_counts = TRUE;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    step(1);
    CHECK_INT(CHILD(0)->mode, POLICE_HIT);
    CHECK_INT(CHILD(0)->flags & COLLISION_DAMAGED, 0);
    hit_counts = FALSE;
    CHECK_INT(until_mode(POLICE_GONE), 12);
    CHECK_INT(blasts, 0);
    registered = 0;
    step(1);
    CHECK_INT(blasts, 1);
    CHECK_INT(debris, 8);
    CHECK_INT(animals, 1);
    CHECK_INT(ended, 1);
    CHECK_INT(gone, 1);
    CHECK_INT(taken, 1);
    CHECK_INT(registered, 0);
}

/* ---- the drawing --------------------------------------------------------- */

TEST(the_driver_looks_a_quarter_turn_at_most)
{
    start();
    record.aim_y = 0x300;
    police_look(CHILD(0), &record);
    CHECK_INT(POLICE_LOOK(&record), 0x300);
    record.aim_y = 0x7000;
    police_look(CHILD(0), &record);
    CHECK_INT(POLICE_LOOK(&record), 0x660);
    while (POLICE_LOOK(&record) < 0x3f00) {
        police_look(CHILD(0), &record);
    }
    police_look(CHILD(0), &record);
    CHECK_INT(POLICE_LOOK(&record), 0x3ff1);
    record.aim_y = 0x9000;
    for (POLICE_LOOK(&record) = 0; POLICE_LOOK(&record) != 0xc010;) {
        police_look(CHILD(0), &record);
        CHECK(POLICE_LOOK(&record) == 0xc010 || record.angles[1] > 0xc010);
    }
}

TEST(it_draws_the_car_and_its_driver)
{
    start();
    viewed = TRUE;
    frame_step = 1; /* the lights belong to a frame's first */
    record.frame = 12.5F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(actions, 1);
    CHECK_FLOAT(record.frame, 2.5F);
    CHECK_INT(springs, 1);
    CHECK_INT(sprites, 0);
    CHECK_AT(driver_at, 1.0F, 6.5F, 0.0F);
    CHECK_AT(driver_ahead, 2.0F, 6.5F, 0.0F);
    CHILD(0)->ang.y = 0x4000;
    POLICE_LOOK(&record) = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(driver_at, 0.0F, 6.5F, -1.0F);
    CHECK_AT(driver_ahead, -1.0F, 6.5F, -1.0F);
    viewed = FALSE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(actions, 2);
}

TEST(the_driver_leans_half_against_the_bank)
{
    start();
    viewed = TRUE;
    frame_step = 1;
    CHILD(0)->pos.y = 0.0F;
    POLICE_BANK(&record) = 0x4000; /* the car on its side */
    children[0].task.draw(&children[0].task);
    /* 5 along the car's up, then 1 leaning back halfway */
    CHECK_AT(driver_at, 1.0F, 0.7071F, 5.7071F);
}

TEST(a_second_picture_leaves_the_record_be)
{
    start();
    viewed = TRUE;
    frame_step = 1;
    record.frame = 12.5F;
    record.scale_speed = 0.2F;
    frame_redrawing = TRUE;
    children[0].task.draw(&children[0].task);
    frame_redrawing = FALSE;
    CHECK_FLOAT(record.frame, 12.5F);
    CHECK_FLOAT(CHILD(0)->scl.y, 1.1F);
    CHECK_FLOAT(CHILD(0)->scl.x, 0.9F);
}

TEST(its_lights_glow_by_its_strength)
{
    int i;

    start();
    CHILD(0)->pos.y = 0.0F;
    viewed = TRUE;
    POLICE_GLOW(&record) = 0.5F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(sprites, 6);
    CHECK_INT(panlights, 2);
    /* the headlight, halfway to the camera, faces across its view: its
     * brightness falls below 0, to -0.2 of the glow */
    CHECK_AT(glows[0], 5.7F, 1.2F, 50.0F);
    CHECK_NEAR(alphas[0], 0.0F, 1e-4F);
    /* its spot on the road, 55 and its height off the floor, times 0.7 */
    CHECK_AT(glows[1], 38.85F, 0.2F, 0.0F);
    CHECK_NEAR(alphas[1], 0.5F * (2.5F - (32.4F * 0.03F)) * 0.3F, 1e-4F);
    /* the lamps lie 2 nearer the camera. the first two face across and at it */
    CHECK_NEAR(alphas[2], 0.05F, 1e-3F);
    CHECK_NEAR(alphas[3], 0.55F, 1e-3F);
    for (i = 0; i < 4; i++) {
        NJS_POINT3 lamp = police_lamps[i];

        CHECK_NEAR(njDistanceP2P(&glows[2 + i], &lamp), 2.0F, 1e-3F);
        CHECK(glows[2 + i].z > lamp.z);
    }
    CHECK_AT(flames[0].pos, -10.5F, 5.6F, 0.0F);
    CHECK_AT(flames[0].speed, -1.4F, 0.0F, 0.0F);
    CHECK_FLOAT(flames[0].growth, 1.0F);
    CHECK_FLOAT(flames[0].color.a, 0.5F);
    CHECK_AT(flames[1].pos, -9.7F, 2.3F, 0.0F);
    CHECK_AT(flames[1].speed, -0.96F, -0.36F, 0.0F);
    CHECK_FLOAT(flames[1].color.a, 0.4F);
}

TEST(its_headlight_dazzles_a_camera_ahead)
{
    Float dot, bright;

    start();
    CHILD(0)->pos.y = 0.0F;
    viewed = TRUE;
    POLICE_GLOW(&record) = 0.5F;
    camera.pos.x = 100.0F;
    camera.pos.z = 0.0F;
    camera.ang.y = 0x4000; /* it looks back along -x */
    children[0].task.draw(&children[0].task);
    dot = 1.0F;
    bright = ((dot / (1.4F - dot)) - 0.2F) * 0.5F;
    CHECK_NEAR(alphas[0], bright + 0.1F, 1e-2F);
    camera.pos.x = -100.0F; /* behind the car */
    camera.ang.y = 0xc000;
    sprites = 0;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(alphas[0], 0.1F, 1e-4F);
    camera.ang.y = 0x4000; /* it looks the other way */
    sprites = 0;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(alphas[0], 0.1F, 1e-4F);
}

TEST(land_above_the_headlight_hides_the_rest)
{
    start();
    viewed = TRUE;
    land = CHILD(0)->pos.y + 2.5F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(sprites, 1);
    CHECK_INT(panlights, 0);
}

/* ---- the editor ---------------------------------------------------------- */

TEST(the_editor_shows_its_range)
{
    start();
    edit_mode = 1;
    CHILD(0)->scl.z = 25.0F;
    step(1);
    CHECK_INT(lines, 32);
    CHECK_NEAR(line_length, 2.0F * 325.0F * njSin(0x400), 0.05F);
    CHECK_INT(labels, 0);
    CHECK_INT(drivers, 1);
    CHECK_INT(registered, 0);
    editing = TRUE;
    step(1);
    CHECK_INT(labels, 7);
    CHECK_STR(label, "<        >");
    step(26);
    CHECK_STR(label, "< POLICE >");
    step(24);
    CHECK_INT(CHILD(0)->tick, 0x33);
    step(1);
    CHECK_INT(CHILD(0)->tick, 0);
}
