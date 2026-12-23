/* modules/b_chaos0/patrol_car.c: the parked patrol car: its solid, its
 * motion, and how bright each of its lamps is to the camera */
#include "check.h"

#include <ninja.h>

void draw_light(NJS_SPRITE *sp, Int n, Uint32 attr);
#define njDrawSprite3D draw_light
#include "b_chaos0/patrol_car.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define LIGHTS 8 /* two pools, two headlights, and four beacons */

static NJS_MATRIX stack[16];
static struct task_work eye;
static struct chaos chaos;
static struct task_force force;
static NJS_OBJECT solid;
static NJS_MOTION motion;
static Bool near, none_lent;
static int added, removed, freed, cars, lights;
static Float car_frame, alpha, green;
static NJS_POINT3 car_at, car_x;
static struct light {
    int kind;
    Float alpha, green, size;
    NJS_POINT3 at, up;
} lit[LIGHTS];

NJS_ACTION chaos0_patrol_car_action[1] = {{NULL, &motion}};
NJS_MODEL chaos0_patrol_car_solid_model;

NJS_OBJECT *world_object_alloc(void)
{
    memset(&solid, 0x55, sizeof solid);
    return &solid;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, 0);
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &solid);
    added++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &solid);
    removed++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &solid);
    CHECK_INT(removed, 1);
    freed++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(radius, 50.0F);
    return near;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, chaos0_patrol_car_action);
    car_frame = frame;
    car_at = placed(0.0F, 0.0F, 0.0F);
    car_x = placed(1.0F, 0.0F, 0.0F);
    cars++;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    (void)r;
    (void)b;
    alpha = a;
    green = g;
}

void draw_light(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    struct light *light = &lit[lights++ % LIGHTS];
    NJS_POINT3 x = placed(1.0F, 0.0F, 0.0F);

    CHECK_PTR(sp, &car_sprite);
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    light->kind = n;
    light->alpha = alpha;
    light->green = green;
    light->at = placed(0.0F, 0.0F, 0.0F);
    light->up = placed(0.0F, 0.0F, 1.0F);
    x.x -= light->at.x;
    x.y -= light->at.y;
    x.z -= light->at.z;
    light->size = sqrtf((x.x * x.x) + (x.y * x.y) + (x.z * x.z));
}

/* it stands at the world's middle, and the camera at (x, y, z) */
static void begin(Float x, Float y, Float z)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&eye, 0, sizeof eye);
    memset(&chaos, 0, sizeof chaos);
    memset(&force, 0x55, sizeof force);
    camera_work = &eye;
    chaos_record = &chaos;
    eye.pos.x = x;
    eye.pos.y = y;
    eye.pos.z = z;
    motion.nbFrame = 10;
    chaos0_patrol_car_solid_model.r = 30.0F;
    near = FALSE;
    added = removed = freed = cars = lights = 0;
    task_create(TASK_WORK, 1, chaos0_patrol_car_step);
    children[0].task.force = &force;
}

static void step(int count)
{
    while (count-- > 0) {
        lights = 0;
        STEP_CHILD(0);
    }
}

TEST(it_puts_its_solid_in_the_world)
{
    begin(100.0F, 0.0F, 0.0F);
    CHILD(0)->pos.x = 1.0F;
    CHILD(0)->pos.y = 2.0F;
    CHILD(0)->pos.z = 3.0F;
    CHILD(0)->ang.y = 0x1234;
    step(1);
    CHECK_INT(added, 1);
    CHECK_AT(*(NJS_POINT3 *)solid.pos, 1.0F, 2.0F, 3.0F);
    CHECK_AT(*(NJS_POINT3 *)solid.scl, 1.0F, 1.0F, 1.0F);
    CHECK_INT(solid.ang[1], 0x1234);
    CHECK_PTR(solid.model, &chaos0_patrol_car_solid_model);
    CHECK_PTR(solid.child, NULL);
    CHECK_PTR(solid.sibling, NULL);
    CHECK_INT(cars, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(freed, 1);
    VARS(CHILD(0))->solid = NULL;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(freed, 1);
}

TEST(its_solid_is_tested_near_a_player)
{
    begin(100.0F, 0.0F, 0.0F);
    step(2);
    CHECK_INT(CHILD(0)->flags & WORLD_TESTED, 0);
    near = TRUE;
    step(1);
    CHECK((CHILD(0)->flags & WORLD_TESTED) != 0);
    near = FALSE;
    step(1);
    CHECK_INT(CHILD(0)->flags & WORLD_TESTED, 0);
    CHECK_AT(force.speed, 0.0F, 0.0F, 0.0F);
}

TEST(its_motion_goes_round)
{
    begin(100.0F, 0.0F, 0.0F);
    step(1 + 24);
    CHECK_NEAR(car_frame, 9.6F, 1e-3F);
    step(2);
    CHECK_NEAR(car_frame, 0.4F, 1e-3F);
    CHECK_INT(BEACON(CHILD(0)), 26 * 0x600);
}

TEST(a_high_camera_sees_no_car)
{
    begin(100.0F, 0.0F, 0.0F);
    chaos.camera_mode = CAMERA_MODE_CHAOS_P;
    step(3);
    CHECK_INT(cars, 0);
    CHECK_INT(lights, 0);
}

TEST(two_pools_lie_on_the_road_ahead)
{
    begin(100.0F, 0.0F, 0.0F);
    CHILD(0)->pos.y = 5.0F;
    step(2);
    CHECK_INT(lights, 8);
    CHECK_INT(lit[0].kind, POOL);
    CHECK_INT(lit[1].kind, POOL);
    CHECK_FLOAT(lit[0].alpha, 0.5F);
    CHECK_AT(lit[0].at, -53.0F, 5.02F, -10.3F);
    CHECK_AT(lit[1].at, -53.0F, 5.01F, 10.3F);
    CHECK_AT(lit[0].up, -53.0F, 4.02F, -10.3F);
    CHECK_NEAR(lit[0].size, 1.3F, 1e-4F);
    CHILD(0)->ang.y = 0x4000;
    step(1);
    CHECK_AT(car_at, 0.0F, 5.0F, 0.0F);
    CHECK_AT(car_x, 0.0F, 5.0F, -1.0F);
    CHECK_AT(lit[0].at, -10.3F, 5.02F, 53.0F);
}

TEST(headlights_shine_to_a_camera_ahead)
{
    static const struct {
        Float x, z, plus, minus; /* the brightness of each */
    } cases[] = {{-99.504F, 9.9504F, 1.1F, 1.0276F}, /* along the first */
                 {-99.504F, -9.9504F, 0.986F, 1.1F}, /* and the second */
                 {99.504F, 0.0F, 0.0F, 0.0F},
                 {0.0F, 100.0F, -0.4138F, 0.0F}}; /* a dark patch, aside */
    int i;

    for (i = 0; i < 4; i++) {
        begin(cases[i].x, 0.0F, cases[i].z);
        step(2);
        CHECK_INT(lit[2].kind, GLOW);
        CHECK_NEAR(lit[2].alpha, cases[i].plus, 1e-3F);
        CHECK_NEAR(lit[3].alpha, cases[i].minus, 1e-3F);
        CHECK_NEAR(lit[2].size, fabsf(lit[2].alpha) * 1.5F, 1e-4F);
        CHECK_NEAR(lit[3].size, fabsf(lit[3].alpha) * 1.5F, 1e-4F);
    }
    begin(-1000.0F, 6.6F, 9.0F); /* right ahead of the first lamp */
    step(2);
    CHECK_AT(lit[2].at, -37.51F, 6.6F, 9.0F);
    CHECK_NEAR(lit[3].at.x, -37.5F, 0.02F);
    CHECK_NEAR(lit[3].at.z, -8.706F, 0.02F);
}

TEST(beacons_shine_as_they_face_the_camera)
{
    int i;

    begin(1000.0F, 0.0F, 0.0F);
    step(1);
    BEACON(CHILD(0)) = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(lights, 8);
    CHECK_NEAR(lit[4].alpha, 1.3F, 1e-3F);
    CHECK_NEAR(lit[5].alpha, 0.3F, 1e-3F);
    CHECK_NEAR(lit[6].alpha, 0.6536F, 1e-3F);
    CHECK_NEAR(lit[7].alpha, 0.6536F, 1e-3F);
    for (i = 0; i < 4; i++) {
        CHECK_NEAR(lit[4 + i].size, lit[4 + i].alpha * 0.6F, 1e-4F);
        CHECK_FLOAT(lit[4 + i].green, 0.4F);
        CHECK_NEAR(lit[4 + i].at.x, 9.7F, 0.02F);
        CHECK_NEAR(lit[4 + i].at.z, beacon_lamps[i].z, 0.05F);
    }
    BEACON(CHILD(0)) = 0x4000;
    lights = 0;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(lit[4].alpha, 0.3F, 1e-3F);
    CHECK_NEAR(lit[5].alpha, 1.3F, 1e-3F); /* its back shines too */
}
