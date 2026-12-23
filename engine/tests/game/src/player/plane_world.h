/* a world of planes for src/player/ tests, one plane an object: a fake
 * polygon_collect_near that lists them all, and a fake polygon_sweep that
 * touches a plane where the ball's end lies within its radius of the
 * plane's front. included after player_fakes.h */
#ifndef PLANE_WORLD_H
#define PLANE_WORLD_H

/* ---- the world: planes, one an object ------------------------------------ */

#define PLANES 4

/* the tests' own: without it, an undefined DOT would be a stub giving 0 */
#define DOT(a, b) (((a)->x * (b)->x) + ((a)->y * (b)->y) + ((a)->z * (b)->z))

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

#endif
