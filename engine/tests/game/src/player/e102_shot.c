/* src/player/e102_shot.c: E-102's volleys, his shots and their effects */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/e102_shot.c"

#define ROOM 8

/* a shot's view of the work is longer than the work on this host */
union work_space {
    struct task_work work;
    char bytes[256];
};

static NJS_MATRIX stack[4];
static union work_space works[ROOM];
static struct task_motion motions[ROOM];
static struct task tasks[ROOM], *killed, *destroyed;
static int made, room, kills, destroys;
static Uint16 made_flags[ROOM];
static int made_level[ROOM];
static struct e102 own;
static struct player record;
static struct task_work player;
static struct task player_task;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    if (made >= room) {
        return NULL;
    }
    memset(&works[made], 0, sizeof works[0]);
    memset(&motions[made], 0, sizeof motions[0]);
    memset(&tasks[made], 0, sizeof tasks[0]);
    tasks[made].work = &works[made].work;
    tasks[made].motion = &motions[made];
    tasks[made].step = step;
    made_flags[made] = flags;
    made_level[made] = level;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    killed = of;
    kills++;
}

void task_destroy(struct task *of)
{
    destroyed = of;
    destroys++;
}

/* the drawing */
static NJS_ARGB material;
static int controls, blends;
static struct {
    NJS_SPRITE *sprite;
    int n;
    Float sx;
    NJS_POINT3 at;
    NJS_ARGB material;
} sprites[16];
static int sprite_count;
static NJS_OBJECT *drawn;
static NJS_POINT3 drawn_origin, drawn_x, drawn_y;
static int drawn_count;

void njControl3D(Uint32 flag)
{
    controls++;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    material = *mat;
}

void njColorBlendingMode(Int target, Int mode)
{
    CHECK_INT(mode, NJD_COLOR_BLENDING_ONE);
    blends++;
}

static void see(NJS_POINT3 *origin, NJS_POINT3 *x, NJS_POINT3 *y)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F}, ex = {1.0F, 0.0F, 0.0F},
               ey = {0.0F, 1.0F, 0.0F};

    njCalcPoint(NULL, &zero, origin);
    njCalcVector(NULL, &ex, x);
    njCalcVector(NULL, &ey, y);
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    NJS_POINT3 x, y;

    CHECK_INT(attr, NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    sprites[sprite_count].sprite = sp;
    sprites[sprite_count].n = n;
    sprites[sprite_count].sx = sp->sx;
    sprites[sprite_count].material = material;
    see(&sprites[sprite_count++].at, &x, &y);
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    drawn = object;
    drawn_count++;
    see(&drawn_origin, &drawn_x, &drawn_y);
}

void draw_tree(NJS_OBJECT *object)
{
    drawn = object;
    drawn_count++;
    see(&drawn_origin, &drawn_x, &drawn_y);
}

/* sounds, smoke, shakes and the world */
static int sound, sound_count, smokes, shakes, registered, inits;
static NJS_POINT3 *smoke_pos[2];
static NJS_VECTOR smoke_speed;
static Bool in_event, left;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    sound = se;
    sound_count++;
    CHECK_FLOAT(x, 1.0F);
    CHECK_FLOAT(y, 2.0F);
    CHECK_FLOAT(z, 3.0F);
    return 0;
}

void e102_smoke_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 0.2F);
    smoke_pos[smokes++ % 2] = pos;
    smoke_speed = *speed;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 4);
    CHECK_INT(freq, 15);
    CHECK_INT(time, 0);
    shakes++;
}

Bool event_in_control(void)
{
    return in_event;
}

Bool placement_try_leave(struct task *of)
{
    return left;
}

void collision_register(struct task_work *work)
{
    registered++;
}

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, &shot_shape);
    CHECK_INT(count, 1);
    inits++;
    CHECK_INT(kind, COLLISION_ATTACK);
}

static struct task *stopped[4];
static int stops;

void placement_stop(struct task *of)
{
    stopped[stops++] = of;
}

static Bool uncounted[4];
static struct task targets[4], lockons[4], parent;
static struct task_work target_works[4], lockon_works[4];
static struct lockon_extra extras[4];

Bool e102_target_counts(struct task *target)
{
    return !uncounted[target - targets];
}

static void idle(struct task *of)
{
}

/* lock-on i, at x, y, z from him */
static void add(int i, Float x, Float y, Float z)
{
    target_works[i].pos.x = lockon_works[i].pos.x = x;
    target_works[i].pos.y = lockon_works[i].pos.y = y;
    target_works[i].pos.z = lockon_works[i].pos.z = z;
    targets[i].work = &target_works[i];
    targets[i].step = idle;
    targets[i].parent = &parent;
    lockons[i].work = &lockon_works[i];
    lockons[i].extra = (void *)&extras[i];
    extras[i].target = &targets[i];
    extras[i].player = &player;
    extras[i].e102 = &own;
}

static void list(int count)
{
    int i;

    for (i = 0; i < count; i++) {
        own.lockons[i] = &lockons[i];
    }
    own.lockon_count = count;
}

static void setup(void)
{
    njInitMatrix(stack, 4, 0);
    room = ROOM;
    player_task.work = &player;
    player_work[0] = &player;
    e102_in_play = TRUE;
    e102_current = &own;
}

static void shoot(int count)
{
    list(count);
    own.shot_count = 9;
    e102_shoot(&player_task, &record, &own);
    CHECK_INT(own.lockon_count, 0);
    CHECK_INT(own.shot_count, 0);
}

TEST(the_nearest_lockon_still_to_be_shot_is_found)
{
    setup();
    CHECK_PTR(nearest_lockon(&player, &own, FALSE), NULL);
    CHECK_INT(own.unshot, 0);
    add(0, 30.0F, 0.0F, 0.0F);
    add(1, 0.0F, 10.0F, 0.0F);
    add(2, 0.0F, 0.0F, -20.0F);
    list(3);
    CHECK_PTR(nearest_lockon(&player, &own, FALSE), &lockons[1]);
    CHECK_INT(own.unshot, 3);
    CHECK_PTR(nearest_lockon(&player, &own, TRUE), NULL);
    CHECK_INT(own.unshot, 0);
    extras[0].marked = extras[2].marked = TRUE;
    CHECK_PTR(nearest_lockon(&player, &own, TRUE), &lockons[2]);
    CHECK_INT(own.unshot, 2);
    extras[1].shot = &tasks[0];
    CHECK_PTR(nearest_lockon(&player, &own, FALSE), &lockons[2]);
    extras[2].target = NULL;
    CHECK_PTR(nearest_lockon(&player, &own, FALSE), &lockons[0]);
    targets[0].work = NULL;
    CHECK_PTR(nearest_lockon(&player, &own, FALSE), NULL);
}

static int way(Float x, Float y, Float z)
{
    static struct task_work target;

    target.pos.x = x;
    target.pos.y = y;
    target.pos.z = z;
    return shot_choose_way(&player, &target);
}

TEST(his_action_goes_by_where_the_target_lies)
{
    CHECK_INT(way(10.0F, 0.0F, 0.0F), SHOT_AHEAD);
    CHECK_INT(way(10.0F, 0.0F, 9.9F), SHOT_AHEAD);
    CHECK_INT(way(9.9F, 0.0F, 10.0F), SHOT_PLUS_Z);
    CHECK_INT(way(-9.9F, 0.0F, 10.0F), SHOT_PLUS_Z);
    CHECK_INT(way(-10.0F, 0.0F, 9.9F), SHOT_BEHIND);
    CHECK_INT(way(-10.0F, 0.0F, -9.9F), SHOT_BEHIND);
    CHECK_INT(way(-9.9F, 0.0F, -10.0F), SHOT_MINUS_Z);
    CHECK_INT(way(9.9F, 0.0F, -10.0F), SHOT_MINUS_Z);
    CHECK_INT(way(10.0F, 0.0F, -9.9F), SHOT_AHEAD);
    player.ang.y = 0x4000;
    CHECK_INT(way(0.0F, 0.0F, 10.0F), SHOT_AHEAD);
    CHECK_INT(way(10.0F, 0.0F, 0.0F), SHOT_MINUS_Z);
}

TEST(a_steep_target_is_high_or_low_and_the_two_swap_behind)
{
    CHECK_INT(way(10.0F, 9.9F, 0.0F), SHOT_AHEAD);
    CHECK_INT(way(10.0F, 10.1F, 0.0F), SHOT_HIGH);
    CHECK_INT(way(10.0F, -9.9F, 0.0F), SHOT_AHEAD);
    CHECK_INT(way(10.0F, -10.1F, 0.0F), SHOT_LOW);
    CHECK_INT(way(-10.0F, 9.9F, 0.0F), SHOT_BEHIND);
    CHECK_INT(way(-10.0F, 10.1F, 0.0F), SHOT_LOW);
    CHECK_INT(way(-10.0F, -10.1F, 0.0F), SHOT_HIGH);
    /* his back half starts a quarter turn off */
    CHECK_INT(way(1.0F, 20.0F, 10.0F), SHOT_HIGH);
    CHECK_INT(way(-1.0F, 20.0F, 10.0F), SHOT_LOW);
    CHECK_INT(way(1.0F, 20.0F, -10.0F), SHOT_HIGH);
    CHECK_INT(way(-1.0F, 20.0F, -10.0F), SHOT_LOW);
}

TEST(skating_he_always_fires_low)
{
    player.mode = E102_SKATE;
    CHECK_INT(way(10.0F, 20.0F, 0.0F), SHOT_LOW);
    player.mode = E102_WATER_SKATE;
    CHECK_INT(way(-10.0F, 0.0F, 0.0F), SHOT_LOW);
    player.mode = E102_SKATE_JUMP;
    CHECK_INT(way(-10.0F, 0.0F, 0.0F), SHOT_BEHIND);
}

TEST(till_the_aim_is_ready_he_only_faces_the_nearest)
{
    setup();
    own.kick = 3.0F;
    own.aim_mode = E102_AIM_READY;
    own.shot_way = SHOT_LOW;
    shoot(0);
    CHECK_INT(own.shot_phase, E102_SHOT_TURN);
    CHECK_FLOAT(own.kick, 0.0F);
    CHECK_INT(own.shot_way, SHOT_AHEAD);
    CHECK_PTR(own.shot_action, &e102_shot_ahead_action);
    own.aim_mode = E102_AIM_LOCKING;
    add(0, -10.0F, 0.0F, 0.0F);
    shoot(1);
    CHECK_INT(own.shot_phase, E102_SHOT_TURN);
    CHECK_INT(own.shot_way, SHOT_BEHIND);
    CHECK_PTR(own.shot_action, &e102_shot_behind_action);
    CHECK_INT(made, 0);
}

static void volley(int count)
{
    setup();
    own.aim_mode = E102_AIM_READY;
    own.shot_pos.x = 4.0F;
    own.shot_dir.y = 0.5F;
    shoot(count);
}

TEST(a_ready_aim_marks_each_lockon_and_fires_at_the_nearest)
{
    add(0, 30.0F, 0.0F, 0.0F);
    add(1, 0.0F, 0.0F, 10.0F);
    add(2, 5.0F, 0.0F, 0.0F);
    uncounted[2] = TRUE;
    add(3, 1.0F, 0.0F, 0.0F);
    extras[3].shot = &player_task;
    PLAYER_VARS(&player)->player = 3;
    volley(4);
    CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    CHECK_FLOAT(own.shot_frame, 15.0F);
    CHECK(tasks[0].step == e102_bonus_step);
    CHECK_INT(made_level[0], 2);
    CHECK_INT(BONUS(&tasks[0])->volley[VOLLEY_SHOTS], 2);
    CHECK_PTR(extras[0].bonus, &tasks[0]);
    CHECK_PTR(extras[1].bonus, &tasks[0]);
    CHECK_PTR(extras[2].bonus, NULL);
    CHECK_INT(extras[0].marked, TRUE);
    CHECK_INT(extras[2].marked, TRUE);
    CHECK_INT(extras[3].marked, FALSE);
    CHECK(tasks[1].step == shot_step);
    CHECK_INT(made_flags[1], TASK_MOTION | TASK_WORK);
    CHECK_INT(made_level[1], 6);
    CHECK_INT(PLAYER_VARS(tasks[1].work)->player, 3);
    CHECK_FLOAT(tasks[1].work->pos.x, 4.0F);
    CHECK_FLOAT(tasks[1].motion->speed.y, 0.5F);
    CHECK_PTR(SHOT(&tasks[1])->lockon, &lockons[2]);
    CHECK_PTR(extras[2].shot, &tasks[1]);
    CHECK_INT(own.shot_way, SHOT_AHEAD);
    /* the flash and the blast */
    CHECK_INT(made, 4);
}

TEST(a_whole_volley_fires_each_in_turn_and_starts_over)
{
    int i;

    add(0, 30.0F, 0.0F, 0.0F);
    add(1, 0.0F, 0.0F, 10.0F);
    volley(2);
    CHECK_PTR(extras[1].shot, &tasks[1]);
    CHECK_PTR(extras[0].shot, NULL);
    CHECK_INT(own.shot_way, SHOT_PLUS_Z);
    /* the kick is cut at 24, and he aims again from 10 */
    for (i = 16; i < 24; i++) {
        shoot(2);
        CHECK_FLOAT(own.shot_frame, i);
        CHECK_NEAR(own.kick, 1.0F - ((i - 15) / 15.0F), 0.0001F);
        CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    }
    shoot(2);
    CHECK_FLOAT(own.shot_frame, 10.0F);
    CHECK_INT(own.shot_phase, E102_SHOT_NEXT);
    made = 0;
    for (i = 11; i < 15; i++) {
        shoot(2);
        CHECK_FLOAT(own.shot_frame, i);
        CHECK_FLOAT(own.kick, 0.0F);
        CHECK_INT(own.shot_way, SHOT_AHEAD);
        CHECK_INT(own.shot_phase, E102_SHOT_AIM);
        CHECK_INT(made, 0);
    }
    shoot(2);
    CHECK_PTR(extras[0].shot, &tasks[0]);
    CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    /* with none left, the kick runs on to 30 */
    for (i = 16; i < 30; i++) {
        shoot(2);
        CHECK_FLOAT(own.shot_frame, i);
        CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    }
    shoot(2);
    CHECK_FLOAT(own.shot_frame, 0.0F);
    CHECK_INT(own.shot_phase, E102_SHOT_NEXT);
    shoot(2);
    CHECK_INT(own.shot_phase, E102_SHOT_START);
}

TEST(a_volley_with_no_bonus_waits_to_mark)
{
    add(0, 30.0F, 0.0F, 0.0F);
    setup();
    room = 0;
    own.aim_mode = E102_AIM_READY;
    shoot(1);
    CHECK_INT(own.shot_phase, E102_SHOT_MARK);
    CHECK_FLOAT(own.shot_frame, 14.0F);
    CHECK_INT(extras[0].marked, FALSE);
    /* only the bonus: the shot isn't made, but he kicks */
    room = 1;
    shoot(1);
    CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    CHECK_PTR(extras[0].shot, NULL);
    CHECK_INT(smokes, 0);
}

TEST(a_target_that_ends_as_he_aims_gets_no_shot)
{
    add(0, 30.0F, 0.0F, 0.0F);
    setup();
    own.shot_phase = E102_SHOT_AIM;
    own.shot_frame = 14.0F;
    extras[0].marked = TRUE;
    targets[0].step = NULL;
    shoot(1);
    CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    CHECK_INT(made, 0);
    own.shot_phase = E102_SHOT_AIM;
    own.shot_frame = 14.0F;
    targets[0].work = NULL;
    shoot(1);
    CHECK_INT(own.shot_phase, E102_SHOT_KICK);
    CHECK_INT(made, 0);
}

TEST(lockons_with_nothing_to_shoot_are_not_marked)
{
    add(0, 30.0F, 0.0F, 0.0F);
    add(1, 10.0F, 0.0F, 0.0F);
    add(2, 10.0F, 0.0F, 0.0F);
    extras[1].target = NULL;
    targets[2].work = NULL;
    volley(3);
    CHECK_INT(extras[0].marked, TRUE);
    CHECK_INT(extras[1].marked, FALSE);
    CHECK_INT(extras[2].marked, FALSE);
    CHECK_INT(BONUS(&tasks[0])->volley[VOLLEY_SHOTS], 1);
}

TEST(the_us_release_stops_the_marked_targets_placements)
{
    static struct placement placement;

    add(0, 30.0F, 0.0F, 0.0F);
    add(1, 10.0F, 0.0F, 0.0F);
    add(2, 10.0F, 0.0F, 0.0F);
    targets[0].placement = &placement;
    targets[1].parent = &targets[0];
    volley(3);
#ifdef SA_US
    CHECK_INT(stops, 2);
    CHECK_PTR(stopped[0], &targets[0]);
    CHECK_PTR(stopped[1], &targets[0]);
#else
    CHECK_INT(stops, 0);
#endif
}

TEST(firing_makes_a_flash_a_blast_smoke_and_a_shake)
{
    setup();
    player.id = PLAYER_ID;
    player.ang.y = 0x4000;
    PLAYER_VARS(&player)->player = 2;
    own.shot_pos.z = 6.0F;
    record.upgrades = PLAYER_E102_LASER;
    e102_fire_effects(&player_task, &record, &own);
    CHECK_INT(made, 2);
    CHECK_INT(made_level[0], 3);
    CHECK(tasks[0].step == shot_flash_step);
    CHECK_FLOAT(tasks[0].work->pos.z, 6.0F);
    CHECK_INT(FLASH(&tasks[0])->player, 2);
    CHECK_INT(FLASH(&tasks[0])->upgrades, PLAYER_E102_LASER);
    CHECK(tasks[1].step == shot_blast_step);
    CHECK_INT(made_level[1], 3);
    CHECK_FLOAT(tasks[1].work->pos.z, 6.0F);
    CHECK_INT(BLAST(&tasks[1])->ang_y, 0x4000);
    CHECK_INT(smokes, 2);
    CHECK_PTR(smoke_pos[0], &own.points[0]);
    CHECK_PTR(smoke_pos[1], &own.points[1]);
    CHECK_NEAR(smoke_speed.x, 0.0F, 0.0001F);
    CHECK_NEAR(smoke_speed.z, 1.0F, 0.0001F);
    CHECK_FLOAT(smoke_speed.y, 0.0F);
    CHECK_INT(shakes, 1);
    /* the smoke mirrors his heading: ahead at 0x4000, but behind at 0 */
    player.ang.y = 0;
    e102_fire_effects(&player_task, &record, &own);
    CHECK_NEAR(smoke_speed.x, -1.0F, 0.0001F);
    in_event = TRUE;
    e102_fire_effects(&player_task, &record, &own);
    CHECK_INT(shakes, 2);
    in_event = FALSE;
    player.id = PLAYER_ID + 1;
    room = 0;
    e102_fire_effects(&player_task, &record, &own);
    CHECK_INT(shakes, 2);
    CHECK_INT(smokes, 8);
}

/* a shot at 1, 2, 3 whose lock-on is x ahead of it */
static struct task *fire(Float x)
{
    struct task *shot;

    setup();
    add(0, 1.0F + x, 2.0F, 3.0F);
    shot = task_create(TASK_MOTION | TASK_WORK, 6, shot_step);
    SHOT(shot)->pos.x = 1.0F;
    SHOT(shot)->pos.y = 2.0F;
    SHOT(shot)->pos.z = 3.0F;
    SHOT(shot)->lockon = &lockons[0];
    extras[0].shot = shot;
    return shot;
}

TEST(a_shots_first_step_aims_it_and_leaves_a_trail)
{
    struct task *shot = fire(50.0F);
    struct trail_work *trail = (struct trail_work *)&works[1];

    extras[0].upgrades = PLAYER_E102_LASER;
    PLAYER_VARS(&player)->player = 4;
    CHECK_PTR(e102_shot_shooter(shot), NULL);
    shot_step(shot);
    CHECK_PTR(e102_shot_shooter(shot), &player);
    CHECK_INT(SHOT(shot)->mode, SHOT_HOMING);
    CHECK_INT(inits, 1);
    CHECK_INT(sound, SE_LASER_SHOT);
    CHECK_FLOAT(shot->motion->speed.x, 5.0F);
    CHECK_FLOAT(SHOT(shot)->pos.x, 1.0F);
    CHECK_FLOAT(SHOT(shot)->pull, 5.0F);
    CHECK_INT(own.shot_count, 0);
    CHECK_INT(registered, 1);
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == shot_trail_step);
    CHECK_FLOAT(trail->pos.y, 2.0F);
    CHECK_INT(trail->first, TRUE);
    CHECK_INT(trail->ang_y, 0x8000);
    CHECK_INT(trail->ang_z, 0);
    CHECK_INT(trail->player, 4);
    CHECK_INT(trail->upgrades, PLAYER_E102_LASER);
    CHECK_INT(sprite_count, 1);
    CHECK_PTR(sprites[0].sprite, &shot_sprite);
    CHECK_INT(sprites[0].n, 1);
    CHECK_FLOAT(sprites[0].at.z, 3.0F);
    CHECK_FLOAT(sprites[0].material.r, 0.5F);
}

TEST(a_shot_starts_by_its_distance)
{
    struct task *shot = fire(4.0F);

    e102_in_play = FALSE;
    extras[0].player = NULL;
    shot_step(shot);
    CHECK_FLOAT(shot->motion->speed.x, 4.0F);
    CHECK_PTR(SHOT(shot)->player, &player);
    CHECK_INT(sound_count, 0);
    /* a far one starts at 5 over its distance, not at 5 */
    made = 0;
    shot = fire(200.0F);
    shot_step(shot);
    CHECK_NEAR(shot->motion->speed.x, 0.025F, 0.0001F);
    CHECK_INT(sound, SE_SHOT);
    CHECK_INT(sprites[1].n, 0);
}

TEST(a_near_shot_heads_straight_and_then_sits_on_its_lockon)
{
    struct task *shot = fire(50.0F);
    int i;

    shot_step(shot);
    shot->motion->speed.x = 0.0F;
    shot->motion->speed.y = 9.0F;
    for (i = 1; i <= 7; i++) {
        made = 1;
        shot_step(shot);
        CHECK_NEAR(SHOT(shot)->pos.x, 1.0F + (5.0F * i), 0.001F);
        CHECK_FLOAT(SHOT(shot)->pos.y, 2.0F);
        CHECK_FLOAT(SHOT(shot)->pull, 5.0F + (0.5F * i));
        CHECK_INT(TRAIL(&tasks[1])->first, FALSE);
    }
    CHECK_INT(own.shot_count, 7);
    CHECK_PTR(own.shots[6], shot);
    /* 15 away */
    made = 1;
    shot_step(shot);
    CHECK_FLOAT(SHOT(shot)->pos.x, 51.0F);
    CHECK_INT(own.shot_count, 8);
}

TEST(a_far_shot_turns_by_its_pull)
{
    struct task *shot = fire(200.0F);

    shot_step(shot);
    shot->motion->speed.x = 0.0F;
    shot->motion->speed.y = 5.0F;
    made = 1;
    shot_step(shot);
    /* a pull of 5 against a speed of 5: half way round */
    CHECK_NEAR(shot->motion->speed.x, 3.5355F, 0.001F);
    CHECK_NEAR(shot->motion->speed.y, 3.5355F, 0.001F);
    CHECK_NEAR(SHOT(shot)->pos.x, 4.5355F, 0.001F);
    CHECK_NEAR(TRAIL(&tasks[1])->ang_z, -0x2000, 2);
}

TEST(a_shot_ends_with_its_lockon_or_after_600_steps)
{
    struct task *shot = fire(50.0F);
    int i;

    SHOT(shot)->lockon = NULL;
    shot_step(shot);
    CHECK_INT(kills, 1);
    CHECK_INT(made, 1);
    SHOT(shot)->lockon = &lockons[0];
    SHOT(shot)->steps = 0;
    for (i = 0; i < 600; i++) {
        made = 1;
        own.shot_count = 0;
        sprite_count = 0;
        shot_step(shot);
    }
    CHECK_INT(kills, 1);
    shot_step(shot);
    CHECK_INT(kills, 2);
    SHOT(shot)->steps = 5;
    SHOT(shot)->lockon = NULL;
    shot_step(shot);
    CHECK_INT(kills, 3);
}

TEST(a_shot_let_go_flies_straight_till_out_of_range)
{
    struct task *shot = fire(50.0F);
    NJS_VECTOR speed = {0.0F, 0.0F, 7.0F};

    shot_step(shot);
    e102_release_shot(shot, NULL);
    CHECK_INT(SHOT(shot)->mode, SHOT_FREE);
    CHECK_PTR(SHOT(shot)->lockon, NULL);
    shot_step(shot);
    CHECK_FLOAT(SHOT(shot)->pos.x, 6.0F);
    e102_release_shot(shot, &speed);
    shot_step(shot);
    CHECK_FLOAT(SHOT(shot)->pos.x, 6.0F);
    CHECK_FLOAT(SHOT(shot)->pos.z, 10.0F);
    CHECK_INT(own.shot_count, 0);
    left = TRUE;
    shot_step(shot);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(SHOT(shot)->pos.z, 10.0F);
}

TEST(a_shot_with_no_room_for_a_trail_flies_on)
{
    struct task *shot = fire(50.0F);

    room = 1;
    shot_step(shot);
    shot_step(shot);
    CHECK_FLOAT(SHOT(shot)->pos.x, 6.0F);
    CHECK_INT(registered, 2);
    frame_step = 1;
    shot_step(shot);
    CHECK_INT(sprite_count, 2);
}

TEST(a_shots_end_frees_its_lockon_and_may_leave_a_sphere)
{
    struct task *shot = fire(50.0F);

    shot_destroy(shot);
    CHECK_PTR(extras[0].shot, NULL);
    CHECK_INT(made, 1);
    SHOT(shot)->lockon = NULL;
    SHOT(shot)->flags = ~SHOT_PIERCED;
    shot_destroy(shot);
    CHECK_INT(made, 1);
    SHOT(shot)->flags = SHOT_PIERCED;
    shot_destroy(shot);
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == e102_sphere_step);
    CHECK_FLOAT(tasks[1].work->pos.y, 2.0F);
    room = 2;
    shot_destroy(shot);
    CHECK_INT(made, 2);
}

TEST(a_trail_fades_over_ten_steps)
{
    struct trail_work *trail;
    int i;

    setup();
    task_create(TASK_WORK, 2, shot_trail_step);
    trail = TRAIL(&tasks[0]);
    trail->pos.x = 3.0F;
    trail->ang_z = 0x4000;
    trail->first = TRUE;
    shot_trail_step(&tasks[0]);
    CHECK(tasks[0].draw == shot_trail_draw);
    CHECK_PTR(drawn, &e102_trail_first);
    CHECK_FLOAT(drawn_origin.x, 3.0F);
    CHECK_NEAR(drawn_x.y, 2.5F, 0.001F);
    CHECK_NEAR(drawn_y.x, -1.0F, 0.001F);
    CHECK_FLOAT(material.a, 1.0F);
    CHECK_NEAR(material.r, 0.9F, 0.0001F);
    CHECK_NEAR(material.g, 0.9F, 0.0001F);
    CHECK_FLOAT(material.b, 0.0F);
    trail->first = FALSE;
    trail->upgrades = PLAYER_E102_LASER;
    trail->ang_z = 0;
    trail->ang_y = 0x4000;
    shot_trail_step(&tasks[0]);
    CHECK_PTR(drawn, &e102_trail);
    CHECK_NEAR(drawn_x.z, -2.5F, 0.001F);
    CHECK_NEAR(drawn_y.y, 1.25F, 0.001F);
    CHECK_NEAR(material.r, 0.8F, 0.0001F);
    CHECK_FLOAT(material.b, 1.0F);
    for (i = 2; !destroys && i < 20; i++) {
        shot_trail_step(&tasks[0]);
    }
    CHECK_NEAR(i, 10, 1);
    CHECK_INT(drawn_count, i - 1);
    CHECK_INT(stub_calls("draw_control_save"), drawn_count);
    CHECK_INT(stub_calls("draw_control_restore"), drawn_count);
    frame_step = 1;
    shot_trail_draw(&tasks[0]);
    CHECK_INT(drawn_count, i - 1);
}

TEST(a_flash_shrinks_in_four_steps)
{
    int i;

    setup();
    task_create(TASK_WORK, 3, shot_flash_step);
    FLASH(&tasks[0])->pos.y = 8.0F;
    FLASH(&tasks[0])->upgrades = PLAYER_E102_LASER;
    for (i = 0; i < 3; i++) {
        shot_flash_step(&tasks[0]);
        CHECK_INT(sprite_count, i + 1);
        CHECK_FLOAT(sprites[i].sx, 1.5F - (0.5F * i));
        CHECK_FLOAT(shot_flash_sprite.sy, 1.5F - (0.5F * i));
        CHECK_INT(sprites[i].n, 1);
        CHECK_FLOAT(sprites[i].at.y, 8.0F);
    }
    CHECK_FLOAT(sprites[0].material.a, 1.0F);
    CHECK_FLOAT(sprites[0].material.b, -1.0F);
    CHECK_INT(destroys, 0);
    shot_flash_step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(sprite_count, 3);
    FLASH(&tasks[0])->upgrades = ~PLAYER_E102_LASER;
    frame_step = 1;
    shot_flash_draw(&tasks[0]);
    CHECK_INT(sprite_count, 3);
    frame_later_draws = TRUE;
    shot_flash_draw(&tasks[0]);
    CHECK_INT(sprite_count, 4);
    CHECK_INT(sprites[3].n, 0);
}

TEST(a_blast_grows_dims_and_ends_on_its_16th_step)
{
    int i;

    setup();
    task_create(TASK_WORK, 3, shot_blast_step);
    BLAST(&tasks[0])->pos.x = 2.0F;
    BLAST(&tasks[0])->ang_y = 0x4000;
    for (i = 1; i < 16; i++) {
        shot_blast_step(&tasks[0]);
        CHECK_INT(destroys, 0);
        CHECK_PTR(drawn, &e102_blast);
        CHECK_INT(e102_blast_materials[0].attr_texId, i / 2);
        CHECK_NEAR(material.r, 1.5F - (i / 16.0F), 0.0001F);
        CHECK_NEAR(material.b, 1.5F - (i / 16.0F), 0.0001F);
        CHECK_NEAR(drawn_x.z, -i / 8.0F, 0.001F);
        CHECK_NEAR(drawn_y.y, i / 8.0F, 0.001F);
        CHECK_FLOAT(drawn_origin.x, 2.0F);
    }
    shot_blast_step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(drawn_count, 15);
    CHECK_INT(_stack_size_, 1);
}
