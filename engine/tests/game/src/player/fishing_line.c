/* src/player/fishing_line.c: the rope from the rod's tip to the lure */
#include "check.h"

#include "player/fishing_line.c"

#define LAST (FISHING_LINE_POINTS - 1)

static struct fishing_line line;
static struct task_work camera;
static Float ground, asked_y;
static int drawn;
static int alphas[FISHING_LINE_POINTS];

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK(slope != NULL);
    asked_y = y;
    return ground;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    int i;

    CHECK_PTR(p->p, line.pos);
    CHECK_PTR(p->tex, NULL);
    CHECK_INT(p->num, FISHING_LINE_POINTS);
    CHECK_INT(n, FISHING_LINE_POINTS - 1);
    CHECK_INT(attr, NJD_TRANSPARENT | NJD_DRAW_CONNECTED);
    for (i = 0; i < FISHING_LINE_POINTS; i++) {
        alphas[i] = p->col[i].argb.a;
        CHECK_INT(p->col[i].argb.r, 0xff);
        CHECK_INT(p->col[i].argb.g, 0xff);
        CHECK_INT(p->col[i].argb.b, 0xff);
    }
    drawn++;
}

/* a line along x at y 100, gap apart, over ground far below */
static void lay(Float gap)
{
    int i;

    memset(&line, 0, sizeof line);
    ground = -1000.0F;
    for (i = 0; i < FISHING_LINE_POINTS; i++) {
        line.pos[i].x = i * gap;
        line.pos[i].y = 100.0F;
    }
}

static void lay_over(Float gap, Float height)
{
    lay(gap);
    ground = height;
}

static void step(enum fishing_line_mode mode)
{
    NJS_POINT3 from = line.pos[0], to = line.pos[LAST];

    fishing_line_step(&line, &from, &to, mode);
}

TEST(a_reset_puts_every_point_at_the_start_at_rest)
{
    NJS_POINT3 ends[2] = {{1.0F, 2.0F, 3.0F}, {111.0F, 222.0F, 333.0F}};
    int i;

    memset(&line, 0x41, sizeof line);
    fishing_line_reset_ends(&line, ends);
    for (i = 0; i < FISHING_LINE_POINTS; i++) {
        /* the known fault: the points don't spread toward the end */
        CHECK_FLOAT(line.pos[i].x, 1.0F);
        CHECK_FLOAT(line.pos[i].y, 2.0F);
        CHECK_FLOAT(line.pos[i].z, 3.0F);
        CHECK_FLOAT(line.speed[i].x, 0.0F);
        CHECK_FLOAT(line.speed[i].y, 0.0F);
        CHECK_FLOAT(line.speed[i].z, 0.0F);
        CHECK_FLOAT(line.accel[i].x, 0.0F);
        CHECK_FLOAT(line.accel[i].y, 0.0F);
        CHECK_FLOAT(line.accel[i].z, 0.0F);
    }
}

TEST(a_step_moves_only_the_ends_to_their_places)
{
    NJS_POINT3 from = {-1.0F, 101.0F, 2.0F}, to = {60.0F, 90.0F, 5.0F};

    lay(5.0F);
    fishing_line_step(&line, &from, &to, FISHING_LINE_SLACK);
    CHECK_MEM(&line.pos[0], &from, sizeof from);
    CHECK_MEM(&line.pos[LAST], &to, sizeof to);
    CHECK_FLOAT(line.speed[0].y, 0.0F);
    CHECK_FLOAT(line.speed[LAST].y, 0.0F);
    CHECK_FLOAT(line.accel[0].y, 0.0F);
    CHECK_FLOAT(line.accel[LAST].y, 0.0F);
}

TEST(a_slack_line_within_10_only_falls)
{
    int i;

    lay(10.0F);
    step(FISHING_LINE_SLACK);
    for (i = 1; i < LAST; i++) {
        CHECK_NEAR(line.pos[i].x, i * 10.0F, 0.001F);
        CHECK_NEAR(line.pos[i].y, 100.0F - 0.045F, 0.0001F);
        CHECK_NEAR(line.speed[i].y, -0.045F, 0.0001F);
        CHECK_FLOAT(line.accel[i].y, 0.0F);
    }
    step(FISHING_LINE_SLACK);
    CHECK_NEAR(line.speed[5].y, -(0.045F + 0.05F) * 0.9F, 0.0001F);
}

/* how far point 5 goes along x when it lies off by off, its neighbors
 * gap from its place */
static Float pulled(Float gap, Float off, enum fishing_line_mode mode)
{
    lay(gap);
    line.pos[5].x += off;
    step(mode);
    return line.pos[5].x - ((5.0F * gap) + off);
}

TEST(a_slack_line_pulls_gently_past_10_and_hard_past_20)
{
    /* neighbors at 8 + 4 behind and 8 - 4 ahead: only the first pulls */
    CHECK_NEAR(pulled(8.0F, 4.0F, FISHING_LINE_SLACK), -12.0F * 0.08F * 0.9F,
               0.001F);
    CHECK_NEAR(pulled(8.0F, -4.0F, FISHING_LINE_SLACK), 12.0F * 0.08F * 0.9F,
               0.001F);
    /* 20 is still gentle */
    CHECK_NEAR(pulled(10.0F, 10.0F, FISHING_LINE_SLACK), -20.0F * 0.08F * 0.9F,
               0.001F);
    CHECK_NEAR(pulled(10.0F, -10.0F, FISHING_LINE_SLACK), 20.0F * 0.08F * 0.9F,
               0.001F);
    CHECK_NEAR(pulled(13.0F, 8.0F, FISHING_LINE_SLACK), -21.0F * 0.24F * 0.9F,
               0.001F);
    CHECK_NEAR(pulled(13.0F, -8.0F, FISHING_LINE_SLACK), 21.0F * 0.24F * 0.9F,
               0.001F);
}

TEST(a_taut_line_always_pulls_hard)
{
    /* 3 behind and 1 ahead */
    CHECK_NEAR(pulled(2.0F, 1.0F, FISHING_LINE_TAUT), -2.0F * 0.24F * 0.9F,
               0.001F);
    /* any other mode is taut */
    CHECK_NEAR(pulled(2.0F, 1.0F, (enum fishing_line_mode)7),
               -2.0F * 0.24F * 0.9F, 0.001F);
    /* evenly laid, the pulls cancel */
    CHECK_NEAR(pulled(2.0F, 0.0F, FISHING_LINE_TAUT), 0.0F, 0.001F);
}

TEST(a_pull_works_in_y_and_z_too)
{
    lay(0.0F);
    line.pos[5].y = 104.0F;
    line.pos[5].z = -6.0F;
    step(FISHING_LINE_TAUT);
    CHECK_NEAR(line.speed[5].x, 0.0F, 0.0001F);
    CHECK_NEAR(line.speed[5].y, ((-8.0F * 0.24F) - 0.05F) * 0.9F, 0.001F);
    CHECK_NEAR(line.speed[5].z, 12.0F * 0.24F * 0.9F, 0.001F);
    /* its neighbors are pulled toward it, by where it was */
    CHECK_NEAR(line.speed[4].z, -6.0F * 0.24F * 0.9F, 0.001F);
    CHECK_NEAR(line.speed[6].z, -6.0F * 0.24F * 0.9F, 0.001F);
}

TEST(a_marked_point_drags_twice)
{
    lay(5.0F);
    line.double_drag = 1 << 5;
    line.speed[5].x = line.speed[6].x = 1.0F;
    line.speed[5].z = 2.0F;
    step(FISHING_LINE_SLACK);
    CHECK_NEAR(line.speed[5].x, 0.8F, 0.0001F);
    CHECK_NEAR(line.speed[5].y, -0.04F, 0.0001F);
    CHECK_NEAR(line.speed[5].z, 1.6F, 0.0001F);
    CHECK_NEAR(line.speed[6].x, 0.9F, 0.0001F);
}

TEST(a_point_on_the_ground_rises_2_above_it)
{
    lay(5.0F);
    ground = 101.0F;
    step(FISHING_LINE_SLACK);
    CHECK_FLOAT(line.pos[5].y, 103.0F);
    /* the ground is asked for from 2 above the point */
    CHECK_NEAR(asked_y, 101.955F, 0.001F);
    lay(5.0F);
    ground = 99.9F;
    step(FISHING_LINE_SLACK);
    CHECK_NEAR(line.pos[5].y, 99.955F, 0.001F);
    ground = line.pos[5].y; /* right on the ground */
    lay_over(5.0F, ground);
    step(FISHING_LINE_SLACK);
    CHECK_FLOAT(line.pos[5].y, ground + 2.0F);
}

TEST(a_line_fades_with_its_distance)
{
    int i;

    lay(1.0F);
    camera_work = &camera;
    for (i = 0; i < FISHING_LINE_POINTS; i++) {
        line.pos[i].x = 0.0F;
    }
    line.pos[1].x = 11.0F; /* 255 - 30 is 225, cut to 224 */
    line.pos[2].y += 12.0F; /* 255 - 36 */
    line.pos[3].z = -20.0F; /* 255 - 100 */
    line.pos[4].x = 27.0F; /* 255 - 182 */
    line.pos[5].x = 28.0F; /* 255 - 196 is 59, raised to 64 */
    line.pos[6].x = 1000.0F;
    camera.pos.x = 300.0F;
    camera.pos.y = 100.0F;
    camera.pos.z = -200.0F;
    for (i = 0; i < FISHING_LINE_POINTS; i++) {
        line.pos[i].x += 300.0F;
        line.pos[i].z -= 200.0F;
    }
    fishing_line_draw(&line);
    CHECK_INT(drawn, 1);
    CHECK_INT(alphas[0], 0xe0);
    CHECK_INT(alphas[1], 0xe0);
    CHECK_INT(alphas[2], 219);
    CHECK_INT(alphas[3], 155);
    CHECK_INT(alphas[4], 73);
    CHECK_INT(alphas[5], 0x40);
    CHECK_INT(alphas[6], 0x40);
    camera_work = NULL;
    fishing_line_draw(&line);
    CHECK_INT(alphas[0], 0x80);
    CHECK_INT(alphas[6], 0x80);
}
