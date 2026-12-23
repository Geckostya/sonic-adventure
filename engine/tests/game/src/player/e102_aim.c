/* src/player/e102_aim.c: E-102's aim, his lock-ons and his beam */
#include <math.h>
#include <stdlib.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "player/e102_aim.c"

static NJS_MATRIX stack[4];
static struct task_work player;
static struct task_motion motion;
static struct player his_record;
static struct e102 own;
static struct task tasks[4], *destroyed;
static struct task_work works[4];
static int made, room, destroys, sounds, stops, blocks;
static Bool no_memory, can_aim;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, step == search_step ? 0 : TASK_WORK);
    CHECK_INT(level, step == search_step ? 6 : step == beam_step ? 2 : 5);
    if (made >= room) {
        return NULL;
    }
    memset(&tasks[made], 0, sizeof tasks[0]);
    memset(&works[made], 0, sizeof works[0]);
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_destroy(struct task *of)
{
    destroyed = of;
    destroys++;
}

void *heap_calloc(int count, int size)
{
    blocks++;
    return no_memory ? NULL : calloc(count, size);
}

Bool e102_can_aim(struct task_work *work)
{
    CHECK_PTR(work, &player);
    return can_aim;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, SE_AIM);
    CHECK_FLOAT(x, player.pos.x);
    sounds++;
    return 0;
}

void sound_stop(int se)
{
    CHECK_INT(se, SE_AIM);
    stops++;
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

void collision_get_shape_center(struct task_work *work,
                                struct collision_shape *shape, NJS_POINT3 *pos)
{
    *pos = work->pos;
}

Float njDistanceP2L(NJS_POINT3 *p, NJS_LINE *l, NJS_POINT3 *cp)
{
    Float x = p->x - l->px, y = p->y - l->py, z = p->z - l->pz;
    Float cx = (y * l->vz) - (z * l->vy), cy = (z * l->vx) - (x * l->vz),
          cz = (x * l->vy) - (y * l->vx);

    CHECK_PTR(cp, NULL);
    return -sqrtf((cx * cx) + (cy * cy) + (cz * cz));
}

/* the targets: items first, then enemies */
#define TARGETS 6
static struct task targets[TARGETS];
static struct task_work target_works[TARGETS];
static struct lockon_target records[TARGETS];
static struct collision_work collisions[TARGETS];
static struct collision_shape shapes[TARGETS];

static void own_destructor(struct task *of)
{
}

static void add(int i, Bool enemy, Float x, Float y, Float z)
{
    target_works[i].pos.x = x;
    target_works[i].pos.y = y;
    target_works[i].pos.z = z;
    target_works[i].collision = &collisions[i];
    collisions[i].owner = &targets[i];
    collisions[i].shapes = &shapes[i];
    targets[i].work = &target_works[i];
    targets[i].motion = (struct task_motion *)&records[i];
    targets[i].destructor = own_destructor;
    if (enemy) {
        collision_enemies[collision_enemy_count++] = &collisions[i];
    } else {
        collision_items[collision_item_count++] = &collisions[i];
    }
}

static void setup(void)
{
    njInitMatrix(stack, 4, 0);
    memset(&own, 0, sizeof own);
    room = 4;
    made = 0;
    can_aim = TRUE;
    e102_in_play = TRUE;
    pad_action_buttons = 0x4;
    pad_records[0].press = pad_records[0].on = 0;
    player_motion[0] = &motion;
    motion.record = &his_record;
    own.aim.x = 1.0F;
    own.beam_reach = BEAM_LENGTH * BEAM_LENGTH;
    collision_item_count = collision_enemy_count = 0;
}

static void step(void)
{
    e102_aim(&player, &his_record, &own);
}

TEST(an_aim_waits_for_the_button_where_he_can_aim)
{
    setup();
    own.cannon_frame = 9.0F;
    own.aim_draws = 3;
    own.beam_length = 7.0F;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_READY);
    CHECK_FLOAT(own.cannon_frame, 0.0F);
    CHECK_INT(own.aim_draws, 0);
    CHECK_FLOAT(own.beam_length, 0.0F);
    step();
    CHECK_INT(own.aim_mode, E102_AIM_READY);
    pad_records[0].press = ~4;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_READY);
    pad_records[0].press = 4;
    can_aim = FALSE;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_READY);
    can_aim = TRUE;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_START);
    CHECK_INT(made, 0);
}

static void start(void)
{
    setup();
    own.aim_mode = E102_AIM_START;
    pad_records[0].on = 4;
    player.pos.x = 5.0F;
    step();
}

TEST(an_aim_starts_a_search_and_its_sound)
{
    struct search_extra *extra;

    start();
    CHECK_INT(own.aim_mode, E102_AIM_LOCKING);
    CHECK_PTR(own.search, &tasks[0]);
    CHECK(tasks[0].step == search_step);
    extra = tasks[0].extra;
    CHECK_PTR(extra->work, &player);
    CHECK_PTR(extra->e102, &own);
    CHECK_INT(own.aim_time, 180);
    CHECK_INT(sounds, 1);
    CHECK_FLOAT(own.cannon_frame, 1.0F);
}

TEST(an_aim_that_cannot_start_tries_again)
{
    setup();
    e102_in_play = FALSE;
    own.aim_mode = E102_AIM_START;
    room = 0;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_START);
    CHECK_INT(blocks, 0);
    CHECK_INT(sounds, 0);
    room = 4;
    no_memory = TRUE;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_START);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed, &tasks[0]);
}

TEST(each_step_of_an_aim_sends_a_beam_from_the_muzzle)
{
    start();
    own.muzzle.x = 1.0F;
    own.muzzle.y = 2.0F;
    own.muzzle.z = 3.0F;
    own.aim.x = 0.0F;
    own.aim.z = 1.0F;
    own.aim.y = 1.0F;
    step();
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == beam_step);
    CHECK_FLOAT(works[1].pos.x, 1.0F);
    CHECK_FLOAT(works[1].pos.y, 2.0F);
    CHECK_FLOAT(works[1].pos.z, 3.0F);
    CHECK_NEAR(works[1].ang.y, -0x4000, 1);
    CHECK_NEAR(works[1].ang.z, 0x2000, 1);
    CHECK_PTR(BEAM(&works[1])->e102, &own);
    CHECK_INT(own.aim_time, 179);
    CHECK_INT(own.aim_mode, E102_AIM_LOCKING);
    room = 0;
    step();
    CHECK_INT(own.aim_time, 178);
}

TEST(letting_go_ends_the_search_and_the_sound)
{
    start();
    own.lockon_number = 5;
    own.unk_0c = 5;
    pad_records[0].on = 0;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_LET_GO);
    CHECK_INT(own.lockon_number, 0);
    CHECK_INT(own.unk_0c, 0);
    CHECK_INT(stops, 0);
    step();
    CHECK_INT(own.aim_mode, E102_AIM_READY);
    CHECK_INT(stops, 1);
    CHECK_PTR(destroyed, &tasks[0]);
    CHECK_PTR(own.search, NULL);
}

TEST(a_new_press_as_an_aim_ends_starts_another)
{
    start();
    own.aim_mode = E102_AIM_LET_GO;
    pad_records[0].press = 4;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_START);
    own.aim_mode = E102_AIM_CANCELLED;
    can_aim = FALSE;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_READY);
}

TEST(an_aim_cancels_after_180_steps_or_where_he_cannot_aim)
{
    int i;

    start();
    room = 0;
    own.lockon_number = 5;
    for (i = 0; i < 179; i++) {
        step();
    }
    CHECK_INT(own.aim_mode, E102_AIM_LOCKING);
    CHECK_INT(own.lockon_number, 5);
    step();
    CHECK_INT(own.aim_mode, E102_AIM_CANCEL);
    CHECK_INT(own.lockon_number, 0);
    start();
    can_aim = FALSE;
    step();
    CHECK_INT(own.aim_mode, E102_AIM_CANCEL);
}

static struct task *let_go[4];
static int let;

void lockon_release_hit(struct task *target)
{
    let_go[let++] = target;
}

TEST(a_cancel_lets_every_lockon_go)
{
    static struct lockon_extra extras[3];
    static struct task lockons[3];
    int i;

    start();
    for (i = 0; i < 3; i++) {
        lockons[i].extra = i == 1 ? NULL : (void *)&extras[i];
        extras[i].target = &targets[i];
        own.lockons[i] = &lockons[i];
    }
    own.lockon_count = 3;
    own.shot_phase = E102_SHOT_KICK;
    own.aim_mode = E102_AIM_CANCEL;
    step();
    CHECK_INT(let, 2);
    CHECK_PTR(let_go[0], &targets[0]);
    CHECK_PTR(let_go[1], &targets[2]);
    CHECK_INT(own.aim_mode, E102_AIM_CANCELLED);
    CHECK_INT(own.shot_phase, E102_SHOT_START);
}

TEST(the_cannon_opens_to_19_and_shuts_to_0)
{
    int i;

    setup();
    own.aim_mode = E102_AIM_READY;
    pad_records[0].on = 4;
    for (i = 0; i < 25; i++) {
        step();
        CHECK_FLOAT(own.cannon_frame, i < 19 ? i + 1 : 19);
    }
    pad_records[0].on = ~4;
    for (i = 0; i < 25; i++) {
        step();
        CHECK_FLOAT(own.cannon_frame, i < 19 ? 18 - i : 0);
    }
}

TEST(a_target_counts_with_a_shape_that_shows_its_number)
{
    setup();
    add(0, TRUE, 0.0F, 0.0F, 0.0F);
    CHECK_INT(e102_target_counts(&targets[0]), TRUE);
    shapes[0].flags = LOCKON_NO_NUMBER;
    CHECK_INT(e102_target_counts(&targets[0]), FALSE);
    target_works[0].collision = NULL;
    CHECK_INT(e102_target_counts(&targets[0]), FALSE);
    targets[0].work = NULL;
    CHECK_INT(e102_target_counts(&targets[0]), FALSE);
}

static Float reach(Float x, Float y, Float z)
{
    setup();
    add(0, TRUE, x, y, z);
    return target_reach(&collisions[0], &own);
}

TEST(a_near_target_must_lie_within_30_degrees_across)
{
    CHECK_NEAR(reach(50.0F, 0.0F, 0.0F), 2500.0F, 0.01F);
    CHECK_NEAR(reach(10.0F, 0.0F, 5.7F), 132.49F, 0.01F);
    CHECK_NEAR(reach(10.0F, 0.0F, -5.7F), 132.49F, 0.01F);
    CHECK_FLOAT(reach(10.0F, 0.0F, 5.9F), 0.0F);
    CHECK_FLOAT(reach(10.0F, 0.0F, -5.9F), 0.0F);
    CHECK_FLOAT(reach(-10.0F, 0.0F, 0.0F), 0.0F);
    /* its height doesn't count */
    CHECK_NEAR(reach(1.0F, 40.0F, 0.0F), 1601.0F, 0.01F);
}

TEST(a_far_target_must_lie_within_12_degrees_and_60_of_the_beam)
{
    CHECK_NEAR(reach(100.0F, 0.0F, 21.0F), 10441.0F, 0.01F);
    CHECK_FLOAT(reach(100.0F, 0.0F, 21.6F), 0.0F);
    CHECK_FLOAT(reach(100.0F, 0.0F, -21.6F), 0.0F);
    CHECK_NEAR(reach(100.0F, 59.0F, 0.0F), 13481.0F, 0.01F);
    CHECK_FLOAT(reach(100.0F, 61.0F, 0.0F), 0.0F);
}

TEST(a_target_must_lie_within_the_beam_and_be_real)
{
    CHECK_NEAR(reach(250.0F, 0.0F, 0.0F), 62500.0F, 0.1F);
    CHECK_FLOAT(reach(251.0F, 0.0F, 0.0F), 0.0F);
    reach(20.0F, 0.0F, 0.0F);
    targets[0].work = NULL;
    CHECK_FLOAT(target_reach(&collisions[0], &own), 0.0F);
    collisions[0].owner = NULL;
    CHECK_FLOAT(target_reach(&collisions[0], &own), 0.0F);
}

TEST(a_target_is_measured_from_the_muzzle)
{
    setup();
    add(0, TRUE, 100.0F, 10.0F, 0.0F);
    own.muzzle.x = 80.0F;
    own.muzzle.y = 10.0F;
    CHECK_NEAR(target_reach(&collisions[0], &own), 400.0F, 0.01F);
}

TEST(the_nearest_free_target_is_found)
{
    Float distance;

    setup();
    CHECK_PTR(target_find(&own, collision_items, 0, &distance), NULL);
    CHECK_FLOAT(distance, 99999999.0F);
    add(0, FALSE, 40.0F, 0.0F, 0.0F);
    add(1, FALSE, 20.0F, 0.0F, 0.0F);
    add(2, FALSE, 30.0F, 0.0F, 0.0F);
    add(3, FALSE, 10.0F, 0.0F, 30.0F);
    CHECK_PTR(target_find(&own, collision_items, 4, &distance), &targets[1]);
    CHECK_NEAR(distance, 400.0F, 0.01F);
    records[1].lockon = &tasks[0];
    CHECK_PTR(target_find(&own, collision_items, 4, &distance), &targets[2]);
    records[1].lockon = NULL;
    records[1].flags = LOCKON_HIT;
    CHECK_PTR(target_find(&own, collision_items, 4, &distance), &targets[2]);
    records[1].flags = ~LOCKON_HIT;
    shapes[1].levels = SHAPE_GUARD;
    CHECK_PTR(target_find(&own, collision_items, 4, &distance), &targets[2]);
    shapes[1].levels = 8;
    CHECK_PTR(target_find(&own, collision_items, 4, &distance), &targets[1]);
    targets[1].motion = NULL;
    CHECK_PTR(target_find(&own, collision_items, 4, &distance), &targets[2]);
}

static struct task *search;

static void begin_search(void)
{
    struct search_extra *extra = calloc(1, sizeof *extra);

    setup();
    search = task_create(0, 6, search_step);
    search->extra = (void *)extra;
    extra->work = &player;
    extra->e102 = &own;
}

static struct lockon_extra *look(void)
{
    made = 1;
    search->step(search);
    return made > 1 ? (struct lockon_extra *)tasks[1].extra : NULL;
}

TEST(a_search_locks_on_to_the_nearer_of_item_and_enemy)
{
    struct lockon_extra *extra;

    begin_search();
    CHECK_PTR(look(), NULL);
    add(0, FALSE, 40.0F, 1.0F, 2.0F);
    add(1, TRUE, 20.0F, 0.0F, 0.0F);
    his_record.upgrades = 0x123;
    targets[1].step = own_destructor;
    extra = look();
    CHECK_PTR(extra->target, &targets[1]);
    CHECK_PTR(extra->player, &player);
    CHECK_PTR(extra->e102, &own);
    CHECK_PTR(extra->shot, NULL);
    CHECK(extra->step == own_destructor);
    CHECK_INT(extra->upgrades, 0x123);
    CHECK_INT(extra->number, 1);
    CHECK(tasks[1].step == lockon_step);
    CHECK_FLOAT(works[1].pos.x, 20.0F);
    CHECK_PTR(own.target, &tasks[1]);
    CHECK_INT(own.aim_draws, 8);
    /* and none more till the cannon has turned to it */
    CHECK_PTR(look(), NULL);
    own.aim_draws = 0;
    records[1].lockon = &tasks[1];
    extra = look();
    CHECK_PTR(extra->target, &targets[0]);
    CHECK_INT(extra->number, 2);
    own.aim_draws = 0;
    records[1].lockon = NULL;
    target_works[1].pos.x = 45.0F;
    CHECK_PTR(look()->target, &targets[0]);
}

TEST(a_search_with_only_an_enemy_takes_it)
{
    begin_search();
    add(0, TRUE, 20.0F, 0.0F, 0.0F);
    CHECK_PTR(look()->target, &targets[0]);
}

TEST(he_holds_32_lockons_at_most)
{
    begin_search();
    add(0, TRUE, 20.0F, 0.0F, 0.0F);
    own.lockon_count = 32;
    CHECK_PTR(look(), NULL);
    own.lockon_count = 31;
    CHECK(look() != NULL);
}

TEST(numbers_stop_at_99_and_pass_over_what_has_none)
{
    begin_search();
    add(0, TRUE, 20.0F, 0.0F, 0.0F);
    own.lockon_number = 97;
    CHECK_INT(look()->number, 98);
    own.aim_draws = 0;
    CHECK_INT(look()->number, 99);
    own.aim_draws = 0;
    CHECK_INT(look()->number, 99);
    own.aim_draws = 0;
    own.lockon_number = 3;
    shapes[0].flags = LOCKON_NO_NUMBER;
    CHECK_INT(look()->number, 3);
    CHECK_INT(own.lockon_number, 3);
}

TEST(a_failed_lockon_changes_nothing)
{
    begin_search();
    add(0, TRUE, 20.0F, 0.0F, 0.0F);
    room = 1;
    CHECK_PTR(look(), NULL);
    CHECK_INT(destroys, 0);
    room = 4;
    no_memory = TRUE;
    CHECK_PTR(look(), NULL);
    CHECK_PTR(destroyed, &tasks[1]);
    CHECK_INT(own.lockon_number, 0);
    CHECK_PTR(own.target, NULL);
}

TEST(a_search_takes_each_targets_destructor_once)
{
    begin_search();
    own.aim_draws = 1;
    add(0, FALSE, 0.0F, 0.0F, 0.0F);
    add(1, TRUE, 0.0F, 0.0F, 0.0F);
    add(2, TRUE, 0.0F, 0.0F, 0.0F);
    add(3, TRUE, 0.0F, 0.0F, 0.0F);
    shapes[2].levels = SHAPE_GUARD;
    targets[3].motion = NULL;
    look();
    look();
    CHECK(targets[0].destructor == target_destroy);
    CHECK(records[0].destructor == own_destructor);
    CHECK(targets[1].destructor == target_destroy);
    CHECK(records[1].destructor == own_destructor);
    CHECK(targets[2].destructor == own_destructor);
    CHECK(targets[3].destructor == own_destructor);
}

static int counts, plain_releases, own_ends;
static struct task *counted;

void e102_bonus_count(struct task *bonus)
{
    counted = bonus;
    counts++;
}

void lockon_release(struct task *target)
{
    CHECK_INT(own_ends, plain_releases);
    plain_releases++;
}

static void end(struct task *of)
{
    own_ends++;
}

TEST(a_hit_targets_end_counts_toward_its_lockons_bonus)
{
    static struct lockon_extra extra;
    static struct task lockon, bonus;

    setup();
    add(0, TRUE, 0.0F, 0.0F, 0.0F);
    records[0].destructor = end;
    lockon.extra = (void *)&extra;
    extra.bonus = &bonus;
    records[0].lockon = &lockon;
    target_destroy(&targets[0]);
    CHECK_INT(counts, 0);
    CHECK_INT(own_ends, 1);
    records[0].flags = LOCKON_HIT;
    target_destroy(&targets[0]);
    CHECK_INT(counts, 1);
    CHECK_PTR(counted, &bonus);
    records[0].lockon = NULL;
    target_destroy(&targets[0]);
    CHECK_INT(counts, 2);
    CHECK_PTR(counted, NULL);
    shapes[0].flags = LOCKON_NO_NUMBER;
    target_destroy(&targets[0]);
    CHECK_INT(counts, 2);
    CHECK_INT(own_ends, 4);
    records[0].destructor = NULL;
    target_destroy(&targets[0]);
    CHECK_INT(own_ends, 4);
    own_ends = plain_releases;
    targets[0].motion = NULL;
    target_destroy(&targets[0]);
    CHECK_INT(plain_releases, 6);
}

static int lines;
static NJS_POINT3 from, to;

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &e102_beam);
    CHECK_INT(n, 1);
    CHECK_INT(attr, NJD_TRANSPARENT);
    njCalcPoint(NULL, &e102_beam_points[0], &from);
    njCalcPoint(NULL, &e102_beam_points[1], &to);
    lines++;
}

TEST(a_beam_reaches_250_and_fades_out)
{
    int i;

    setup();
    memset(e102_beam_points, 0, 2 * sizeof *e102_beam_points);
    for (i = 0; i < 5; i++) {
        beam_brightness[i] = 200 - (i * 20);
    }
    beam_brightness[5] = 0;
    own.aim_time = 100;
    own.beam_reach = 0.0F;
    task_create(TASK_WORK, 2, beam_step);
    works[0].pos.x = 1.0F;
    works[0].pos.y = 2.0F;
    works[0].ang.y = 0x4000;
    BEAM(&works[0])->e102 = &own;
    beam_step(&tasks[0]);
    CHECK_FLOAT(own.beam_length, 250.0F);
    CHECK_FLOAT(own.beam_reach, 62500.0F);
    CHECK_INT(lines, 1);
    CHECK_FLOAT(from.x, 1.0F);
    CHECK_FLOAT(from.y, 2.0F);
    CHECK_NEAR(to.x, 1.0F, 0.01F);
    CHECK_NEAR(to.z, -250.0F, 0.01F);
    CHECK_INT(e102_beam_colors[0].argb.r, 200);
    CHECK_INT(e102_beam_colors[1].argb.b, 0);
    own.aim_time = 15;
    beam_step(&tasks[0]);
    CHECK_NEAR(e102_beam_colors[0].argb.r, 45, 1);
    CHECK_NEAR(e102_beam_colors[1].argb.r, 45, 1);
    CHECK_NEAR(e102_beam_colors[0].argb.b, 135, 1);
    CHECK_NEAR(e102_beam_colors[1].argb.b, 135, 1);
    for (i = 0; i < 3; i++) {
        beam_step(&tasks[0]);
    }
    CHECK_INT(destroys, 0);
    beam_step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(lines, 5);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_beam_pitches_and_draws_short_ones_7_and_a_half_long)
{
    setup();
    beam_brightness[1] = 1;
    task_create(TASK_WORK, 2, beam_step);
    works[0].mode = BEAM_FADE;
    works[0].ang.z = 0x4000;
    BEAM(&works[0])->e102 = &own;
    BEAM(&works[0])->age = 1;
    BEAM(&works[0])->length = 5.0F;
    beam_step(&tasks[0]);
    CHECK_INT(lines, 1);
    CHECK_NEAR(to.y, 7.5F, 0.001F);
    CHECK_FLOAT(own.beam_length, 0.0F);
}
