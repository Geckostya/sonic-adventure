/* src/player/tails_trail.c: the quads Tails' tails leave */
#include "check.h"

#include "player/tails_trail.c"

static struct task task;
static struct tails_trail_work work;
static NJS_POINT3 middle;
static struct collision_work collision;
static struct collision_shape shape;
static int inits, registers, kills, draws, leaves;
static int blend[2], blend_drawn[2];
static NJS_POINT3COL *quad;

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(of, &task);
    CHECK_INT(unused, 1);
    CHECK_PTR(shapes, &tails_trail_shape);
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(count, 1);
    shape = *shapes;
    collision.shapes = &shape;
    work.collision = &collision;
    inits++;
}

void collision_register(struct task_work *of)
{
    CHECK_PTR(of, &work);
    registers++;
}

void task_kill(struct task *of)
{
    kills++;
}

Bool placement_try_leave(struct task *of)
{
    CHECK_PTR(of, &task);
    leaves++;
    return FALSE;
}

void njColorBlendingMode(Int target, Int mode)
{
    blend[target == NJD_SOURCE_COLOR ? 0 : 1] = mode;
}

void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    quad = p;
    CHECK_INT(n, 4);
    CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT);
    blend_drawn[0] = blend[0];
    blend_drawn[1] = blend[1];
    draws++;
}

static void set(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

static void check(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.001F);
    CHECK_NEAR(point->y, y, 0.001F);
    CHECK_NEAR(point->z, z, 0.001F);
}

static void shade(NJS_BGRA *of, int r, int g, int b)
{
    of->r = r;
    of->g = g;
    of->b = b;
}

static void setup(void)
{
    memset(&work, 0, sizeof work);
    task.work = (struct task_work *)&work;
    task.extra = (void *)&middle;
    set(&middle, 0.0F, 10.0F, 0.0F);
    set(&work.center, 100.0F, 10.0F, 0.0F);
    set(&work.to, 10.0F, 20.0F, -10.0F);
    set(&work.from, 110.0F, 0.0F, 20.0F);
    shade(&tails_trail_shades[0], 200, 100, 40);
    shade(&tails_trail_shades[1], 100, 200, 80);
    shade(&tails_trail_shades[2], 60, 120, 240);
    shade(&tails_trail_shades[3], 240, 60, 120);
    memcpy(tails_inner_shades, tails_trail_shades, sizeof tails_inner_shades);
}

TEST(an_outer_trail_first_closes_its_body_edge_in)
{
    setup();
    tails_trail_step(&task);
    CHECK_INT(inits, 1);
    CHECK_INT(work.timer, 1);
    check(&middle, 4.0F, 14.0F, -4.0F);
    check(&work.center, 104.0F, 6.0F, 8.0F);
    check(&work.to, 10.0F, 20.0F, -10.0F);
    check(&work.from, 110.0F, 0.0F, 20.0F);
    /* corners: where the tail was, where it is, the body now, then */
    check(&tails_trail_points[0], 110.0F, 0.0F, 20.0F);
    check(&tails_trail_points[1], 10.0F, 20.0F, -10.0F);
    check(&tails_trail_points[2], 4.0F, 14.0F, -4.0F);
    check(&tails_trail_points[3], 104.0F, 6.0F, 8.0F);
    CHECK_PTR(quad, &tails_trail_quad);
    CHECK_INT(draws, 1);
    CHECK_INT(leaves, 1);
    CHECK_INT(registers, 0);
}

TEST(a_trail_off_the_middle_closes_in_too)
{
    setup();
    set(&middle, 5.0F, 10.0F, -5.0F);
    set(&work.center, 100.0F, 10.0F, 4.0F);
    tails_trail_step(&task);
    check(&middle, 7.0F, 14.0F, -7.0F);
    check(&work.center, 104.0F, 6.0F, 10.4F);
    setup();
    set(&middle, 5.0F, 10.0F, -5.0F);
    set(&work.center, 100.0F, 10.0F, 4.0F);
    tails_trail_inner_step(&task);
    check(&middle, 8.5F, 17.0F, -8.5F);
    check(&work.center, 107.0F, 3.0F, 15.2F);
}

TEST(an_outer_trail_then_spreads_its_tail_edge)
{
    setup();
    tails_trail_step(&task);
    tails_trail_step(&task);
    CHECK_INT(inits, 1);
    check(&work.to, 10.06F, 20.06F, -10.06F);
    check(&work.from, 110.06F, -0.06F, 20.12F);
    check(&middle, 4.0F, 14.0F, -4.0F);
    check(&work.center, 104.0F, 6.0F, 8.0F);
}

TEST(an_outer_trail_adds_its_light_and_puts_the_blend_back)
{
    setup();
    tails_trail_step(&task);
    CHECK_INT(blend_drawn[0], NJD_COLOR_BLENDING_ONE);
    CHECK_INT(blend_drawn[1], NJD_COLOR_BLENDING_ONE);
    CHECK_INT(blend[0], NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(blend[1], NJD_COLOR_BLENDING_BOTHSRCALPHA);
}

/* the shade between a and b that a corner t of the way through its life has */
static int faded(int a, int b, Float t)
{
    return (1.0F - t) * (((1.0F - t) * a) + (t * b));
}

static void check_color(const NJS_COLOR *color, int a, int b, Float t)
{
    static const int shades[4][3] = {
        {200, 100, 40}, {100, 200, 80}, {60, 120, 240}, {240, 60, 120}};

    CHECK_NEAR(color->argb.r, faded(shades[a][0], shades[b][0], t), 1);
    CHECK_NEAR(color->argb.g, faded(shades[a][1], shades[b][1], t), 1);
    CHECK_NEAR(color->argb.b, faded(shades[a][2], shades[b][2], t), 1);
}

TEST(an_outer_trails_older_edge_is_a_step_more_faded)
{
    setup();
    work.timer = 8;
    work.collision = &collision;
    collision.shapes = &shape;
    tails_trail_step(&task);
    check_color(&tails_trail_colors[0], 0, 1, 10.0F / 18.0F);
    check_color(&tails_trail_colors[1], 0, 1, 9.0F / 18.0F);
    check_color(&tails_trail_colors[2], 2, 3, 9.0F / 18.0F);
    check_color(&tails_trail_colors[3], 2, 3, 10.0F / 18.0F);
}

TEST(an_outer_trail_strikes_from_step_9_until_step_12)
{
    int step, want = 0;

    setup();
    for (step = 0; step < 17; step++) {
        tails_trail_step(&task);
        want += step >= 9 && step < 12;
        CHECK_INT(registers, want);
        if (step == 9) {
            check(&shape.center, work.to.x + ((work.to.x - middle.x) * 0.6F),
                  work.to.y + ((work.to.y - middle.y) * 0.6F),
                  work.to.z + ((work.to.z - middle.z) * 0.6F));
        }
    }
    CHECK_INT(want, 3);
}

TEST(an_outer_trail_lives_18_steps)
{
    int step;

    setup();
    for (step = 0; step < 17; step++) {
        tails_trail_step(&task);
        CHECK_INT(kills, 0);
    }
    CHECK_INT(draws, 17);
    tails_trail_step(&task);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 17);
    CHECK_INT(leaves, 17);
}

TEST(an_inner_trail_closes_in_further)
{
    setup();
    tails_trail_inner_step(&task);
    check(&middle, 7.0F, 17.0F, -7.0F);
    check(&work.center, 107.0F, 3.0F, 14.0F);
    check(&tails_inner_points[0], 110.0F, 0.0F, 20.0F);
    check(&tails_inner_points[1], 10.0F, 20.0F, -10.0F);
    check(&tails_inner_points[2], 7.0F, 17.0F, -7.0F);
    check(&tails_inner_points[3], 107.0F, 3.0F, 14.0F);
    CHECK_PTR(quad, &tails_inner_quad);
    CHECK_INT(blend_drawn[0], NJD_COLOR_BLENDING_ONE);
    CHECK_INT(blend_drawn[1], NJD_COLOR_BLENDING_ONE);
    CHECK_INT(blend[0], NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(blend[1], NJD_COLOR_BLENDING_BOTHSRCALPHA);
    tails_trail_inner_step(&task);
    check(&work.to, 10.6F, 20.6F, -10.6F);
    check(&work.from, 110.6F, -0.6F, 21.2F);
}

TEST(an_inner_trail_lives_12_steps_and_never_strikes)
{
    int step;

    setup();
    for (step = 0; step < 11; step++) {
        tails_trail_inner_step(&task);
    }
    CHECK_INT(kills, 0);
    CHECK_INT(draws, 11);
    tails_trail_inner_step(&task);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 11);
    CHECK_INT(leaves, 11);
    CHECK_INT(inits, 0);
    CHECK_INT(registers, 0);
}

TEST(an_inner_trails_older_edge_is_a_step_more_faded)
{
    setup();
    work.timer = 5;
    tails_trail_inner_step(&task);
    check_color(&tails_inner_colors[0], 0, 1, 7.0F / 12.0F);
    check_color(&tails_inner_colors[1], 0, 1, 6.0F / 12.0F);
    check_color(&tails_inner_colors[2], 2, 3, 6.0F / 12.0F);
    check_color(&tails_inner_colors[3], 2, 3, 7.0F / 12.0F);
}
