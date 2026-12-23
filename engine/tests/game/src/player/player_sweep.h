/* the sweeps of src/player/player.c's tests of the modes' accelerations,
 * shared by player_accel.c and player_edges.c, which include it after
 * player_fakes.h: the folds of a step into a fingerprint, the starts each
 * sweep takes, and the stand-ins for the modes a plain start doesn't reach */
#ifndef PLAYER_SWEEP_H
#define PLAYER_SWEEP_H

static struct task_work camera;

/* Ninja's: the point of the plane nearest p, and how far p lies over it */
Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    Float over = ((p->x - pl->px) * pl->vx) + ((p->y - pl->py) * pl->vy) +
                 ((p->z - pl->pz) * pl->vz);

    cp->x = p->x - (over * pl->vx);
    cp->y = p->y - (over * pl->vy);
    cp->z = p->z - (over * pl->vz);
    return over;
}

/* what every case touches at its side: a medium thing it can push */
static struct task touched_task;
static struct task_work touched_work;
static struct task_motion touched_motion;
static struct collision_work touched_collision;

/* the folds of the quantized values, FNV-1a over their 64 bits */
static Uint32 fold(Uint32 hash, Float value)
{
    long long q = llrintf(value * 100000.0F);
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

static Uint32 fold_step(Uint32 hash, const struct player *record)
{
    hash = fold_vector(hash, &record->accel);
    hash = fold_vector(hash, &record->speed);
    hash = fold_vector(hash, &record->nudge);
    hash = fold_vector(hash, &motion.speed);
    hash = fold_vector(hash, &motion.accel);
    hash = fold(hash, motion.drive);
    hash = fold(hash, motion.slip);
    hash = fold(hash, (Float)(Uint16)motion.aim.x);
    hash = fold(hash, (Float)(Uint16)motion.aim.y);
    hash = fold(hash, (Float)(Uint16)motion.aim.z);
    hash = fold(hash, (Float)(Uint16)work.ang.x);
    hash = fold(hash, (Float)(Uint16)work.ang.y);
    hash = fold(hash, (Float)(Uint16)work.ang.z);
    hash = fold_vector(hash, &work.pos);
    hash = fold(hash, (Float)work.flags);
    hash = fold_vector(hash, &touched_work.pos);
    hash = fold_vector(hash, &touched_motion.speed);
    hash = fold_vector(hash, &touched_motion.accel);
    return hash;
}

/* the speeds ahead each sweep takes, past and on each threshold of the
 * characters: the trot, run, sprint, top and full speeds, and 1.16 */
static const Float speeds[] = {
    -2.0F, -0.5F, 0.0F, 0.184F, 0.3F, 0.46F, 0.8F, 0.925F, 1.16F,
    1.2F,  1.39F, 1.6F, 2.3F,   2.5F, 3.0F,  3.4F, 5.09F,  6.0F,
};
#define SPEEDS (int)(sizeof speeds / sizeof speeds[0])

static const Float levels[] = {
    -0.5F, -0.4F, -0.35F, -0.3F, -0.2F, -0.1F,  0.0F,  0.05F,
    0.1F,  0.3F,  0.5F,   0.6F,  0.7F,  0.705F, 0.71F, 0.8F,
    0.87F, 0.9F,  0.94F,  0.95F, 0.96F, 0.97F,  1.0F,
};
#define LEVELS (int)(sizeof levels / sizeof levels[0])

/* the stick: let go, or at a turn from the heading and a stroke */
static const struct {
    Bool on;
    Angle turn;
    Float stroke;
} sticks[] = {
    {FALSE, 0, 0.0F},      {TRUE, 0, 1.0F},
    {TRUE, 0, 0.6F},       {TRUE, 0, 0.3F},
    {TRUE, 0x0800, 0.95F}, {TRUE, 0x1800, 0.8F},
    {TRUE, 0x3000, 1.0F},  {TRUE, (Angle)0x8000, 0.8F},
};
#define STICKS (int)(sizeof sticks / sizeof sticks[0])

static const Sint32 grounds[] = {0, WORLD_GRIP_LEAST, 0x800000};
#define GROUNDS (int)(sizeof grounds / sizeof grounds[0])

static const int characters[] = {CHARACTER_SONIC, CHARACTER_AMY, CHARACTER_BIG};
#define CHARACTERS 3

typedef void accel_fn(struct task_work *work, struct task_motion *motion,
                      struct player *record);

/* the player as each case starts: on the ground, heading ang, with the
 * speeds the case gives */
static struct player *sweep_start(int character, Float speed, Float level,
                                  int stick, Sint32 ground, Angle ang,
                                  Float side)
{
    struct player *record;

    reset();
    camera.ang.x = 0x0400;
    camera.ang.y = 0x1000;
    camera_work = &camera;
    world_gravity.x = 0.0F;
    world_gravity.y = -1.0F;
    world_gravity.z = 0.0F;
    record = start(0, character);
    work.flags = PLAYER_ON_LAND;
    work.ang.y = ang;
    record->speed.x = speed;
    record->speed.y = side * -0.5F;
    record->speed.z = side;
    record->level = level;
    record->ground_flags = ground;
    record->ground_normal.y = 1.0F;
    record->contact->normal.x = 0.6F * (1.0F - level);
    record->contact->normal.y = level;
    record->contact->normal.z = 0.1F;
    motion.speed.x = speed;
    motion.speed.y = side * -0.5F;
    motion.speed.z = side;
    /* an accel already worked out, which the apply steps take: against the
     * speed, and stopping it from below 0.1 */
    record->accel.x = (speed > 0.0F ? -0.09F : 0.09F) - (speed * 0.01F);
    record->accel.y = -0.08F;
    record->accel.z = (side * 0.2F) - 0.03F;
    motion.accel.x = 0.01F;
    motion.accel.y = 0.02F;
    motion.accel.z = 0.03F;
    memset(&touched_task, 0, sizeof touched_task);
    memset(&touched_work, 0, sizeof touched_work);
    memset(&touched_motion, 0, sizeof touched_motion);
    memset(&touched_collision, 0, sizeof touched_collision);
    touched_task.work = &touched_work;
    touched_task.motion = &touched_motion;
    touched_work.id = CARRY_KIND_MEDIUM;
    touched_work.flags = CARRY_HOLDABLE;
    touched_work.collision = &touched_collision;
    touched_collision.owner = &touched_task;
    collision.flags = COLLISION_HIT | COLLISION_HIT_SIDE;
    collision.hit = &touched_collision;
    record->ground_normal.x = 0.3F * (1.0F - level);
    record->ground_normal.y = level;
    if (sticks[stick].on) {
        Angle to = (Angle)(ang + sticks[stick].turn);

        pad_sticks[0].ang = to;
        pad_sticks[0].stroke = sticks[stick].stroke;
        /* the raw stick, which the turns on a clinging ground read */
        pad_records[0].x1 =
            (Sint16)(100.0F * sticks[stick].stroke * njSin(to + 0x1000));
        pad_records[0].y1 =
            (Sint16)(-100.0F * sticks[stick].stroke * njCos(to + 0x1000));
    }
    return record;
}

/* ---- the modes the sweep's ground doesn't reach
 * ------------------------------ */

/* a straight path along x, sampled up to its length */
static struct path straight_path = {0, 2, 100.0F, NULL, NULL};
static int path_samples;

Bool path_sample(struct path *path, struct path_sample *sample)
{
    /* a character put in a path's mode by a test, with no path */
    if (path != &straight_path) {
        return FALSE;
    }
    path_samples++;
    if (sample->distance < 0.0F || sample->distance > path->length) {
        return FALSE;
    }
    {
        Float distance = sample->distance;

        memset(sample, 0, sizeof *sample);
        sample->distance = distance;
    }
    sample->up.y = 1.0F;
    sample->smooth_up.y = 1.0F;
    sample->ahead.x = 1.0F;
    sample->pos.x = sample->distance;
    sample->pos.z = 3.0F;
    sample->pos_copy = sample->pos;
    return TRUE;
}

static void on_path(struct task_work *w, struct player *record)
{
    w->flags |= PLAYER_ON_PATH;
    PLAYER_VARS(w)->arg.path = &straight_path;
    record->path_distance = 10.0F;
}

static void ground_on_path(struct task_work *w, struct task_motion *m,
                           struct player *record)
{
    on_path(w, record);
    player_accel_ground(w, m, record);
}

static void stick_on_path(struct task_work *w, struct task_motion *m,
                          struct player *record)
{
    on_path(w, record);
    player_turn_to_stick(w, m, record);
}

static void path_accel(struct task_work *w, struct task_motion *m,
                       struct player *record)
{
    on_path(w, record);
    player_accel_path(w, m, record);
}

static void path_apply(struct task_work *w, struct task_motion *m,
                       struct player *record)
{
    on_path(w, record);
    record->accel.x = (record->speed.x * 0.5F) - 0.7F;
    player_apply_path_accel(w, m, record);
}

static void ground_cling(struct task_work *w, struct task_motion *m,
                         struct player *record)
{
    record->ground_flags |= WORLD_CLING;
    player_accel_ground(w, m, record);
}

static void stick_cling(struct task_work *w, struct task_motion *m,
                        struct player *record)
{
    record->ground_flags |= WORLD_CLING;
    player_turn_to_stick(w, m, record);
}

static void ground_level(struct task_work *w, struct task_motion *m,
                         struct player *record)
{
    record->ground_flags |= WORLD_NO_SLOPE;
    player_accel_ground(w, m, record);
}

static void ground_event(struct task_work *w, struct task_motion *m,
                         struct player *record)
{
    w->flags |= PLAYER_EVENT_DRIVEN;
    event.action = (Uint8)(((Uint16)w->ang.y >> 13) + (record->level > 0.5F));
    player_accel_ground(w, m, record);
}

static void air_event(struct task_work *w, struct task_motion *m,
                      struct player *record)
{
    w->flags |= PLAYER_EVENT_DRIVEN;
    event.action = (Uint8)(((Uint16)w->ang.y >> 13) + (record->level > 0.5F));
    player_accel_air(w, m, record);
}

static void board_slow(struct task_work *w, struct task_motion *m,
                       struct player *record)
{
    player_accel_board(w, m, record, 2.0F);
}

static void board_fast(struct task_work *w, struct task_motion *m,
                       struct player *record)
{
    player_accel_board(w, m, record, 5.0F);
}

static void air_off_ground(struct task_work *w, struct task_motion *m,
                           struct player *record)
{
    w->flags &= ~PLAYER_ON_GROUND;
    player_turn_to_stick(w, m, record);
    player_accel_air(w, m, record);
    player_apply_accel(w, m, record);
}

#endif
