/* modules/shooting/shot.c: the tornado's bullets and missiles */
#include "check.h"

#include "shooting/shot.c"

#include "src/object/objects.h"

struct task *reticle_target;
static Bool locked;
static Float alpha;
static int rays;
static struct {
    NJS_POINT3 pos;
    Float alpha;
} ray;

#define TORNADO (&units[20].body.work)
#define TARGET (&units[21].task)

Bool lock_holds(struct task *target)
{
    CHECK_PTR(target, TARGET);
    return locked;
}

void njFogDisable(void)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    alpha = a;
}

void beam_draw_ray(NJS_POINT3 *pos, struct angles *ang, Float *width,
                   Uint32 *color, Float length)
{
    CHECK_FLOAT(length, 40.0F);
    CHECK_INT(ang->y, 0x4000);
    ray.pos = *pos;
    ray.alpha = alpha;
    rays++;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return (way > step ? from + step : way < -step ? from - step : to) & 0xffff;
}

static void step(int count)
{
    while (count--) {
        shooting_shot_step(SELF);
    }
}

/* a shot from a tornado at 100,200,300 that faces +z */
static void begin(int lock)
{
    world_begin();
    made = 1;
    unit_init(&units[20]);
    unit_init(&units[21]);
    place(&TORNADO->pos, 100.0F, 200.0F, 300.0F);
    memset(&TORNADO->ang, 0, sizeof TORNADO->ang);
    memset(&shooting_flight, 0, sizeof shooting_flight);
    TORNADO->ang.z = 0x1000; /* a roll it leaves out */
    SELF->parent = &units[20].task;
    SELF->extra = lock < 0 ? NULL : TARGET;
    WORK->mode = 0;
    SHOT_VARS(WORK)->lock = lock;
    draws = registers = 0;
}

TEST(a_bullet_flies_straight)
{
    begin(-1);
    reticle_target = NULL;
    shooting_flight.ang.y = 0x4000;
    step(1);
    CHECK_INT(WORK->mode, SHOT_BULLET);
    CHECK_INT(WORK->ang.z, 0);
    CHECK_INT(WORK->collision->kind, COLLISION_ATTACK);
    CHECK_VEC(WORK->scl, 40.0F, 0.0F, 0.0F, 1e-3F);
    step(179);
    CHECK_INT(WORK->mode, SHOT_BULLET);
    step(1);
    CHECK_INT(WORK->mode, SHOT_GONE);
    CHECK_VEC(WORK->pos, 7300.0F, 200.0F, 300.0F, 0.1F);
    CHECK_INT(draws, 180);
    CHECK_INT(registers, 180);
    CHECK_PTR(drawn[0].what, &bullet_object);
    CHECK_VEC(drawn[0].at, 100.0F, 200.0F, 300.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, -1.0F, 1e-5F);
    CHECK_POPPED();
    world_log[0] = 0;
    step(1);
    CHECK_LOG("kill;step children;");
}

TEST(a_bullet_turns_once_toward_its_target)
{
    static const struct {
        NJS_POINT3 to;
        NJS_VECTOR speed;
    } ways[] = {
        /* within 30 degrees it goes right for it, and else turns 30 */
        {{100.0F, 200.0F, 900.0F}, {0.0F, 0.0F, 40.0F}},
        {{400.0F, 200.0F, 900.0F}, {17.89F, 0.0F, 35.78F}},
        {{900.0F, 200.0F, 300.0F}, {20.0F, 0.0F, 34.64F}},
        {{-900.0F, 200.0F, 300.0F}, {-20.0F, 0.0F, 34.64F}},
        {{100.0F, 500.0F, 900.0F}, {0.0F, 17.89F, 35.78F}},
        {{100.0F, -900.0F, 301.0F}, {0.0F, -20.0F, 34.64F}},
    };
    int i;

    for (i = 0; i < (int)(sizeof ways / sizeof ways[0]); i++) {
        begin(-1);
        reticle_target = TARGET;
        TARGET->work->pos = ways[i].to;
        shooting_flight.ang.y = 0x4000; /* which its aim then forgets */
        step(1);
        CHECK_VEC(WORK->scl, ways[i].speed.x, ways[i].speed.y, ways[i].speed.z,
                  0.02F);
        TARGET->work->pos.x += 500.0F;
        step(1);
        CHECK_VEC(WORK->scl, ways[i].speed.x, ways[i].speed.y, ways[i].speed.z,
                  0.02F);
        CHECK_POPPED();
    }
}

TEST(a_hit_ends_a_shot)
{
    int lock;

    for (lock = -1; lock < 1; lock++) {
        begin(lock);
        reticle_target = NULL;
        step(3);
        world_log[0] = 0;
        registers = 0;
        CHECK_NEAR(WORK->pos.z, 380.0F, 1e-3F);
        touch(WORK->collision, TARGET);
        step(1);
        CHECK_INT(WORK->mode, SHOT_GONE);
        CHECK_NEAR(WORK->pos.z, 380.0F, 1e-3F);
        CHECK_INT(registers, 1);
        step(1);
        CHECK_LOG("step children;kill;step children;");
        SELF->destructor(SELF);
        CHECK_PTR(SELF->extra, NULL); /* a missile's target isn't freed */
    }
}

TEST(a_missile_homes_while_it_is_locked)
{
    int i;
    Float x;

    begin(3);
    locked = TRUE;
    place(&TARGET->work->pos, 100000.0F, 200.0F, 340.0F);
    step(1);
    CHECK_INT(WORK->mode, SHOT_MISSILE);
    CHECK_VEC(WORK->scl, 0.0F, 0.0F, 40.0F, 1e-3F);
    step(1); /* on, and then a turn of 12 degrees */
    CHECK_VEC(WORK->pos, 100.0F, 200.0F, 340.0F, 1e-3F);
    CHECK_VEC(WORK->scl, 8.316F, 0.0F, 39.126F, 0.01F);
    CHECK_PTR(drawn[0].what, &shooting_rocket_object);
    CHECK_NEAR(njScalor(&drawn[0].z), 2.0F, 1e-5F);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, -2.0F, 1e-4F);
    for (i = 0; i < 8; i++) {
        step(1);
    }
    CHECK_VEC(WORK->scl, 40.0F, 0.0F, 0.0F, 0.2F);
    /* the lock gone, it flies straight and forgets */
    locked = FALSE;
    place(&TARGET->work->pos, 0.0F, 200.0F, 0.0F);
    x = WORK->pos.x;
    step(1);
    CHECK_PTR(SELF->extra, NULL);
    locked = TRUE;
    step(9);
    CHECK_NEAR(WORK->pos.x, x + 400.0F, 0.1F);
    CHECK_POPPED();
    /* up as well */
    begin(3);
    place(&TARGET->work->pos, 100.0F, 100000.0F, 400.0F);
    step(2);
    CHECK_VEC(WORK->scl, 0.0F, 8.316F, 39.126F, 0.01F);
}

TEST(a_missile_lasts_three_seconds)
{
    begin(0);
    SELF->extra = NULL;
    no_tasks = TRUE; /* no room for its trail */
    step(180);
    CHECK_INT(WORK->mode, SHOT_MISSILE);
    step(1);
    CHECK_INT(WORK->mode, SHOT_GONE);
    CHECK_NEAR(WORK->pos.z, 300.0F + 7200.0F, 0.5F);
}

TEST(a_shot_draws_at_a_frame_s_first_step)
{
    int lock;

    for (lock = -1; lock < 1; lock++) {
        begin(lock);
        reticle_target = NULL;
        step(1);
        frame_step = 1;
        step(1);
        CHECK_INT(draws, 0);
        frame_step = 0;
        SELF->draw(SELF); /* a paused missile draws as a bullet */
        CHECK_PTR(drawn[0].what, &bullet_object);
    }
}

TEST(a_ray_of_the_trail_fades)
{
    struct task *trail;
    int i;

    begin(0);
    SELF->extra = NULL;
    TORNADO->ang.y = 0x4000;
    step(2);
    CHECK_INT(made, 2);
    trail = &MADE(0)->task;
    CHECK_FLOAT(missile_smoke.pos.x, 100.0F);
    draws = 0;
    trail->step(trail);
    CHECK_INT(draws, 1); /* the missile, as the ray is made */
    place(&WORK->pos, 0.0F, 0.0F, 0.0F);
    for (i = 0; i < 10; i++) {
        CHECK_INT(trail->work->mode, SHOT_MISSILE);
        trail->step(trail);
        CHECK_INT(rays, i + 1);
        CHECK_NEAR(ray.alpha, -0.5F - (0.05F * i), 1e-5F);
        CHECK_NEAR(ray.pos.x, 140.0F, 1e-3F);
        CHECK_FLOAT(alpha, 0.0F);
    }
    world_log[0] = 0;
    trail->step(trail);
    CHECK_LOG("kill;");
    CHECK_INT(rays, 10);
    CHECK_INT(stub_calls("draw_attr_save"), 10);
    CHECK_INT(stub_calls("draw_attr_restore"), 10);
}
