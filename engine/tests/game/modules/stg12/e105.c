/* modules/stg12/e105.c: E-105's introduction, its eight launchers, and its
 * defeat */
#include "check.h"

#include <ninja.h>

#include "stg12/e105.c"

#define OWN_HEAP_CALLOC
#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define STATE (&room)
#define SENSOR(i) (&children[1 + (i)])

static NJS_MATRIX stack[16];
static struct e105 room;
static struct lockon_target targets[LAUNCHERS + 1];
static struct task his, ring, shot;
static struct task *present;
static struct task_work hero;
static struct task_motion his_motion;
static struct collision_work touch;
static PDS_PERIPHERAL pad;
static Bool editing;
static int stops, starts, pads_on, pads_off, swings, names, music, gauges;
static int restores, sweeps, rays, bombs, animals, clears, taken, let_go;
static int launches, broken_drawn, launchers_drawn, heads_drawn, rings_drawn;
static int heard_hit, heard_blast, heard_off, heard_down, bobbed;
static NJS_POINT3 bomb_at, sweep_at, head_at, head_side, launcher_at[8];
static Float bomb_scale;
static struct task *launched;

/* ---- the fakes ---------------------------------------------------------- */

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, (int)sizeof room);
    memset(&room, 0, sizeof room);
    return &room;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    CHECK(made >= 2 && made <= LAUNCHERS + 1);
    task->motion = &targets[made - 1].motion;
    return &targets[made - 1];
}

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return present;
}

void time_stop(void)
{
    stops++;
}

void time_start(void)
{
    starts++;
}

void pad_enable(void)
{
    pads_on++;
}

void pad_disable(void)
{
    pads_off++;
}

void camera_start_swing(struct task_work *work, Float height, Float distance,
                        int swing_steps)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_FLOAT(height, 30.0F);
    CHECK_FLOAT(distance, 80.0F);
    CHECK_INT(swing_steps, 240);
    swings++;
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(mode, CAMERA_MODE_CHAOS_STINIT);
    CHECK_INT(adjust, 0);
}

void boss_name_create(const char *text, int x, int y, int delay)
{
    CHECK_PTR(text, boss_title);
    CHECK_INT(x, -1);
    CHECK_INT(y, 240);
    CHECK_INT(delay, 120);
    names++;
}

void stream_request_music(int track)
{
    CHECK_INT(track, MUSIC_BOSSTRGT);
    music++;
}

void life_gauge_create(int x, int y, int units)
{
    CHECK_INT(x + y, 0);
    CHECK_INT(units, 4);
    gauges++;
}

void shelter_camera_restore(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    restores++;
}

void shelter_camera_sweep_start(NJS_POINT3 *target, Angle ang, int steps)
{
    sweep_at = *target;
    CHECK_INT(ang, 0);
    CHECK_INT(steps, 480);
    sweeps++;
}

void shelter_ray_create(NJS_POINT3 *pos, Float length)
{
    CHECK_PTR(pos, &room.burst_origin);
    CHECK_FLOAT(length, 120.0F);
    CHECK(room.timer <= 360 && room.timer >= 60);
    rays++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    bomb_at = *pos;
    bomb_scale = scale;
    bombs++;
}

struct task_work *animal_create_staying(Float x, Float y, Float z,
                                        void (*start)(struct task *task))
{
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y + 45.0F);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK(start == animal_start_kuja);
    animals++;
    return NULL;
}

void stage_clear(void)
{
    clears++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    CHECK(se == SE_E105_HEAD_OFF || se == SE_E105_DOWN);
    heard_off += se == SE_E105_HEAD_OFF;
    heard_down += se == SE_E105_DOWN;
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, se == SE_EXPLOSION ? -16 : 0);
    heard_blast += se == SE_EXPLOSION;
    heard_hit += se == SE_E105_HIT;
    return 0;
}

struct task *lockon_of_shot(struct task *task)
{
    CHECK_PTR(task, &shot);
    return &ring;
}

void lockon_release(struct task *target)
{
    LOCKON_TARGET(target)->lockon = NULL;
    taken++;
}

void lockon_release_hit(struct task *target)
{
    CHECK((struct child *)target > children);
    let_go++;
}

struct task *e105_missile_create(NJS_POINT3 *anchor, NJS_VECTOR *dir)
{
    int i = 0;

    while (anchor != &room.launcher[i].missile_pos) {
        CHECK(++i < LAUNCHERS);
    }
    CHECK_PTR(dir, &room.launcher[i].missile_dir);
    return task_create(TASK_WORK, 3, task_kill);
}

void e105_missile_release(struct task *task)
{
    CHECK(task != NULL);
    launched = task;
    launches++;
}

Float vector_inner_product(NJS_VECTOR *a, NJS_VECTOR *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

#undef vector_unit_across
Float vector_unit_across(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    Float scale = 1.0F / vector_magnitude_across(vector);

    out->x = vector->x * scale;
    out->y = 0.0F;
    out->z = vector->z * scale;
    return scale;
}

void draw_tree(NJS_OBJECT *object)
{
    if (object == &e105_head_object) {
        head_at = placed(0.0F, 0.0F, 0.0F);
        head_side = placed(1.0F, 0.0F, 0.0F);
        heads_drawn++;
    } else if (object == &e105_ring_1_object || object == &e105_ring_2_object) {
        rings_drawn++;
    } else {
        launcher_at[launchers_drawn % LAUNCHERS] = placed(0.0F, 0.0F, 0.0F);
        launchers_drawn++;
        broken_drawn += object == e105_broken_launcher_object;
        CHECK(object == &e105_launcher_object ||
              object == e105_broken_launcher_object);
    }
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    int i;

    CHECK_PTR(object, &e105_ring_3_object);
    CHECK_PTR(motion, &e105_ring_motion);
    CHECK_FLOAT(frame, 0.0F);
    for (i = 0; i < BOBS; i++) {
        NJS_POINT3 before = placed(0.0F, 0.0F, 0.0F);

        bob_motion_part(bob_objects[i]);
        CHECK_NEAR(placed(0.0F, 0.0F, 0.0F).y, before.y + room.bob[i].offset,
                   1e-3F);
        bobbed++;
        njTranslate(NULL, 0.0F, -room.bob[i].offset, 0.0F);
    }
    bob_motion_part(&e105_head_object); /* a part that doesn't bob */
}

/* ---- the setup ---------------------------------------------------------- */

static void begin(void)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(targets, 0, sizeof targets);
    memset(&hero, 0, sizeof hero);
    memset(&his_motion, 0, sizeof his_motion);
    memset(&touch, 0, sizeof touch);
    memset(&pad, 0, sizeof pad);
    his.work = &hero;
    present = &his;
    player_motion[0] = &his_motion;
    per_info[0] = &pad;
    editing = FALSE;
    frame_step = 0;
    camera_swing_done = 0;
    e105_missile_count = 0;
    stops = starts = pads_on = pads_off = swings = names = music = gauges = 0;
    restores = sweeps = rays = bombs = animals = clears = taken = let_go = 0;
    launches = broken_drawn = launchers_drawn = heads_drawn = rings_drawn = 0;
    heard_hit = heard_blast = heard_off = heard_down = bobbed = 0;
    task_create(TASK_WORK, 2, e105_start);
    /* ahead of launcher 0, and a little to launcher 2's side */
    hero.pos.x = 10.0F;
    hero.pos.z = 100.0F;
    hero.flags = PLAYER_ON_GROUND;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void begin_fight(void)
{
    begin();
    run(3);
    CHILD(0)->submode = 2;
    camera_swing_done = 1;
    run(1);
    CHECK_INT(CHILD(0)->mode, E105_FIGHT);
    CHECK_INT(CHILD(0)->submode, 0);
}

/* the shot E-102 aimed at launcher i's sensor lands */
static void shoot(int i)
{
    touch.kind = COLLISION_ATTACK;
    touch.owner = &shot;
    SENSOR(i)->collision.hit = &touch;
    SENSOR(i)->body.work.flags |= COLLISION_DAMAGED;
    targets[1 + i].lockon = &ring;
}

/* ---- the introduction ---------------------------------------------------- */

TEST(it_starts_with_eight_sensors)
{
    int i;

    begin();
    roll_all(0.25F);
    run(1);
    CHECK_INT(made, 9);
    CHECK_INT(stops, 1);
    CHECK_FLOAT(children[0].collision.radius, 100.0F);
    CHECK_INT(children[0].collision.count, 2);
    for (i = 0; i < LAUNCHERS; i++) {
        CHECK_PTR(room.launcher[i].sensor, &SENSOR(i)->task);
        CHECK_INT(SENSOR(i)->collision.kind, COLLISION_ITEM);
        CHECK_INT(SENSOR(i)->shapes[0].levels & SHAPE_GUARD, GUARD(2));
        CHECK_FLOAT(SENSOR(i)->collision.radius, 200.0F);
    }
    for (i = 0; i < BOBS; i++) {
        CHECK_NEAR(room.bob[i].offset, -15.0F, 1e-3F);
    }
    present = NULL;
    run(2);
    CHECK(children[0].task.step == wait_for_player);
    his.work = NULL;
    present = &his;
    run(1);
    CHECK(children[0].task.step == wait_for_player);
    his.work = &hero;
    run(1);
    CHECK(children[0].task.step == step);
}

TEST(it_waits_for_him_to_stand_in_the_arena)
{
    static const struct {
        Float x, y;
        int ground, inside;
    } spots[] = {{0.0F, 200.0F, 1, 1},    {200.0F, 150.0F, 1, 1},
                 {-200.0F, 300.0F, 1, 1}, {201.0F, 200.0F, 1, 0},
                 {0.0F, 149.0F, 1, 0},    {0.0F, 301.0F, 1, 0},
                 {0.0F, 200.0F, 0, 0}};
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        run(3);
        CHECK_INT(CHILD(0)->submode, 1);
        CHECK_FLOAT(life_gauge_health, 4.0F);
        hero.pos.x = spots[i].x;
        hero.pos.y = spots[i].y;
        hero.pos.z = -3600.0F;
        hero.flags = spots[i].ground ? PLAYER_ON_GROUND : 0;
        run(1);
        CHECK_INT(CHILD(0)->submode, 1 + spots[i].inside);
        CHECK_INT(swings, spots[i].inside);
        CHECK_INT(names, spots[i].inside);
        CHECK_INT(music, spots[i].inside);
        CHECK_INT(pads_off, spots[i].inside);
    }
}

TEST(the_fight_starts_once_the_camera_is_round)
{
    begin();
    run(3);
    CHILD(0)->submode = 2;
    run(5);
    CHECK_INT(CHILD(0)->mode, E105_INTRO);
    CHECK_INT(starts, 0);
    camera_swing_done = 1;
    run(1);
    CHECK_INT(CHILD(0)->mode, E105_FIGHT);
    CHECK_INT(room.previous_mode, E105_INTRO);
    CHECK_INT(starts, 1);
    CHECK_INT(pads_on, 1);
    CHECK_INT(gauges, 1);
    CHECK_INT(restores, 1);
}

/* ---- the fight ----------------------------------------------------------- */

TEST(its_head_turns_after_him)
{
    int i, off;

    begin_fight();
    his_motion.speed.x = -20.0F; /* he will be at x -10 */
    for (i = 0; i < 600; i++) {
        run(1);
        CHECK(room.rotation_speed[HEAD] <= 0x444);
        CHECK(room.rotation_speed[HEAD] >= -0x444);
    }
    CHECK_FLOAT(room.target.x, -10.0F);
    CHECK_INT(room.target_heading, angle_arc_tan2(-100.0F, 10.0F));
    off = angle_distance(room.rotation[HEAD], room.target_heading);
    CHECK(off < 1000); /* a thousandth of less turns it by 0 */
    room.rotation[HEAD] = room.target_heading + 90;
    room.rotation_speed[HEAD] = 0;
    run(1);
    CHECK_INT(room.rotation[HEAD], room.target_heading);
    room.rotation[HEAD] = room.target_heading + 91;
    run(1);
    CHECK_INT(room.rotation[HEAD], room.target_heading + 91);
}

TEST(its_rings_ease_to_their_speeds)
{
    begin_fight();
    room.target_speed[RING_1] = 0x100;
    room.target_speed[RING_3] = -0x100;
    run(1);
    CHECK_INT(room.rotation_speed[RING_1], 5);
    CHECK_INT(room.rotation[RING_1], 0);
    run(1);
    CHECK_INT(room.rotation[RING_1], 5);
    CHECK_INT(room.rotation[RING_3], -5);
    CHECK_INT(room.rotation[RING_2], 0);
    run(400);
    CHECK_NEAR((Float)room.rotation_speed[RING_1], 256.0F, 50.0F);
}

TEST(its_launchers_ride_the_second_ring)
{
    begin_fight();
    CHILD(0)->pos.x = 5.0F;
    run(1);
    CHECK_AT(room.launcher[0].origin, 5.0F, 20.0F, 22.5F);
    CHECK_AT(room.launcher[0].sensor_pos, 5.0F, 20.0F, 46.5F);
    CHECK_AT(room.launcher[2].sensor_pos, 51.5F, 20.0F, 0.0F);
    CHECK_AT(room.launcher[4].origin, 5.0F, 20.0F, -22.5F);
    CHECK_AT(SENSOR(2)->body.work.pos, 51.5F, 20.0F, 0.0F);
    room.rotation[RING_2] = 0x4000;
    run(1);
    CHECK_AT(room.launcher[0].sensor_pos, -41.5F, 20.0F, 0.0F);
}

TEST(only_sensors_facing_him_are_open)
{
    begin_fight();
    registered = let_go = 0;
    run(1);
    CHECK_INT(registered, 4 + 1); /* 0, 1, 2 and 7, then its body */
    CHECK_INT(let_go, 4);
}

TEST(a_launcher_holds_and_launches_a_missile)
{
    struct launcher *launcher = &room.launcher[0];
    Float least = 0.0F;
    int count;

    begin_fight();
    run(1);
    CHECK_INT(launcher->mode, LAUNCHER_ARM);
    run(1);
    CHECK_INT(launcher->mode, LAUNCHER_EXTEND);
    CHECK(launcher->missile != NULL);
    CHECK_NEAR(launcher->extension, 1.44F, 1e-4F);
    CHECK_AT(launcher->missile_pos, 0.0F, 20.0F, 23.94F);
    CHECK_AT(launcher->missile_dir, 0.0F, 0.0F, 1.0F);
    for (count = 1; launcher->mode == LAUNCHER_EXTEND; count++) {
        run(1);
        CHECK(count < 200);
    }
    CHECK_NEAR((Float)count, 52.0F, 1.0F);
    CHECK_INT(launches, 0);
    run(1);
    CHECK(launches > 0);
    CHECK_PTR(launcher->missile, NULL);
    CHECK_INT(launcher->mode, LAUNCHER_RECOIL);
    for (count = 0; launcher->mode == LAUNCHER_RECOIL; count++) {
        run(1);
        least = launcher->recoil < least ? launcher->recoil : least;
        CHECK(count < 200);
    }
    CHECK_NEAR((Float)count, 34.0F, 1.0F);
    CHECK(least < -6.0F && least > -9.0F);
    CHECK_FLOAT(launcher->recoil, 0.0F);
    CHECK_INT(launcher->mode, LAUNCHER_READY);
}

TEST(each_launcher_arms_at_its_own_pace)
{
    int i;

    begin_fight();
    e105_missile_count = MISSILES;
    run(20);
    for (i = 0; i < LAUNCHERS; i++) {
        CHECK_INT(room.launcher[i].mode, LAUNCHER_READY);
    }
    e105_missile_count = MISSILES - 1;
    room.steps = 59;
    run(1); /* step 60: every tenfold of 1, 2, 3 and 6 */
    for (i = 0; i < LAUNCHERS; i++) {
        CHECK_INT(room.launcher[i].mode,
                  i <= 3 || i == 6 ? LAUNCHER_ARM : LAUNCHER_READY);
    }
}

TEST(a_launcher_already_holding_one_makes_none)
{
    begin_fight();
    room.launcher[0].mode = LAUNCHER_ARM;
    room.launcher[0].missile = &shot;
    run(1);
    CHECK_INT(room.launcher[0].mode, LAUNCHER_READY);
    CHECK_INT(made, 9);
    room.launcher[0].missile = NULL;
}

TEST(a_shot_at_its_sensor_breaks_a_launcher)
{
    begin_fight();
    run(2);
    CHECK(room.launcher[0].missile != NULL);
    shoot(0);
    run(1);
    CHECK_INT(room.launcher[0].mode, LAUNCHER_BROKEN);
    CHECK_PTR(room.launcher[0].missile, NULL);
    CHECK_INT(killed, 1);
    CHECK_INT(taken, 1);
    CHECK_INT(heard_hit, 1);
    CHECK_INT(bombs, 1);
    CHECK_AT(bomb_at, 0.0F, 20.0F, 46.5F);
    CHECK_FLOAT(room.health, 3.5F);
    CHECK_FLOAT(life_gauge_health, 3.5F);
    CHECK_INT(SENSOR(0)->shapes[0].levels & SHAPE_GUARD, GUARD(3));
    launchers_drawn = 0;
    run(1);
    CHECK_INT(broken_drawn, 2);
    CHECK_INT(CHILD(0)->mode, E105_FIGHT);
}

TEST(no_other_touch_breaks_it)
{
    static struct task stray;
    int i;

    for (i = 0; i < 5; i++) {
        begin_fight();
        shoot(1);
        if (i == 0) {
            SENSOR(1)->body.work.flags &= ~COLLISION_DAMAGED;
        } else if (i == 1) {
            touch.kind = COLLISION_PLAYER;
        } else if (i == 2) {
            targets[2].lockon = NULL;
        } else if (i == 3) {
            touch.owner = NULL;
        } else {
            targets[2].lockon = &stray; /* another shot's lock-on */
        }
        run(1);
        CHECK_FLOAT(room.health, 4.0F);
        CHECK(room.launcher[1].mode != LAUNCHER_BROKEN);
    }
}

/* ---- the defeat ---------------------------------------------------------- */

static void break_all(void)
{
    int i;

    begin_fight();
    for (i = 0; i < LAUNCHERS; i++) {
        shoot(i);
    }
    CHILD(0)->pos.x = 7.0F;
    CHILD(0)->pos.y = 200.0F;
    run(1);
}

TEST(all_eight_broken_defeat_it)
{
    break_all();
    CHECK_INT(CHILD(0)->mode, E105_DEFEAT);
    CHECK_INT(CHILD(0)->submode, 0);
    CHECK_INT(room.previous_mode, E105_FIGHT);
    CHECK_FLOAT(life_gauge_health, 0.0F);
    room.rotation_speed[HEAD] = 100;
    room.target_speed[RING_2] = 50;
    stops = 0;
    run(1);
    CHECK_INT(stops, 1);
    CHECK_INT(e105_missile_count, -1);
    CHECK_INT(room.target_speed[RING_2], 0);
    CHECK_INT(room.rotation_speed[HEAD], 95);
    CHECK_AT(room.burst_origin, 7.0F, 235.0F, 0.0F);
    hero.flags = 0;
    run(200);
    CHECK_INT(CHILD(0)->submode, 1);
    hero.flags = PLAYER_ON_GROUND;
    pads_off = 0;
    run(1);
    CHECK_INT(CHILD(0)->submode, 2);
    CHECK_INT(pads_off, 1);
    CHECK_INT(sweeps, 1);
    CHECK_AT(sweep_at, 7.0F, 245.0F, 0.0F);
}

TEST(it_bursts_and_loses_its_head)
{
    int i, count;

    break_all();
    run(1);
    run(149);
    CHECK_INT(CHILD(0)->submode, 1);
    run(1);
    CHECK_INT(CHILD(0)->submode, 2);
    bombs = 0;
    run(480 - 23);
    CHECK_INT(room.timer, 23);
    CHECK(rays > 10);
    CHECK(bombs > 20);
    CHECK_INT(heard_blast, bombs); /* a half is under 0.6 */
    CHECK_AT(bomb_at, 7.0F, 235.0F, 0.0F);
    CHECK_FLOAT(bomb_scale, 0.8F);
    roll_all(0.61F);
    heard_blast = 0;
    for (i = 22; i > 0; i--) {
        count = bombs;
        run(1);
        CHECK_INT(bombs, count + 1);
        CHECK_AT(bomb_at, 13.6F, 237.2F, 6.6F);
    }
    CHECK_INT(heard_blast, 0);
    CHECK_INT(animals, 0);
    count = made;
    heads_drawn = 0;
    run(1);
    CHECK_INT(animals, 1);
    CHECK_INT(heard_off, 1);
    CHECK_INT(made, count + 1);
    CHECK(children[made - 1].task.step == head_step);
    CHECK_FLOAT(bomb_scale, 3.0F);
    CHECK_INT(heads_drawn, 0);
    bombs = pads_on = 0;
    run(199);
    CHECK_INT(bombs, 4);
    CHECK_INT(clears, 0);
    run(1);
    CHECK_INT(clears, 1);
    CHECK_INT(pads_on, 1);
    CHECK_INT(heard_down, 1);
    run(10);
    CHECK_INT(clears, 1);
}

TEST(its_head_spins_away)
{
    struct task *head;
    NJS_POINT3 at = {1.0F, 2.0F, 3.0F};

    begin();
    rolls[0] = 0.0F;
    rolls[1] = 0.9F;
    head_create(&at, 0x4000);
    CHECK_INT(made, 2);
    head = &children[1].task;
    CHECK_AT(head->work->pos, 1.0F, 47.0F, 3.0F);
    head->step(head);
    CHECK_AT(head->work->pos, -0.2F, 49.0F, 3.0F);
    CHECK_INT(head->work->ang.x, (int)(-2.5F * 65536.0F / 360.0F));
    CHECK_INT(head->work->ang.z, (int)(2.0F * 65536.0F / 360.0F));
    CHECK_INT(head->work->ang.y, 0x4000);
    CHECK_INT(heads_drawn, 1);
    head->step(head);
    CHECK_NEAR(head->work->pos.y, 50.9F, 1e-3F);
    while (((struct head_motion *)head->extra)->age < 239) {
        head->step(head);
    }
    CHECK_INT(killed, 0);
    head->step(head);
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    bombs = 0;
    head_create(&at, 0);
    CHECK_INT(bombs, 0);
}

/* ---- the rest ------------------------------------------------------------ */

TEST(it_draws_its_parts_in_place)
{
    begin_fight();
    CHILD(0)->pos.y = 3.0F;
    room.rotation[HEAD] = 0x4000;
    room.launcher[1].recoil = -2.0F;
    heads_drawn = rings_drawn = launchers_drawn = bobbed = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(heads_drawn, 1);
    CHECK_INT(rings_drawn, 2);
    CHECK_INT(launchers_drawn, 8);
    CHECK_INT(bobbed, 6);
    CHECK_AT(head_at, 0.0F, 3.0F, 0.0F);
    CHECK_AT(head_side, -1.0F, 3.0F, 0.0F);
    CHECK_AT(launcher_at[0], 0.0F, 23.0F, 22.5F);
    CHECK_AT(launcher_at[1], 14.4957F, 23.0F, 14.4957F);
    CHECK_AT(launcher_at[2], 22.5F, 23.0F, 0.0F);
    room.flags |= HEAD_DETACHED;
    children[0].task.draw(&children[0].task);
    CHECK_INT(heads_drawn, 1);
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    CHECK_INT(bobbed, 12);
}

TEST(its_end_takes_its_sensors_and_missiles)
{
    begin_fight();
    run(2);
    CHECK(room.launcher[0].missile != NULL);
    room.launcher[3].sensor = NULL;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(killed, 8);
}

TEST(the_editor_makes_it_once)
{
    begin();
    editing = TRUE;
    run(3);
    CHECK_INT(made, 9);
    CHECK_INT(heads_drawn, 3);
    CHECK(children[0].task.step == e105_start);
}

TEST(its_debug_mode_waits_for_a_button)
{
    static const int buttons[] = {PDD_DGT_TA, PDD_DGT_TB};
    int i;

    for (i = 0; i < 2; i++) {
        begin_fight();
        CHILD(0)->mode = E105_DEBUG;
        room.next_mode = E105_DEBUG;
        restores = 0;
        run(5);
        CHECK_INT(CHILD(0)->mode, E105_DEBUG);
        pad.press = (Uint32)buttons[i];
        run(1);
        CHECK_INT(CHILD(0)->mode, E105_FIGHT);
        /* it runs once more as it ends */
        CHECK_INT(restores, 2);
    }
}
