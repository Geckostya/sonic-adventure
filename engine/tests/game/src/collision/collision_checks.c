/* src/collision/collision.c's checks of records against records: which
 * shapes' flags ignore which kinds, the lists of targets near each player,
 * the reach two records need before their shapes are tested, the test each
 * check picks for each pair of shape kinds, and which lists the step's
 * checks meet against which. a check's pick is told by an oracle: the same
 * scene run through the test the pick should be, its state compared whole */
#include "collision/collision.c"

#include "collision_fakes.h"

/* ---- the player's history and the triangles' normals ------------------------- */

static NJS_POINT3 history;

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    (void)player;
    (void)steps;
    (void)ang;
    *pos = history;
    return TRUE;
}

Bool player_set_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    (void)player;
    (void)steps;
    (void)pos;
    (void)ang;
    return TRUE;
}

void polygon_normal(const char *v0, const char *v1, const char *v2,
                    NJS_VECTOR *normal)
{
    const NJS_POINT3 *p0 = (const NJS_POINT3 *)v0;
    const NJS_POINT3 *p1 = (const NJS_POINT3 *)v1;
    const NJS_POINT3 *p2 = (const NJS_POINT3 *)v2;
    NJS_VECTOR u = {p1->x - p0->x, p1->y - p0->y, p1->z - p0->z};
    NJS_VECTOR w = {p2->x - p0->x, p2->y - p0->y, p2->z - p0->z};

    normal->x = (u.y * w.z) - (u.z * w.y);
    normal->y = (u.z * w.x) - (u.x * w.z);
    normal->z = (u.x * w.y) - (u.y * w.x);
}

/* ---- which kinds a shape ignores ------------------------------------------------ */

static Bool ignores(int kind, Uint32 flags, int other_kind, Uint32 other_flags)
{
    collision_setup();
    record(0, kind, 1);
    record(1, other_kind, 1);
    shape_of(0, 0, flags, 1.0F, 1.0F, 1.0F);
    shape_of(1, 0, other_flags, 1.0F, 1.0F, 1.0F);
    return collision_ignores(&records[0], &records[1]);
}

/* the SHAPE_IGNORE_ flag that names kind */
static Uint32 ignore_of(int kind)
{
    switch (kind) {
    case COLLISION_PLAYER:
    case COLLISION_ATTACK:
        return SHAPE_IGNORE_PLAYERS;
    case COLLISION_ITEM:
    case COLLISION_ENEMY:
        return SHAPE_IGNORE_ENEMIES;
    case COLLISION_OBJECT:
    case COLLISION_OBJECT_MUTUAL:
        return SHAPE_IGNORE_OBJECTS;
    case COLLISION_PICKUP:
    case COLLISION_RING:
        return SHAPE_IGNORE_OTHERS;
    }
    return 0;
}

TEST(a_shape_ignores_the_kinds_its_flags_name_either_way_round)
{
    static const Uint32 every[] = {SHAPE_IGNORE_PLAYERS, SHAPE_IGNORE_ENEMIES,
                                   SHAPE_IGNORE_OBJECTS, SHAPE_IGNORE_OTHERS};
    int kind;
    int other;
    int f;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        for (other = COLLISION_PLAYER; other <= COLLISION_WALL; other++) {
            for (f = 0; f < 4; f++) {
                /* the other's shape names this kind */
                CHECK_INT(ignores(kind, 0, other, every[f]),
                          every[f] == ignore_of(kind));
                /* this shape names the other's kind */
                CHECK_INT(ignores(kind, every[f], other, 0),
                          every[f] == ignore_of(other));
            }
            CHECK_INT(ignores(kind, 0, other, 0), FALSE);
        }
    }
}

TEST(the_ignores_tested_are_the_current_shapes)
{
    collision_setup();
    record(0, COLLISION_PLAYER, 2);
    record(1, COLLISION_ENEMY, 2);
    shape_of(1, 1, SHAPE_IGNORE_PLAYERS, 1.0F, 1.0F, 1.0F);
    records[1].current = 0;
    CHECK_INT(collision_ignores(&records[0], &records[1]), FALSE);
    records[1].current = 1;
    CHECK_INT(collision_ignores(&records[0], &records[1]), TRUE);
    shape_of(0, 1, SHAPE_IGNORE_ENEMIES, 1.0F, 1.0F, 1.0F);
    records[1].current = 0;
    records[0].current = 1;
    CHECK_INT(collision_ignores(&records[0], &records[1]), TRUE);
}

/* ---- the lists near each player ------------------------------------------------- */

static void near_setup(void)
{
    collision_setup();
    near_task_count = near_ring_count = 0;
    near_task_count_player1 = near_ring_count_player1 = 0;
    record(0, COLLISION_PLAYER, 1);
    record(1, COLLISION_PLAYER, 1);
    record(2, COLLISION_ITEM, 1);
    record(3, COLLISION_RING, 1);
    records[2].flags = COLLISION_TARGET;
    records[3].flags = COLLISION_TARGET;
    works[3].id = RING_ID;
    player_work[0] = &works[0];
    player_work[1] = &works[1];
}

static int listed(void)
{
    return near_task_count + near_ring_count + near_task_count_player1 +
           near_ring_count_player1;
}

TEST(player_0_lists_a_near_target_or_ring)
{
    near_setup();
    near_tasks[1].work = &works[5];
    collision_list_near(&records[0], &records[2], 25.0F);
    CHECK_INT(near_task_count, 1);
    CHECK_PTR(near_tasks[0].work, &works[2]);
    CHECK_FLOAT(near_tasks[0].distance, 25.0F);
    CHECK_PTR(near_tasks[1].work, NULL);
    near_rings[1].work = &works[5];
    collision_list_near(&records[0], &records[3], 36.0F);
    CHECK_INT(near_ring_count, 1);
    CHECK_PTR(near_rings[0].work, &works[3]);
    CHECK_FLOAT(near_rings[0].distance, 36.0F);
    CHECK_PTR(near_rings[1].work, NULL);
    CHECK_INT(near_task_count, 1);
    CHECK_INT(near_task_count_player1 + near_ring_count_player1, 0);
}

TEST(player_1_lists_its_own)
{
    near_setup();
    near_tasks_player1[1].work = &works[5];
    near_rings_player1[1].work = &works[5];
    collision_list_near(&records[1], &records[2], 25.0F);
    collision_list_near(&records[1], &records[3], 36.0F);
    CHECK_INT(near_task_count_player1, 1);
    CHECK_PTR(near_tasks_player1[0].work, &works[2]);
    CHECK_FLOAT(near_tasks_player1[0].distance, 25.0F);
    CHECK_PTR(near_tasks_player1[1].work, NULL);
    CHECK_INT(near_ring_count_player1, 1);
    CHECK_PTR(near_rings_player1[0].work, &works[3]);
    CHECK_FLOAT(near_rings_player1[0].distance, 36.0F);
    CHECK_PTR(near_rings_player1[1].work, NULL);
    CHECK_INT(near_task_count + near_ring_count, 0);
}

TEST(only_targets_within_100_of_a_player_are_listed)
{
    near_setup();
    /* not a player */
    collision_list_near(&records[2], &records[3], 1.0F);
    /* not a target */
    records[2].flags = 0;
    collision_list_near(&records[0], &records[2], 1.0F);
    collision_list_near(&records[1], &records[2], 1.0F);
    records[2].flags = COLLISION_TARGET;
    /* 100 away, squared */
    collision_list_near(&records[0], &records[2], 10000.0F);
    collision_list_near(&records[0], &records[3], 10000.0F);
    collision_list_near(&records[1], &records[2], 10000.0F);
    collision_list_near(&records[1], &records[3], 10000.0F);
    CHECK_INT(listed(), 0);
    collision_list_near(&records[0], &records[2], 9999.0F);
    collision_list_near(&records[0], &records[3], 9999.0F);
    collision_list_near(&records[1], &records[2], 9999.0F);
    collision_list_near(&records[1], &records[3], 9999.0F);
    CHECK_INT(near_task_count, 1);
    CHECK_INT(near_ring_count, 1);
    CHECK_INT(near_task_count_player1, 1);
    CHECK_INT(near_ring_count_player1, 1);
}

TEST(a_player_record_not_a_players_lists_nothing)
{
    near_setup();
    player_work[0] = NULL;
    player_work[1] = NULL;
    collision_list_near(&records[0], &records[2], 1.0F);
    collision_list_near(&records[0], &records[3], 1.0F);
    CHECK_INT(listed(), 0);
}

TEST(player_0_as_a_target_lists_in_player_1s_tasks)
{
    near_setup();
    /* player 0's record, a target, met with player 1 */
    records[0].flags = COLLISION_TARGET;
    near_tasks_player1[1].work = &works[5];
    collision_list_near(&records[0], &records[1], 49.0F);
    CHECK_INT(near_task_count_player1, 1);
    CHECK_PTR(near_tasks_player1[0].work, &works[0]);
    CHECK_FLOAT(near_tasks_player1[0].distance, 49.0F);
    CHECK_PTR(near_tasks_player1[1].work, NULL);
    CHECK_INT(near_task_count, 0);
    /* not when it isn't a target, or past 100 */
    near_setup();
    collision_list_near(&records[0], &records[1], 49.0F);
    records[0].flags = COLLISION_TARGET;
    collision_list_near(&records[0], &records[1], 10000.0F);
    CHECK_INT(near_task_count_player1, 0);
    /* nor met the other way round */
    near_setup();
    records[0].flags = COLLISION_TARGET;
    collision_list_near(&records[1], &records[0], 49.0F);
    CHECK_INT(near_task_count_player1, 1);
}

TEST(full_lists_take_no_more)
{
    near_setup();
    near_task_count = NEAR_TASKS - 1;
    near_ring_count = NEAR_RINGS - 1;
    near_task_count_player1 = NEAR_TASKS - 1;
    near_ring_count_player1 = NEAR_RINGS - 1;
    collision_list_near(&records[0], &records[2], 1.0F);
    collision_list_near(&records[0], &records[3], 1.0F);
    collision_list_near(&records[1], &records[2], 1.0F);
    collision_list_near(&records[1], &records[3], 1.0F);
    CHECK_INT(near_task_count, NEAR_TASKS);
    CHECK_INT(near_ring_count, NEAR_RINGS);
    CHECK_INT(near_task_count_player1, NEAR_TASKS);
    CHECK_INT(near_ring_count_player1, NEAR_RINGS);
    CHECK_PTR(near_tasks[NEAR_TASKS - 1].work, &works[2]);
    CHECK_PTR(near_tasks[NEAR_TASKS].work, NULL);
    CHECK_PTR(near_rings[NEAR_RINGS - 1].work, &works[3]);
    CHECK_PTR(near_tasks_player1[NEAR_TASKS - 1].work, &works[2]);
    CHECK_PTR(near_rings_player1[NEAR_RINGS - 1].work, &works[3]);
    collision_list_near(&records[0], &records[2], 1.0F);
    collision_list_near(&records[0], &records[3], 1.0F);
    collision_list_near(&records[1], &records[2], 1.0F);
    collision_list_near(&records[1], &records[3], 1.0F);
    records[0].flags = COLLISION_TARGET;
    collision_list_near(&records[0], &records[1], 1.0F);
    CHECK_INT(near_task_count, NEAR_TASKS);
    CHECK_INT(near_ring_count, NEAR_RINGS);
    CHECK_INT(near_task_count_player1, NEAR_TASKS);
    CHECK_INT(near_ring_count_player1, NEAR_RINGS);
    /* one short, player 1's tasks take player 0 */
    near_task_count_player1 = NEAR_TASKS - 1;
    collision_list_near(&records[0], &records[1], 1.0F);
    CHECK_INT(near_task_count_player1, NEAR_TASKS);
    CHECK_PTR(near_tasks_player1[NEAR_TASKS - 1].work, &works[0]);
}

/* ---- the reach ------------------------------------------------------------------- */

static Bool reach(Float x, Float y, Float z)
{
    place(1, x, y, z);
    return list_near_and_test_reach(&works[0], &records[0], &works[1],
                                    &records[1]);
}

TEST(two_records_reach_when_their_radii_cross_the_distance)
{
    collision_setup();
    record(0, COLLISION_ENEMY, 1);
    record(1, COLLISION_ENEMY, 1);
    records[0].radius = 2.0F;
    records[1].radius = 3.0F;
    place(0, 1.0F, 2.0F, 3.0F);
    /* 5 away exactly is out */
    CHECK_INT(reach(4.0F, 6.0F, 3.0F), FALSE);
    CHECK_INT(reach(1.0F, 2.0F, 7.999F), TRUE);
    CHECK_INT(reach(1.0F, 6.999F, 3.0F), TRUE);
    CHECK_INT(reach(5.999F, 2.0F, 3.0F), TRUE);
    CHECK_INT(reach(-2.0F, 6.0F, 3.0F), FALSE);
    CHECK_INT(reach(1.0F, 2.0F, -2.0F), FALSE);
    CHECK_INT(reach(-1.0F, -1.0F, 5.0F), TRUE);
    CHECK_INT(reach(4.0F, 2.0F, 7.0F), FALSE);
}

TEST(the_reach_lists_the_pair_with_its_squared_distance)
{
    near_setup();
    place(0, 1.0F, 2.0F, 3.0F);
    place(2, 4.0F, 6.0F, 15.0F);
    CHECK_INT(list_near_and_test_reach(&works[0], &records[0], &works[2],
                                       &records[2]),
              FALSE);
    CHECK_INT(near_task_count, 1);
    CHECK_FLOAT(near_tasks[0].distance, 169.0F);
}

/* ---- the test each check picks ---------------------------------------------- */

/* the whole state a check can change */
struct snapshot {
    struct task_work works[RECORDS];
    struct collision_work records[RECORDS];
    struct collision_shape shapes[RECORDS][SHAPES];
    Float result;
};

static struct snapshot before;
static struct snapshot picked;
static struct snapshot expected_snap;

static void snap(struct snapshot *snapshot, Float result)
{
    memcpy(snapshot->works, works, sizeof works);
    memcpy(snapshot->records, records, sizeof records);
    memcpy(snapshot->shapes, shapes, sizeof shapes);
    snapshot->result = result;
}

static Bool same(const struct snapshot *a, const struct snapshot *b)
{
    return memcmp(a->works, b->works, sizeof a->works) == 0 &&
           memcmp(a->records, b->records, sizeof a->records) == 0 &&
           memcmp(a->shapes, b->shapes, sizeof a->shapes) == 0 &&
           memcmp(&a->result, &b->result, sizeof a->result) == 0;
}

typedef Float pair_test(struct collision_work *, struct collision_work *);

/* the void tests and the checks, as pair_tests */
static Float sweep_rectangle(struct collision_work *a, struct collision_work *b)
{
    collide_sweep_rectangle(a, b);
    return 0.0F;
}

static Float sweep_rectangle2(struct collision_work *a,
                              struct collision_work *b)
{
    collide_sweep_rectangle2(a, b);
    return 0.0F;
}

static Float land_rectangle(struct collision_work *a, struct collision_work *b)
{
    collide_land_rectangle(a, b);
    return 0.0F;
}

static Float sweep_wall(struct collision_work *a, struct collision_work *b)
{
    collide_sweep_wall(a, b);
    return 0.0F;
}

static Float bound(struct collision_work *a, struct collision_work *b)
{
    collide_bound(a, b);
    return 0.0F;
}

static Float object_check(struct collision_work *a, struct collision_work *b)
{
    collide_object(a, b);
    return 1000000.0F;
}

static Float wall_check(struct collision_work *a, struct collision_work *b)
{
    collide_wall(a, b);
    return 1000000.0F;
}

static Float enemy_object_check(struct collision_work *a,
                                struct collision_work *b)
{
    collide_enemy_object(a, b);
    return 1000000.0F;
}

/* the scene: record 0 of kind with count shapes of kinds, at the origin;
 * record 1 of other_kind with other_count shapes of other_kinds, a little
 * off; each reaching 10 */
static void scene(int kind, int count, const Uint32 *kinds, int other_kind,
                  int other_count, const Uint32 *other_kinds)
{
    int i;

    collision_setup();
    record(0, kind, count);
    record(1, other_kind, other_count);
    records[0].radius = records[1].radius = 10.0F;
    for (i = 0; i < count; i++) {
        shape_of(0, i, kinds[i], 2.0F, 3.0F, 2.0F)->push = PUSH_ALL;
    }
    for (i = 0; i < other_count; i++) {
        shape_of(1, i, other_kinds[i], 2.5F, 2.0F, 1.5F)->push = PUSH_ALL;
    }
    place(0, 0.0F, 0.0F, 0.0F);
    place(1, 1.0F, 3.0F, 0.6F);
    set_point(&history, -0.5F, 0.25F, -0.25F);
    player_work[0] = &works[0];
}

/* what test should leave: shapes i and j through it, the records swapped
 * or not, and the check's result taken from it or not. a null test leaves
 * the scene as it was, but for current */
static void expect_test(pair_test *test, int i, int j, Bool swapped,
                        Bool taken)
{
    Float result = 1000000.0F;

    records[0].current = i;
    records[1].current = j;
    if (test != NULL) {
        result = swapped ? test(&records[1], &records[0])
                         : test(&records[0], &records[1]);
    }
    snap(&expected_snap, taken ? result : 1000000.0F);
}

/* run check on the scene, with record 0's first shape kind, or with its
 * first shape off and its second kind; then expect test of the same scene */
static Bool picks(pair_test *check, Bool second, int kind, Uint32 shape,
                  int other_kind, Uint32 other_shape, pair_test *test,
                  Bool swapped, Bool taken)
{
    Uint32 kinds[2];
    int count = 1;
    Float result;

    kinds[0] = shape;
    if (second) {
        kinds[0] = SHAPE_SPHERE | SHAPE_OFF;
        kinds[1] = shape;
        count = 2;
    }
    scene(kind, count, kinds, other_kind, 1, &other_shape);
    result = check(&records[0], &records[1]);
    snap(&picked, result);
    scene(kind, count, kinds, other_kind, 1, &other_shape);
    expect_test(test, count - 1, 0, swapped, taken);
    return same(&picked, &expected_snap);
}

#define S SHAPE_SPHERE
#define C SHAPE_CYLINDER
#define C2 SHAPE_CYLINDER2
#define CAP SHAPE_CAPSULE
#define R SHAPE_RECTANGLE
#define R2 SHAPE_RECTANGLE2
#define W SHAPE_WALL
#define B SHAPE_BOUND

/* a pick: the shapes' kinds, the test, swapped, taken */
struct pick {
    Uint32 shape;
    Uint32 other_shape;
    pair_test *test;
    Bool swapped;
    Bool taken;
};

static const struct pick pair_picks[] = {
    {S, S, collide_sphere_sphere, FALSE, FALSE},
    {S, C, collide_sphere_cylinder, FALSE, FALSE},
    {S, C2, NULL, FALSE, FALSE},
    {S, CAP, collide_sphere_capsule, FALSE, FALSE},
    {S, R, collide_sphere_rectangle, FALSE, FALSE},
    {S, R2, NULL, FALSE, FALSE},
    {S, W, NULL, FALSE, FALSE},
    {C, S, collide_sphere_cylinder, TRUE, TRUE},
    {C, C, collide_cylinder_cylinder, FALSE, TRUE},
    {C, C2, NULL, FALSE, FALSE},
    {C, CAP, collide_cylinder_capsule, FALSE, TRUE},
    {C, R, NULL, FALSE, FALSE},
    {CAP, S, collide_sphere_capsule, TRUE, TRUE},
    {CAP, C, collide_cylinder_capsule, TRUE, TRUE},
    {CAP, CAP, collide_capsule_capsule, FALSE, TRUE},
    {CAP, R, NULL, FALSE, FALSE},
    {CAP, R2, NULL, FALSE, FALSE},
    {R, S, collide_sphere_rectangle, TRUE, TRUE},
    {R, C, NULL, FALSE, FALSE},
    {R, R, NULL, FALSE, FALSE},
    {R, CAP, NULL, FALSE, FALSE},
    {C2, S, NULL, FALSE, FALSE},
    {R2, S, NULL, FALSE, FALSE},
};

static const struct pick target_picks[] = {
    {S, S, collide_sphere_sphere, FALSE, TRUE},
    {S, C, collide_cylinder_cylinder, FALSE, TRUE},
    {S, C2, NULL, FALSE, FALSE},
    {S, CAP, collide_sphere_capsule, FALSE, TRUE},
    {S, R, collide_sphere_rectangle, FALSE, FALSE},
    {S, R2, NULL, FALSE, FALSE},
    {C, S, collide_sphere_cylinder, TRUE, TRUE},
    {C, C, collide_cylinder_cylinder, FALSE, TRUE},
    {C, CAP, collide_cylinder_capsule, FALSE, TRUE},
    {C, R, NULL, FALSE, FALSE},
    {CAP, S, collide_sphere_capsule, TRUE, TRUE},
    {CAP, C, collide_cylinder_capsule, TRUE, TRUE},
    {CAP, CAP, collide_capsule_capsule, FALSE, TRUE},
    {CAP, R, NULL, FALSE, FALSE},
    {R, S, NULL, FALSE, FALSE},
    {R, C, NULL, FALSE, FALSE},
    {R, R, NULL, FALSE, FALSE},
    {R, CAP, NULL, FALSE, FALSE},
    {C2, S, NULL, FALSE, FALSE},
};

/* a player's first shape, of any kind, against each kind */
static const struct pick object_first_picks[] = {
    {S, S, collide_sphere_sphere, FALSE, FALSE},
    {C, C, collide_standing_cylinder, FALSE, FALSE},
    {CAP, C2, collide_sphere_cylinder2, FALSE, FALSE},
    {R, CAP, collide_sphere_capsule, FALSE, FALSE},
    {S, R, sweep_rectangle, FALSE, FALSE},
    {C, R2, sweep_rectangle2, FALSE, FALSE},
    {S, W, NULL, FALSE, FALSE},
    {S, B, NULL, FALSE, FALSE},
};

/* its later shapes: as the pair's, but a rectangle meets nothing */
static const struct pick object_later_picks[] = {
    {S, S, collide_sphere_sphere, FALSE, FALSE},
    {S, C, collide_sphere_cylinder, FALSE, FALSE},
    {S, CAP, collide_sphere_capsule, FALSE, FALSE},
    {S, R, collide_sphere_rectangle, FALSE, FALSE},
    {S, C2, NULL, FALSE, FALSE},
    {C, S, collide_sphere_cylinder, TRUE, FALSE},
    {C, C, collide_cylinder_cylinder, FALSE, FALSE},
    {C, CAP, collide_cylinder_capsule, FALSE, FALSE},
    {C, R, NULL, FALSE, FALSE},
    {CAP, S, collide_sphere_capsule, TRUE, FALSE},
    {CAP, C, collide_cylinder_capsule, TRUE, FALSE},
    {CAP, CAP, collide_capsule_capsule, FALSE, FALSE},
    {CAP, R, NULL, FALSE, FALSE},
    {R, S, NULL, FALSE, FALSE},
    {R, C, NULL, FALSE, FALSE},
    {R, R, NULL, FALSE, FALSE},
    {C2, S, NULL, FALSE, FALSE},
};

static const struct pick wall_picks[] = {
    {S, W, sweep_wall, FALSE, FALSE},
    {C, B, bound, FALSE, FALSE},
    {C, S, NULL, FALSE, FALSE},
    {S, C, NULL, FALSE, FALSE},
    {S, R, NULL, FALSE, FALSE},
};

static const struct pick enemy_object_picks[] = {
    {S, S, collide_sphere_sphere, FALSE, FALSE},
    {C, C, collide_standing_cylinder, FALSE, FALSE},
    {CAP, CAP, collide_sphere_capsule, FALSE, FALSE},
    {R, R, land_rectangle, FALSE, FALSE},
    {S, C2, NULL, FALSE, FALSE},
    {S, R2, NULL, FALSE, FALSE},
    {S, W, NULL, FALSE, FALSE},
};

#define PICKS(list) ((int)(sizeof(list) / sizeof((list)[0])))

static void check_picks(pair_test *check, int kind, int other_kind,
                        const struct pick *list, int count, Bool second)
{
    int i;

    for (i = 0; i < count; i++) {
        const struct pick *p = &list[i];
        Bool ok = picks(check, second, kind, p->shape, other_kind,
                        p->other_shape, p->test, p->swapped, p->taken);

        if (!ok) {
            fprintf(stderr, "pick %d: %u against %u\n", i, (unsigned)p->shape,
                    (unsigned)p->other_shape);
        }
        CHECK(ok);
    }
}

TEST(the_scenes_tests_each_leave_their_own_mark)
{
    static pair_test *const tests[] = {
        collide_sphere_sphere,     collide_sphere_cylinder,
        collide_sphere_capsule,    collide_sphere_rectangle,
        collide_cylinder_cylinder, collide_standing_cylinder,
        collide_sphere_cylinder2,  sweep_rectangle,
        sweep_rectangle2,          land_rectangle};
    static const Uint32 kinds[] = {S, C, CAP, R, C, C, C2, R, R2, R};
    static struct snapshot marks[10];
    int i;
    int j;

    /* so that a wrong pick can't pass for the right one: each test on its
     * own shape's kind leaves a mark none of the others leaves on it */
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 10; j++) {
            Uint32 kind = S;

            scene(COLLISION_PLAYER, 1, &kind, COLLISION_OBJECT, 1, &kinds[i]);
            expect_test(tests[j], 0, 0, FALSE, TRUE);
            marks[j] = expected_snap;
        }
        for (j = 0; j < 10; j++) {
            if (j != i && same(&marks[i], &marks[j])) {
                fprintf(stderr, "%d and %d alike\n", i, j);
            }
            CHECK(j == i || !same(&marks[i], &marks[j]));
        }
    }
}

TEST(a_pair_check_picks_by_both_shapes_kinds)
{
    check_picks(collide_pair, COLLISION_ENEMY, COLLISION_OBJECT, pair_picks,
                PICKS(pair_picks), FALSE);
    check_picks(collide_pair, COLLISION_ENEMY, COLLISION_OBJECT, pair_picks,
                PICKS(pair_picks), TRUE);
}

TEST(a_target_check_meets_a_cylinder_as_a_cylinder)
{
    check_picks(collide_target, COLLISION_PLAYER, COLLISION_ITEM, target_picks,
                PICKS(target_picks), FALSE);
    check_picks(collide_target, COLLISION_PLAYER, COLLISION_ITEM, target_picks,
                PICKS(target_picks), TRUE);
}

TEST(a_players_first_shape_lands_and_sweeps_on_an_object)
{
    check_picks(object_check, COLLISION_PLAYER, COLLISION_OBJECT,
                object_first_picks, PICKS(object_first_picks), FALSE);
}

TEST(a_players_later_shapes_meet_an_object_as_a_pair)
{
    check_picks(object_check, COLLISION_PLAYER, COLLISION_OBJECT,
                object_later_picks, PICKS(object_later_picks), TRUE);
}

TEST(a_players_first_shape_against_walls_and_bounds)
{
    check_picks(wall_check, COLLISION_PLAYER, COLLISION_WALL, wall_picks,
                PICKS(wall_picks), FALSE);
}

TEST(an_enemy_lands_on_an_objects_rectangle)
{
    check_picks(enemy_object_check, COLLISION_ENEMY, COLLISION_OBJECT,
                enemy_object_picks, PICKS(enemy_object_picks), FALSE);
    check_picks(enemy_object_check, COLLISION_ENEMY, COLLISION_OBJECT,
                enemy_object_picks, PICKS(enemy_object_picks), TRUE);
}

/* every check passes over a shape that's off or ignores the other */
TEST(a_check_passes_over_shapes_off_or_ignoring)
{
    static pair_test *const checks[] = {collide_pair, collide_target,
                                        object_check, wall_check,
                                        enemy_object_check};
    static const Uint32 their_kinds[] = {S, S, S, B, S};
    static const int other_kinds[] = {COLLISION_OBJECT, COLLISION_ITEM,
                                      COLLISION_OBJECT, COLLISION_WALL,
                                      COLLISION_OBJECT};
    int c;
    int which;
    int second;

    for (c = 0; c < 5; c++) {
        int kind = c == 4 ? COLLISION_ENEMY : COLLISION_PLAYER;

        for (second = 0; second < 2; second++) {
            for (which = 0; which < 3; which++) {
                Uint32 mine = S;
                Uint32 theirs = their_kinds[c];

                if (which == 0) {
                    mine |= SHAPE_OFF;
                } else if (which == 1) {
                    theirs |= SHAPE_OFF;
                } else {
                    theirs |= ignore_of(kind);
                }
                if (c == 3 && second) {
                    continue; /* a wall meets only the first */
                }
                CHECK(picks(checks[c], second, kind, mine, other_kinds[c],
                            theirs, NULL, FALSE, FALSE));
            }
        }
    }
}

TEST(a_check_out_of_reach_tests_no_shape)
{
    static pair_test *const checks[] = {collide_pair, collide_target,
                                        object_check, enemy_object_check};
    Uint32 kind = S;
    Uint32 a_bound = B;
    int c;

    for (c = 0; c < 4; c++) {
        scene(c == 3 ? COLLISION_ENEMY : COLLISION_PLAYER, 1, &kind,
              COLLISION_OBJECT, 1, &kind);
        records[0].radius = records[1].radius = 0.5F;
        snap(&before, 1000000.0F);
        snap(&picked, checks[c](&records[0], &records[1]));
        CHECK(same(&before, &picked));
    }
    /* a wall's check has no reach */
    scene(COLLISION_PLAYER, 1, &kind, COLLISION_WALL, 1, &a_bound);
    records[0].radius = records[1].radius = 0.0F;
    place(1, 10.0F, 0.0F, 0.0F);
    collide_wall(&records[0], &records[1]);
    CHECK(works[0].pos.x > 0.0F);
}

TEST(a_check_without_shapes_does_nothing)
{
    Uint32 kind = S;
    Uint32 a_bound = B;

    scene(COLLISION_PLAYER, 1, &kind, COLLISION_OBJECT, 1, &kind);
    records[0].shapes = NULL;
    collide_object(&records[0], &records[1]);
    collide_enemy_object(&records[0], &records[1]);
    records[0].shapes = shapes[0];
    records[1].shapes = NULL;
    collide_object(&records[0], &records[1]);
    collide_enemy_object(&records[0], &records[1]);
    records[1].shapes = shapes[1];
    CHECK_PTR(records[0].hit, NULL);
    CHECK_FLOAT(works[0].pos.x, 0.0F);
    scene(COLLISION_PLAYER, 1, &kind, COLLISION_WALL, 1, &a_bound);
    place(1, 10.0F, 0.0F, 0.0F);
    records[0].shapes = NULL;
    collide_wall(&records[0], &records[1]);
    records[0].shapes = shapes[0];
    records[1].shapes = NULL;
    collide_wall(&records[0], &records[1]);
    CHECK_FLOAT(works[0].pos.x, 0.0F);
}

/* every shape of one against every shape of the other: the last pair
 * that touched is the one noted */
TEST(each_check_tries_every_pair_of_shapes)
{
    static pair_test *const checks[] = {collide_pair, collide_target,
                                        object_check, enemy_object_check};
    static const Uint32 kinds[] = {S, S, S};
    static const Float mine[][3] = {
        {-40.0F, -40.0F, 50.0F}, {50.0F, -40.0F, -40.0F}};
    static const Float theirs[][3] = {
        {-80.0F, 49.0F, 80.0F}, {-80.0F, 80.0F, 49.0F}};
    int c;
    int k;
    int m;

    for (c = 0; c < 4; c++) {
        for (k = 0; k < 2; k++) {
            scene(c == 3 ? COLLISION_ENEMY : COLLISION_PLAYER, 3, kinds,
                  c == 1 ? COLLISION_ITEM : COLLISION_OBJECT, 3, kinds);
            for (m = 0; m < 3; m++) {
                shapes[0][m].center.x = mine[k][m];
                shapes[1][m].center.x = theirs[k][m];
            }
            records[0].radius = records[1].radius = 100.0F;
            /* a player's first shape meets only an object's */
            if (c == 2 && k == 1) {
                shapes[0][0].center.x = 200.0F;
                shapes[0][1].center.x = 50.0F;
            }
            checks[c](&records[0], &records[1]);
            CHECK_PTR(records[0].hit, &records[1]);
            CHECK_INT(records[0].own_shape, (c == 2 && k == 1) ? 1 : 2 * (1 - k));
            CHECK_INT(records[0].hit_shape, k + 1);
            CHECK_INT(records[0].current, 2);
            CHECK_INT(records[1].current, 2);
        }
    }
}

TEST(a_players_first_shape_meets_every_shape_of_an_object)
{
    static const Uint32 kinds[] = {S, S, S};

    scene(COLLISION_PLAYER, 1, kinds, COLLISION_OBJECT, 3, kinds);
    shapes[1][0].center.x = -40.0F;
    shapes[1][1].center.x = 40.0F;
    shapes[1][2].center.x = 1.0F;
    records[0].radius = records[1].radius = 100.0F;
    collide_object(&records[0], &records[1]);
    CHECK_INT(records[0].hit_shape, 2);
    CHECK_INT(records[0].own_shape, 0);
    /* and a wall's */
    scene(COLLISION_PLAYER, 1, kinds, COLLISION_WALL, 3, kinds);
    shapes[1][2].flags = B;
    shapes[1][2].radius = 0.5F;
    place(1, 10.0F, 0.0F, 0.0F);
    collide_wall(&records[0], &records[1]);
    CHECK(works[0].pos.x > 0.0F);
    CHECK_INT(records[1].current, 2);
}

/* ---- the step's checks ------------------------------------------------------------ */

/* records 0 and 1 of kind and other_kind, sphere against sphere, or a bound
 * for a wall, registered: whether the step's checks changed them */
static Bool met(int kind, int other_kind)
{
    Uint32 mine = kind == COLLISION_WALL ? B : S;
    Uint32 theirs = other_kind == COLLISION_WALL ? B : S;

    scene(kind, 1, &mine, other_kind, 1, &theirs);
    if (kind == COLLISION_WALL || other_kind == COLLISION_WALL) {
        /* a bound of 2 that a shape 3 off leaves */
        place(kind == COLLISION_WALL ? 0 : 1, 3.0F, 0.0F, 0.0F);
    }
    collision_register(&works[0]);
    collision_register(&works[1]);
    snap(&before, 0.0F);
    collision_collide_all();
    snap(&picked, 0.0F);
    return !same(&before, &picked);
}

TEST(each_kind_meets_the_kinds_it_should)
{
    /* by collision.h: a row's kind against each column's */
    static const Bool meets[9][9] = {
        /* player */ {1, 1, 1, 1, 1, 1, 1, 1, 1},
        /* attack */ {1, 0, 1, 1, 1, 1, 1, 1, 0},
        /* item */ {1, 1, 0, 0, 0, 0, 0, 0, 0},
        /* enemy */ {1, 1, 0, 1, 1, 1, 0, 0, 0},
        /* object */ {1, 1, 0, 1, 0, 0, 0, 0, 0},
        /* mutual */ {1, 1, 0, 1, 0, 1, 0, 0, 0},
        /* pickup */ {1, 1, 0, 0, 0, 0, 0, 0, 0},
        /* ring */ {1, 1, 0, 0, 0, 0, 0, 0, 0},
        /* wall */ {1, 0, 0, 0, 0, 0, 0, 0, 0},
    };
    int kind;
    int other;

    for (kind = 0; kind < 9; kind++) {
        for (other = 0; other < 9; other++) {
            Bool was = met(kind, other);

            if (was != meets[kind][other]) {
                fprintf(stderr, "%d against %d\n", kind, other);
            }
            CHECK_INT(was, meets[kind][other]);
        }
    }
}

TEST(three_of_a_kind_meet_each_pair_once)
{
    static const int kinds[] = {COLLISION_PLAYER, COLLISION_ENEMY,
                                COLLISION_OBJECT_MUTUAL};
    int k;
    int i;

    for (k = 0; k < 3; k++) {
        collision_setup();
        for (i = 0; i < 3; i++) {
            record(i, kinds[k], 1);
            records[i].radius = 10.0F;
            shape_of(i, 0, S, 2.0F, 1.0F, 1.0F);
            /* each pair overlaps; none may push */
            place(i, (Float)i, 0.0F, 0.0F);
        }
        player_work[0] = &works[0];
        for (i = 0; i < 3; i++) {
            collision_register(&works[i]);
        }
        collision_collide_all();
        /* 0 met 1 then 2, and 1 met 2 last */
        CHECK_PTR(records[0].hit, &records[2]);
        CHECK_PTR(records[1].hit, &records[2]);
        CHECK_PTR(records[2].hit, &records[1]);
    }
}

TEST(the_step_empties_the_near_lists_then_fills_them)
{
    collision_setup();
    near_task_count = near_ring_count = 3;
    near_task_count_player1 = near_ring_count_player1 = 3;
    near_tasks[0].work = near_rings[0].work = &works[5];
    near_tasks_player1[0].work = near_rings_player1[0].work = &works[5];
    collision_collide_all();
    CHECK_INT(listed(), 0);
    CHECK_PTR(near_tasks[0].work, NULL);
    CHECK_PTR(near_rings[0].work, NULL);
    CHECK_PTR(near_tasks_player1[0].work, NULL);
    CHECK_PTR(near_rings_player1[0].work, NULL);
    /* a player near an item */
    collision_setup();
    record(0, COLLISION_PLAYER, 1);
    record(1, COLLISION_ITEM, 1);
    player_work[0] = &works[0];
    place(1, 3.0F, 4.0F, 0.0F);
    collision_register(&works[0]);
    collision_register(&works[1]);
    records[1].flags |= COLLISION_TARGET;
    collision_collide_all();
    CHECK_INT(near_task_count, 1);
    CHECK_FLOAT(near_tasks[0].distance, 25.0F);
    /* and the lists cleared for the next step */
    CHECK_INT(collision_player_count + collision_item_count, 0);
}

TEST(the_editor_checks_nothing_but_still_clears_the_lists)
{
    collision_setup();
    record(0, COLLISION_ENEMY, 1);
    record(1, COLLISION_ENEMY, 1);
    collision_register(&works[0]);
    collision_register(&works[1]);
    near_task_count = 3;
    edit_mode = 1;
    collision_collide_all();
    CHECK_PTR(records[0].hit, NULL);
    CHECK_INT(near_task_count, 3);
    CHECK_INT(collision_enemy_count, 0);
}

TEST(player_0_as_a_target_meeting_another_lists_nowhere_of_player_1s)
{
    near_setup();
    records[0].flags = COLLISION_TARGET;
    collision_list_near(&records[0], &records[2], 49.0F);
    CHECK_INT(near_task_count_player1, 0);
    CHECK_INT(near_task_count, 1);
    /* nor another player's record meeting player 1 */
    near_setup();
    record(4, COLLISION_PLAYER, 1);
    records[4].flags = COLLISION_TARGET;
    collision_list_near(&records[4], &records[1], 49.0F);
    CHECK_INT(listed(), 0);
}

