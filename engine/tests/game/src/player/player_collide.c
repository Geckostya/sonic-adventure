/* src/player/player.c's tests of the player against the world: the
 * collisions with the world's ground and walls, swept across start places,
 * speeds, headings and characters over a handful of small worlds. a fake
 * polygon_sweep stands for the world, one plane an object, so these pin
 * what player.c makes of the sweeps it is given; src/collision/polygon.c's
 * own tests pin the sweeps */
#include "check.h"

#include "player/player.c"

#include "player_fakes.h"

static struct task_work camera;

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    Float over = ((p->x - pl->px) * pl->vx) + ((p->y - pl->py) * pl->vy) +
                 ((p->z - pl->pz) * pl->vz);

    cp->x = p->x - (over * pl->vx);
    cp->y = p->y - (over * pl->vy);
    cp->z = p->z - (over * pl->vz);
    return over;
}

/* ---- the world: planes, one an object ------------------------------------ */

#define PLANES 4

static NJS_OBJECT plane_objects[PLANES];
static NJS_VECTOR plane_fronts[PLANES];
static Float plane_levels[PLANES]; /* front . p at the plane */
static int planes;
static int sweeps;
static int collects;

static void add_plane(Float nx, Float ny, Float nz, Float level, Sint32 flags)
{
    NJS_VECTOR front;
    Float length = sqrtf((nx * nx) + (ny * ny) + (nz * nz));

    front.x = nx / length;
    front.y = ny / length;
    front.z = nz / length;
    plane_fronts[planes] = front;
    plane_levels[planes] = level;
    world_objects[planes].flags = flags;
    world_objects[planes].object = &plane_objects[planes];
    world_objects[planes].owner = NULL;
    planes++;
    world_count = (Sint16)planes;
}

int polygon_collect_near(struct polygon_ball *ball)
{
    (void)ball;
    collects++;
    return world_count;
}

/* the ball touches a plane when its end lies within its radius of the
 * plane's front, and its start no further than its radius behind */
Bool polygon_sweep(struct polygon_ball *ball, NJS_OBJECT *object, Uint32 flags)
{
    struct polygon_contact *contact = &polygon_contacts[0];
    const NJS_VECTOR *n;
    NJS_POINT3 end;
    Float before;
    Float after;
    Float along;
    int p = (int)(object - plane_objects);

    (void)flags;
    sweeps++;
    CHECK(p >= 0 && p < planes);
    n = &plane_fronts[p];
    end.x = ball->pos.x + ball->speed.x;
    end.y = ball->pos.y + ball->speed.y;
    end.z = ball->pos.z + ball->speed.z;
    before = DOT(n, &ball->pos) - plane_levels[p];
    after = DOT(n, &end) - plane_levels[p];
    if (after >= ball->radius || before < -ball->radius) {
        return FALSE;
    }
    memset(contact, 0, sizeof *contact);
    contact->height = before;
    contact->height_after = after;
    contact->hit.front = *n;
    contact->hit.normal = *n;
    contact->hit.point.x = end.x - (n->x * after);
    contact->hit.point.y = end.y - (n->y * after);
    contact->hit.point.z = end.z - (n->z * after);
    contact->hit.pos.x = contact->hit.point.x + (n->x * ball->radius);
    contact->hit.pos.y = contact->hit.point.y + (n->y * ball->radius);
    contact->hit.pos.z = contact->hit.point.z + (n->z * ball->radius);
    along = DOT(n, &ball->speed);
    contact->hit.normal_speed.x = n->x * along;
    contact->hit.normal_speed.y = n->y * along;
    contact->hit.normal_speed.z = n->z * along;
    contact->hit.speed.x = ball->speed.x - contact->hit.normal_speed.x;
    contact->hit.speed.y = ball->speed.y - contact->hit.normal_speed.y;
    contact->hit.speed.z = ball->speed.z - contact->hit.normal_speed.z;
    contact->hit.ang_x = (Angle)(asinf(n->z) * ANGLE_PER_RADIAN);
    contact->hit.ang_z = -(Angle)(atan2f(n->x, n->y) * ANGLE_PER_RADIAN);
    ball->count = 1;
    ball->hit_index = 0;
    ball->hit = contact->hit;
    return TRUE;
}

/* ---- the folds ------------------------------------------------------------ */

static Uint32 fold(Uint32 hash, Float value)
{
    long long q = llrintf(value * 10000.0F);
    int i;

    for (i = 0; i < 8; i++) {
        hash ^= (Uint32)(q & 0xff);
        hash *= 16777619U;
        q >>= 8;
    }
    return hash;
}

static Uint32 fold_vector(Uint32 hash, const NJS_VECTOR *v)
{
    return fold(fold(fold(hash, v->x), v->y), v->z);
}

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

/* ---- the worlds and the starts -------------------------------------------- */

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
    {0.0F, 0.0F, 0.0F},  {1.0F, 0.0F, 0.0F},   {0.0F, -2.0F, 0.0F},
    {2.0F, -1.0F, 0.5F}, {6.0F, 0.0F, 0.0F},   {0.0F, 3.0F, 0.0F},
    {0.5F, 0.0F, 5.0F},  {-3.0F, -0.5F, -1.0F}, {16.0F, 0.0F, 0.0F},
};
#define MOVES (int)(sizeof moves / sizeof moves[0])

static const int characters[] = {CHARACTER_SONIC, CHARACTER_KNUCKLES,
                                 CHARACTER_E102, CHARACTER_BIG};
#define CHARACTERS 4

typedef int collide_fn(struct task_work *work, struct task_motion *motion,
                       struct player *record);

static struct player *collide_start(int w, int character, Float height,
                                    int move, Bool grounded, Angle ang)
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
    return record;
}

/* fold fn's step for every start in each world, into out[world] */
static void sweep(collide_fn *fn, Uint32 *out)
{
    int w;

    for (w = 0; w < WORLDS; w++) {
        Uint32 hash = 2166136261U;
        int c;

        for (c = 0; c < CHARACTERS; c++) {
            int h;

            for (h = 0; h < HEIGHTS; h++) {
                int m;

                for (m = 0; m < MOVES; m++) {
                    int g;

                    for (g = 0; g < 4; g++) {
                        struct player *record = collide_start(
                            w, characters[c], heights[h], m, g & 1,
                            (g & 2) ? 0x4000 : 0);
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

    sweep(fn, got);
    for (i = 0; i < WORLDS; i++) {
        if (got[i] != pinned[i]) {
            printf("world %d: 0x%08x, pinned 0x%08x\n", i, (unsigned)got[i],
                   (unsigned)pinned[i]);
        }
        CHECK_INT(got[i], pinned[i]);
    }
}

TEST(zz_dump)
{
    print_sweep("collide", player_collide);
    print_sweep("collide_simple", player_collide_simple);
    print_sweep("collide_climb", player_collide_climb);
    print_sweep("collide_wall", player_collide_wall);
}

TEST(zz_probe)
{
    static const struct { int w; Float h; int m; Bool g; } cases[] = {
        {1, 2.0F, 2, FALSE}, {1, 0.0F, 1, TRUE}, {2, 0.0F, 4, TRUE},
        {0, 0.0F, 1, TRUE}, {3, 0.0F, 1, TRUE}, {6, 2.0F, 2, FALSE},
        {7, 0.3F, 6, FALSE}, {1, 0.0F, 5, TRUE},
    };
    int i;

    for (i = 0; i < 8; i++) {
        struct player *record = collide_start(cases[i].w, CHARACTER_SONIC,
                                              cases[i].h, cases[i].m,
                                              cases[i].g, 0);
        int result = player_collide(&work, &motion, record);

        printf("w%d h%g m%d g%d: result %x flags %x pos %g %g %g speed %g %g %g rspeed %g %g %g gn %g %g %g wall %g %g %g sweeps %d\n",
               cases[i].w, (double)cases[i].h, cases[i].m, cases[i].g, result,
               (unsigned)work.flags, (double)work.pos.x, (double)work.pos.y,
               (double)work.pos.z, (double)motion.speed.x,
               (double)motion.speed.y, (double)motion.speed.z,
               (double)record->speed.x, (double)record->speed.y,
               (double)record->speed.z, (double)record->ground_normal.x,
               (double)record->ground_normal.y, (double)record->ground_normal.z,
               (double)record->wall_normal.x, (double)record->wall_normal.y,
               (double)record->wall_normal.z, sweeps);
        sweeps = 0;
    }
}
