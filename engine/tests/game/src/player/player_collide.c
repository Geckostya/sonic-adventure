/* src/player/player.c's tests of the player against the world: the
 * collisions with the world's ground and walls, swept across start places,
 * speeds, headings and characters over a handful of small worlds. a fake
 * polygon_sweep stands for the world, one plane an object, so these pin
 * what player.c makes of the sweeps it is given; src/collision/polygon.c's
 * own tests pin the sweeps */
#include "check.h"

#include "player/player.c"

#include "player_fakes.h"

#include "player_sweep.h"

#include "plane_world.h"

/* ---- the folds ------------------------------------------------------------
 */

static Uint32 fold_collide(Uint32 hash, const struct player *record, int result)
{
    hash = fold(hash, (Float)result);
    hash = fold(hash, (Float)work.flags);
    hash = fold_vector(hash, &work.pos);
    hash = fold(hash, (Float)(Uint16)work.ang.x);
    hash = fold(hash, (Float)(Uint16)work.ang.y);
    hash = fold(hash, (Float)(Uint16)work.ang.z);
    hash = fold_vector(hash, &motion.speed);
    hash = fold_vector(hash, &record->speed);
    hash = fold_vector(hash, &record->ground_normal);
    hash = fold_vector(hash, &record->wall_normal);
    hash = fold(hash, (Float)record->ground_flags);
    hash = fold(hash, (Float)(record->ground_object != NULL));
    hash = fold_vector(hash, &record->contact->normal);
    return hash;
}

/* ---- the worlds and the starts --------------------------------------------
 */

#define WORLDS 8

static void world_build(int w)
{
    memset(world_objects, 0, sizeof world_objects[0] * PLANES);
    memset(plane_objects, 0, sizeof plane_objects);
    planes = 0;
    world_count = 0;
    switch (w) {
    case 0: /* nothing */
        break;
    case 1: /* a floor */
        add_plane(0.0F, 1.0F, 0.0F, 0.0F, WORLD_SOLID);
        break;
    case 2: /* a floor and a wall ahead along x */
        add_plane(0.0F, 1.0F, 0.0F, 0.0F, WORLD_SOLID);
        add_plane(-1.0F, 0.0F, 0.0F, -5.0F, WORLD_SOLID);
        break;
    case 3: /* a slope rising along x */
        add_plane(-0.4F, 1.0F, 0.0F, 0.0F, WORLD_SOLID);
        break;
    case 4: /* a floor and a ceiling */
        add_plane(0.0F, 1.0F, 0.0F, 0.0F, WORLD_SOLID);
        add_plane(0.0F, -1.0F, 0.0F, -12.0F, WORLD_SOLID);
        break;
    case 5: /* a floor of no slope */
        add_plane(0.0F, 1.0F, 0.0F, 0.0F, WORLD_SOLID | WORLD_NO_SLOPE);
        break;
    case 6: /* water */
        add_plane(0.0F, 1.0F, 0.0F, 0.0F, WORLD_SOLID | WORLD_WATER);
        break;
    case 7: /* a wall alone, across z */
        add_plane(0.0F, 0.0F, -1.0F, -4.0F, WORLD_SOLID);
        break;
    }
}

static const Float heights[] = {0.0F, 0.3F, 2.0F, 9.0F, -0.4F};
#define HEIGHTS (int)(sizeof heights / sizeof heights[0])

static const Float moves[][3] = {
    {0.0F, 0.0F, 0.0F},  {1.0F, 0.0F, 0.0F},    {0.0F, -2.0F, 0.0F},
    {2.0F, -1.0F, 0.5F}, {6.0F, 0.0F, 0.0F},    {0.0F, 3.0F, 0.0F},
    {0.5F, 0.0F, 5.0F},  {-3.0F, -0.5F, -1.0F}, {16.0F, 0.0F, 0.0F},
};
#define MOVES (int)(sizeof moves / sizeof moves[0])

static const int collide_characters[] = {CHARACTER_SONIC, CHARACTER_KNUCKLES,
                                         CHARACTER_E102, CHARACTER_BIG};
#define COLLIDERS 4

typedef int collide_fn(struct task_work *work, struct task_motion *motion,
                       struct player *record);

/* what a pushed player touched: a sphere wider than its own, pushing every
 * group, facing it along -x */
static struct collision_work touched;
static struct collision_shape touched_shapes[1];

static struct player *collide_start(int w, int character, Float height,
                                    int move, Bool grounded, Angle ang,
                                    Bool pushed)
{
    struct player *record;

    reset();
    camera_work = &camera;
    world_gravity.x = 0.0F;
    world_gravity.y = -1.0F;
    world_gravity.z = 0.0F;
    world_build(w);
    record = start(0, character);
    work.pos.x = 1.0F;
    work.pos.y = height;
    work.pos.z = 0.5F;
    work.ang.y = ang;
    work.flags = grounded ? PLAYER_ON_LAND : 0;
    record->last_flags = work.flags;
    record->ground_normal.y = 1.0F;
    motion.speed.x = moves[move][0];
    motion.speed.y = moves[move][1];
    motion.speed.z = moves[move][2];
    record->speed = motion.speed;
    memset(&touched, 0, sizeof touched);
    memset(touched_shapes, 0, sizeof touched_shapes);
    if (pushed) {
        touched_shapes[0].flags = SHAPE_SPHERE;
        touched_shapes[0].push = PUSH_ALL;
        touched_shapes[0].radius = 20.0F;
        touched.shapes = touched_shapes;
        touched.count = 1;
        collision.flags = COLLISION_PUSHED | COLLISION_HIT_SIDE;
        collision.hit = &touched;
        collision.hit_shape = 0;
        shapes[0].radius = 3.0F;
        hit_normal.x = -1.0F;
        hit_normal.y = 0.0F;
        hit_normal.z = 0.2F;
    }
    return record;
}

/* fold fn's step for every start in each world, into out[world] */
static void sweep(collide_fn *fn, Uint32 *out)
{
    int w;

    for (w = 0; w < WORLDS; w++) {
        Uint32 hash = 2166136261U;
        int c;

        for (c = 0; c < COLLIDERS; c++) {
            int h;

            for (h = 0; h < HEIGHTS; h++) {
                int m;

                for (m = 0; m < MOVES; m++) {
                    int g;

                    for (g = 0; g < 32; g++) {
                        struct player *record = collide_start(
                            w, collide_characters[c], heights[h], m, g & 1,
                            (g & 2) ? 0x4000 : 0, (g & 4) != 0);

                        /* rolled up, along a path, or on the pinball
                         * table */
                        switch (g >> 3) {
                        case 1:
                            work.flags |= PLAYER_BALL;
                            break;
                        case 2:
                            on_path(&work, record);
                            record->last_flags |= PLAYER_ON_PATH;
                            break;
                        case 3:
                            stage_act = STAGE_ACT(STAGE_CASINO, 2);
                            work.flags |= PLAYER_BALL;
                            break;
                        }
                        int result = fn(&work, &motion, record);

                        hash = fold_collide(hash, record, result);
                    }
                }
            }
        }
        out[w] = hash;
    }
}

static __attribute__((unused)) void print_sweep(const char *name,
                                                collide_fn *fn)
{
    Uint32 got[WORLDS];
    int i;

    sweep(fn, got);
    printf("%s:", name);
    for (i = 0; i < WORLDS; i++) {
        printf(" 0x%08x,", (unsigned)got[i]);
    }
    printf("\n");
}

static __attribute__((unused)) void check_sweep(collide_fn *fn,
                                                const Uint32 *pinned)
{
    Uint32 got[WORLDS];
    int i;

    Bool same = TRUE;

    sweep(fn, got);
    for (i = 0; i < WORLDS; i++) {
        if (got[i] != pinned[i]) {
            printf("world %d: 0x%08x, pinned 0x%08x\n", i, (unsigned)got[i],
                   (unsigned)pinned[i]);
            same = FALSE;
        }
    }
    if (!same) {
        printf("all:");
        for (i = 0; i < WORLDS; i++) {
            printf(" 0x%08x,", (unsigned)got[i]);
        }
        printf("\n");
    }
    CHECK_INT(same, TRUE);
}

/* ---- by hand ------------------------------------------------------------- */

/* with nothing near, the player moves by its speed, off the ground, and the
 * world is never swept */
TEST(with_nothing_near_the_player_just_moves)
{
    struct player *record =
        collide_start(0, CHARACTER_SONIC, 0.0F, 3, TRUE, 0, FALSE);

    sweeps = 0;
    CHECK_INT(player_collide(&work, &motion, record), 0);
    CHECK_FLOAT(work.pos.x, 3.0F);
    CHECK_FLOAT(work.pos.y, -1.0F);
    CHECK_FLOAT(work.pos.z, 1.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
    CHECK_INT(sweeps, 0);
    CHECK(record->ground_task == NULL);
    CHECK(record->ground_object == NULL);
}

/* water holds up only E-102: anyone else falls through it untested */
TEST(water_is_ground_only_for_e102)
{
    struct player *record =
        collide_start(6, CHARACTER_SONIC, 2.0F, 2, FALSE, 0, FALSE);

    sweeps = 0;
    player_collide(&work, &motion, record);
    CHECK_INT(sweeps, 0);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
    record = collide_start(6, CHARACTER_E102, 2.0F, 2, FALSE, 0, FALSE);
    sweeps = 0;
    player_collide(&work, &motion, record);
    CHECK(sweeps > 0);
    CHECK_INT(work.flags & PLAYER_ON_LAND, PLAYER_ON_LAND);
}

/* each step clears the wall's normal and moves the ground's flags to the
 * last ones */
TEST(each_collision_starts_from_no_wall)
{
    struct player *record =
        collide_start(0, CHARACTER_SONIC, 0.0F, 0, TRUE, 0, FALSE);

    record->wall_normal.x = 5.0F;
    record->ground_flags = WORLD_NO_SLOPE;
    player_collide(&work, &motion, record);
    CHECK(record->wall_normal.x == 0.0F);
    CHECK_INT(record->last_ground_flags, WORLD_NO_SLOPE);
    CHECK_INT(record->ground_flags, 0);
}

/* ---- the sweeps, pinned: one fingerprint a world
 * ----------------------------- */

TEST(the_collide_sweep_keeps_its_fingerprints)
{
    /* the releases part at a floor with a wall */
#ifdef SA_US
    static const Uint32 pinned[WORLDS] = {
        0xa4457805, 0xfbe68e55, 0xa9a30c2d, 0xf0d72d82,
        0x4cfc0bf1, 0xb2eb6539, 0xc81b214d, 0x9a28cf79,
    };
#else
    static const Uint32 pinned[WORLDS] = {
        0xa4457805, 0xfbe68e55, 0xb865de8d, 0xf0d72d82,
        0x4cfc0bf1, 0xb2eb6539, 0xc81b214d, 0x9a28cf79,
    };
#endif

    check_sweep(player_collide, pinned);
}

TEST(the_collide_simple_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[WORLDS] = {
        0xb65328a5, 0x9b32b7c5, 0x8d341ba5, 0x243e67fd,
        0xc090f0f5, 0x9b32b7c5, 0x9b32b7c5, 0x41d004b5,
    };

    check_sweep(player_collide_simple, pinned);
}

TEST(the_collide_climb_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[WORLDS] = {
        0x47662305, 0x47662305, 0x365aea21, 0x47662305,
        0xf5baad95, 0x47662305, 0x47662305, 0xdcb68af5,
    };

    check_sweep(player_collide_climb, pinned);
}

TEST(the_collide_wall_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[WORLDS] = {
        0xb65328a5, 0x74f9cde5, 0x8aaa2505, 0x26a0f88d,
        0x9298584d, 0x74f9cde5, 0x74f9cde5, 0xf649d685,
    };

    check_sweep(player_collide_wall, pinned);
}
