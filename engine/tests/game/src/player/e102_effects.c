/* src/player/e102_effects.c: E-102's booster, sparks and dust */
#include <stdlib.h>

static int randoms[4];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 4];
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/e102_effects.c"
#undef rand

#define UNIT (RAND_MAX + 1)

static NJS_MATRIX stack[8];
static struct task task, sparks[4];
static struct task_work work, spark_works[4];
static struct task_motion motion, spark_motions[4];
static struct player record;
static struct e102 own;
static struct collision_work collision;
static struct collision_shape shape;
static int made, room, destroys, lines, puffs;
static NJS_POINT3 line_at;
static NJS_VECTOR line_x;
static struct dust_params dust[16];

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_MOTION | TASK_WORK);
    CHECK_INT(level, 5);
    if (made >= room) {
        return NULL;
    }
    sparks[made].work = &spark_works[made];
    sparks[made].motion = &spark_motions[made];
    sparks[made].step = step;
    return &sparks[made++];
}

void task_destroy(struct task *of)
{
    destroys++;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};

    CHECK_PTR(p, &e102_spark_line);
    CHECK_INT(n, 1);
    CHECK_INT(attr, NJD_TRANSPARENT);
    njCalcPoint(NULL, &zero, &line_at);
    njCalcVector(NULL, &x, &line_x);
    lines++;
}

void dust_create_glow(struct dust_params *params)
{
    CHECK_PTR(params, &e102_dust);
    dust[puffs++] = *params;
}

static void setup(void)
{
    njInitMatrix(stack, 8, 0);
    memset(&work, 0, sizeof work);
    memset(&motion, 0, sizeof motion);
    memset(&own, 0, sizeof own);
    task.work = &work;
    task.motion = &motion;
    motion.record = &record;
    record.own.e102.record[0] = &own;
    room = 4;
    made = 0;
}

static void bob(Float x, Float z)
{
    setup();
    record.speed.x = x;
    record.speed.z = z;
    e102_bob_booster(&work, &record, &own);
}

TEST(the_booster_bobs_faster_as_he_speeds_up)
{
    bob(0.0F, 0.0F);
    CHECK_INT(own.booster_phase, 0x800);
    CHECK_NEAR(own.booster_lift, njSin(0x800), 0.0001F);
    CHECK_INT(own.booster_ang_z, 0);
    bob(1.0F, 0.0F);
    CHECK_INT(own.booster_phase, 0x800);
    bob(1.0F, 0.5F);
    CHECK_NEAR(own.booster_phase, 0x800 + 1137, 1);
    bob(-1.5F, 0.0F);
    CHECK_NEAR(own.booster_phase, 0x800 + 1137, 1);
    bob(2.0F, 0.0F);
    CHECK_NEAR(own.booster_phase, 0x800 + 2275, 1);
    bob(9.0F, 0.0F);
    CHECK_NEAR(own.booster_phase, 0x800 + 2275, 1);
    e102_bob_booster(&work, &record, &own);
    CHECK_NEAR(own.booster_phase, 2 * (0x800 + 2275), 2);
}

TEST(the_booster_tilts_with_his_speed_up_to_25_degrees)
{
    bob(1.0F, 0.0F);
    CHECK_NEAR(own.booster_ang_z, NJM_DEG_ANG(10), 1);
    bob(-1.0F, 0.0F);
    CHECK_NEAR(own.booster_ang_z, -NJM_DEG_ANG(10), 1);
    bob(3.0F, 0.0F);
    CHECK_INT(own.booster_ang_z, NJM_DEG_ANG(25));
    bob(-3.0F, 0.0F);
    CHECK_INT(own.booster_ang_z, -NJM_DEG_ANG(25));
}

/* the floor each object has, by its place in world_objects */
static Float levels[4];
static Bool found[4];
static NJS_OBJECT objects[4];
static NJS_MODEL models[4];
static struct task owners[4];
static struct task_force forces[4];
static int asked;

Bool polygon_find_floor(struct floor_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    int i = object - objects;

    CHECK_FLOAT(query->pos.y, work.pos.y);
    CHECK_INT(flags, 0x10 << i);
    asked |= 1 << i;
    query->floor.level = levels[i];
    return found[i];
}

static void floor_object(Float level, Bool owned)
{
    int i = world_count++;

    objects[i].model = &models[i];
    models[i].r = 10.0F;
    objects[i].scl[0] = objects[i].scl[1] = objects[i].scl[2] = 1.0F;
    world_objects[i].object = &objects[i];
    world_objects[i].flags = 0x10 << i;
    world_objects[i].owner = owned ? &owners[i] : NULL;
    owners[i].force = (void *)&forces[i];
    levels[i] = level;
    found[i] = TRUE;
}

TEST(the_floor_flags_are_the_nearest_floors)
{
    setup();
    work.pos.y = 50.0F;
    CHECK_INT(e102_floor_flags(&work), 0);
    floor_object(0.0F, FALSE);
    floor_object(45.0F, FALSE);
    floor_object(20.0F, FALSE);
    CHECK_INT(e102_floor_flags(&work), 0x20);
    found[1] = FALSE;
    CHECK_INT(e102_floor_flags(&work), 0x40);
    /* of two at one height, the first */
    levels[2] = 0.0F;
    CHECK_INT(e102_floor_flags(&work), 0x10);
}

TEST(a_tasks_floor_counts_only_within_its_reach)
{
    setup();
    floor_object(0.0F, TRUE);
    objects[0].pos[0] = 6.0F;
    objects[0].pos[1] = 500.0F;
    objects[0].pos[2] = 8.0F;
    CHECK_INT(e102_floor_flags(&work), 0x10);
    objects[0].pos[2] = 8.1F;
    CHECK_INT(e102_floor_flags(&work), 0);
    /* its largest scale stretches it, whichever axis has it */
    objects[0].scl[0] = 2.0F;
    CHECK_INT(e102_floor_flags(&work), 0x10);
    objects[0].scl[0] = 1.0F;
    objects[0].scl[1] = 2.0F;
    CHECK_INT(e102_floor_flags(&work), 0x10);
    objects[0].scl[1] = 1.0F;
    objects[0].scl[2] = 2.0F;
    CHECK_INT(e102_floor_flags(&work), 0x10);
    /* the land has no reach */
    objects[0].scl[2] = 1.0F;
    world_objects[0].owner = NULL;
    CHECK_INT(e102_floor_flags(&work), 0x10);
}

TEST(a_rising_tasks_floor_counts_where_it_will_be)
{
    setup();
    work.pos.y = 10.0F;
    floor_object(5.0F, TRUE);
    floor_object(7.0F, FALSE);
    CHECK_INT(e102_floor_flags(&work), 0x20);
    forces[0].speed.y = 4.0F;
    CHECK_INT(e102_floor_flags(&work), 0x10);
}

static void spark(void)
{
    setup();
    made = 1;
    sparks[0].work = &spark_works[0];
    sparks[0].motion = &spark_motions[0];
    memset(&spark_works[0], 0, sizeof spark_works[0]);
    memset(&spark_motions[0], 0, sizeof spark_motions[0]);
}

TEST(a_spark_flies_back_and_up)
{
    spark();
    randoms[0] = randoms[1] = randoms[2] = randoms[3] = UNIT / 2;
    spark_motions[0].speed.y = 1.0F;
    e102_spark_step(&sparks[0]);
    /* 2 along x, pitched up 45 degrees, then turned round */
    CHECK_NEAR(spark_motions[0].speed.x, -1.4142F, 0.001F);
    CHECK_NEAR(spark_motions[0].speed.y, 2.4142F, 0.001F);
    CHECK_NEAR(spark_motions[0].speed.z, 0.0F, 0.001F);
    CHECK_NEAR(spark_works[0].ang.x, 0x8000, 1);
    CHECK_NEAR(spark_works[0].ang.y, 0x8000, 1);
    CHECK_INT(SPARK(&spark_works[0])->steps, 60);
    CHECK_FLOAT(spark_works[0].pos.x, 0.0F);
    CHECK_INT(lines, 1);
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(e102_spark_colors[0].argb.r, 176);
    CHECK_INT(e102_spark_colors[1].argb.g, 176);
    CHECK_INT(e102_spark_colors[1].argb.b, 64);
}

TEST(a_spark_leaves_by_the_way_it_faces_and_leans)
{
    spark();
    randoms[0] = randoms[1] = randoms[2] = randoms[3] = UNIT / 2;
    spark_works[0].ang.y = 0x4000;
    spark_works[0].ang.z = NJM_DEG_ANG(45);
    e102_spark_step(&sparks[0]);
    CHECK_NEAR(spark_motions[0].speed.x, 0.0F, 0.001F);
    CHECK_NEAR(spark_motions[0].speed.y, 0.0F, 0.001F);
    CHECK_NEAR(spark_motions[0].speed.z, -2.0F, 0.001F);
}

TEST(a_spark_falls_and_spins_for_60_steps)
{
    int i;

    spark();
    spark_works[0].mode = SPARK_FLY;
    SPARK(&spark_works[0])->steps = SPARK_STEPS;
    spark_motions[0].speed.x = 2.0F;
    e102_spark_step(&sparks[0]);
    CHECK_FLOAT(spark_works[0].pos.x, 2.0F);
    CHECK_NEAR(spark_works[0].pos.y, -9.8F / 60.0F, 0.0001F);
    CHECK_INT(spark_works[0].ang.x, 0x2000);
    CHECK_INT(spark_works[0].ang.y, 0x2000);
    CHECK_FLOAT(line_at.x, 2.0F);
    CHECK_NEAR(line_x.x, njCos(0x2000), 0.001F);
    for (i = 0; i < 58; i++) {
        e102_spark_step(&sparks[0]);
    }
    CHECK_INT(destroys, 0);
    CHECK_INT(lines, 59);
    e102_spark_step(&sparks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(lines, 59);
}

TEST(his_skates_throw_a_spark_from_each_foot)
{
    setup();
    work.collision = &collision;
    collision.shapes = &shape;
    shape.center.x = 100.0F;
    shape.center.y = 50.0F;
    record.weld_point3.z = 2.0F;
    record.weld_point2.z = -2.0F;
    motion.speed.x = 3.0F;
    work.ang.y = 0x8000;
    work.ang.x = 0;
    e102_skate_sparks(&work, &motion, &record);
    CHECK_INT(made, 0);
    work.flags = PLAYER_ON_GROUND;
    e102_skate_sparks(&work, &motion, &record);
    CHECK_INT(made, 2);
    CHECK(sparks[0].step == e102_spark_step);
    CHECK_NEAR(spark_works[0].pos.x, 96.0F, 0.001F);
    CHECK_NEAR(spark_works[0].pos.y, 47.0F, 0.001F);
    CHECK_NEAR(spark_works[0].pos.z, 2.0F, 0.001F);
    CHECK_NEAR(spark_works[1].pos.z, -2.0F, 0.001F);
    CHECK_FLOAT(spark_motions[1].speed.x, 3.0F);
    CHECK_INT(spark_works[1].ang.y, 0x8000);
    CHECK_INT(_stack_size_, 1);
}

TEST(his_skates_sparks_turn_with_him_and_need_tasks)
{
    setup();
    work.collision = &collision;
    collision.shapes = &shape;
    work.flags = PLAYER_ON_GROUND;
    room = 1;
    e102_skate_sparks(&work, &motion, &record);
    CHECK_INT(made, 1);
    /* half a turn about y sets -4 to +4 */
    CHECK_NEAR(spark_works[0].pos.x, 4.0F, 0.001F);
    CHECK_NEAR(spark_works[0].pos.y, -3.0F, 0.001F);
}

TEST(hovering_raises_dust_behind_him_only_near_the_ground)
{
    setup();
    work.pos.x = 100.0F;
    work.pos.y = 21.0F;
    e102_hover_dust(&work, 21.0F);
    e102_hover_dust(&work, 30.0F);
    e102_hover_dust(&work, -9.0F);
    CHECK_INT(puffs, 0);
    randoms[0] = 0;
    randoms[1] = UNIT / 4 * 3;
    randoms[2] = 0;
    e102_hover_dust(&work, 20.0F);
    CHECK_INT(puffs, 1);
    CHECK_NEAR(dust[0].scale, 1.0F, 0.001F);
    CHECK_NEAR(dust[0].pos.x, 100.0F - 10.0F + 7.0F, 0.001F);
    CHECK_NEAR(dust[0].pos.y, 21.5F, 0.001F);
    CHECK_NEAR(dust[0].pos.z, 0.0F, 0.001F);
    CHECK_NEAR(dust[0].speed.x, 5.0F * 0.25F, 0.001F);
    CHECK_FLOAT(dust[0].speed.y, 0.0F);
    CHECK_NEAR(dust[0].speed.z, 5.0F * -0.5F, 0.001F);
    /* facing +z, it rises toward -z, a quarter round the ring */
    work.ang.y = 0x4000;
    random_next = 0;
    randoms[0] = UNIT / 4;
    e102_hover_dust(&work, -8.0F);
    CHECK_INT(puffs, 2);
    CHECK_NEAR(dust[1].pos.x, 100.0F, 0.01F);
    CHECK_NEAR(dust[1].pos.z, -10.0F + 7.0F, 0.01F);
    CHECK_NEAR(dust[1].scale, 0.5F - 0.2F, 0.001F);
}

TEST(a_landing_rings_him_with_12_puffs)
{
    int i;

    setup();
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    motion.speed.y = -4.0F;
    randoms[0] = randoms[2] = 0;
    randoms[1] = randoms[3] = UNIT / 4 * 3;
    e102_landing_dust(&work, &motion);
    CHECK_INT(puffs, 12);
    for (i = 0; i < 12; i++) {
        Angle ang = i * 0x10000 / 12;

        CHECK_NEAR(dust[i].pos.x, 1.0F + (7.0F * njCos(ang)), 0.01F);
        CHECK_FLOAT(dust[i].pos.y, 3.5F);
        CHECK_NEAR(dust[i].pos.z, 3.0F + (7.0F * njSin(ang)), 0.01F);
        CHECK_NEAR(dust[i].scale, 0.9F, 0.001F);
        CHECK_NEAR(dust[i].speed.x, -2.0F, 0.001F);
        CHECK_FLOAT(dust[i].speed.y, 0.0F);
        CHECK_NEAR(dust[i].speed.z, 1.0F, 0.001F);
    }
}

TEST(his_stick_lags_7_steps_and_comes_back)
{
    int i;

    setup();
    for (i = 1; i <= 8; i++) {
        pad_sticks[1].ang = i;
        pad_sticks[1].stroke = i * 0.1F;
        e102_record_stick(&own, 1, FALSE);
        CHECK_INT(pad_sticks[1].ang, i);
    }
    CHECK_INT(own.sticks[0].ang, 1);
    CHECK_INT(own.sticks[7].ang, 8);
    pad_sticks[1].ang = 9;
    pad_sticks[1].stroke = 0.9F;
    e102_record_stick(&own, 1, TRUE);
    CHECK_INT(pad_sticks[1].ang, 2);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.2F);
    CHECK_INT(pad_sticks[0].ang, 0);
    e102_restore_stick(&own, 1);
    CHECK_INT(pad_sticks[1].ang, 9);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.9F);
}

TEST(he_aims_from_the_start_till_he_lets_go)
{
    int mode;

    setup();
    for (mode = E102_AIM_INIT; mode <= E102_AIM_CANCELLED; mode++) {
        own.aim_mode = mode;
        CHECK_INT(e102_is_aiming(&task),
                  mode == E102_AIM_START || mode == E102_AIM_LOCKING);
    }
}

TEST(a_player_is_set_skating_by_number)
{
    setup();
    player_work[2] = &work;
    e102_set_skating(2);
    CHECK_INT(work.mode, E102_SKATE_START);
}
