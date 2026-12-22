/* src/effect/beam.c: beams that swing about a point, and their quads */
#include <math.h>
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/beam.c"
#undef rand

#include "fakes/xmtrx.h"

#define UNIT (RAND_MAX + 1)

static NJS_MATRIX stack[8];
static struct task task;
static struct beam block;
static int made, destroys, kills;
static Bool no_task, no_memory;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, 0);
    CHECK_INT(level, 4);
    if (no_task) {
        return NULL;
    }
    made++;
    memset(&task, 0, sizeof task);
    task.step = step;
    return &task;
}

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof block);
    memset(&block, 0x55, sizeof block);
    return no_memory ? NULL : &block;
}

void task_destroy(struct task *of)
{
    destroys++;
}

void task_kill(struct task *of)
{
    kills++;
}

/* a screen 10 off across and 20 off down */
void point_project_centered(NJS_POINT3 *pos, NJS_POINT3 *out)
{
    Float x = pos->x, y = pos->y, z = pos->z;

    out->x = x * 10.0F / z;
    out->y = y * 20.0F / z;
    out->z = z;
}

Angle angle_arc_tan2(Float y, Float x)
{
    return (Angle)lroundf(atan2f(y, x) * 32768.0F / 3.14159265F);
}

static int source_now, destination_now;

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

static NJS_POLYGON_VTX quad[4];
static NJS_TEXTURE_VTX textured[4];
static int quads, textures;
static Int texture_drawn;

void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans)
{
    CHECK_INT(count, 4);
    CHECK_INT(trans, TRUE);
    memcpy(quad, polygon, sizeof quad);
    quads++;
}

void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag)
{
    int i;

    CHECK_INT(count, 4);
    CHECK_INT(flag, TRUE);
    memcpy(textured, polygon, sizeof textured);
    for (i = 0; i < 4; i++) {
        quad[i].x = polygon[i].x;
        quad[i].y = polygon[i].y;
        quad[i].z = polygon[i].z;
        quad[i].col = polygon[i].col;
    }
    texture_drawn = tex;
    textures++;
}

static void check_corner(int i, Float x, Float y, Float z, Uint32 color)
{
    CHECK_NEAR(quad[i].x, 320.0F + x, 0.01F);
    CHECK_NEAR(quad[i].y, 240.0F + y, 0.01F);
    CHECK_NEAR(quad[i].z, z, 0.0001F);
    CHECK_INT(quad[i].col, color);
}

static Uint32 colors[2] = {0x11223344, 0x55667788};
static struct beam_texture texture = {
    7, {0x11223344, 0x55667788}, {{1, 2}, {3, 4}, {5, 6}, {7, 8}}};

static void setup(void)
{
    made = destroys = kills = quads = textures = 0;
    random_count = random_next = 0;
    no_task = no_memory = FALSE;
    frame_step = 0;
    _nj_near_clip_ = 1.0F;
    njInitMatrix(stack, 8, 0);
}

/* the same line, plain or textured */
static void line(Bool with_texture, Float x0, Float y0, Float z0, Float x1,
                 Float y1, Float z1)
{
    NJS_POINT3 from = {x0, y0, z0}, to = {x1, y1, z1};
    Float width[2] = {2.0F, 4.0F};
    int i;

    quads = textures = 0;
    if (!with_texture) {
        beam_draw_line(&from, &to, width, colors);
        return;
    }
    beam_draw_line_textured(&from, &to, width, &texture);
    if (textures != 0) {
        CHECK_INT(texture_drawn, 7);
        for (i = 0; i < 4; i++) {
            CHECK_FLOAT(textured[i].u, (Float)(1 + (2 * i)));
            CHECK_FLOAT(textured[i].v, (Float)(2 + (2 * i)));
        }
    }
}

static void lines(Bool with_texture)
{
    int *drawn = with_texture ? &textures : &quads;

    setup();
    /* level: the quad widens up and down */
    line(with_texture, 1.0F, 1.0F, 2.0F, 4.0F, 1.5F, 4.0F);
    CHECK_INT(*drawn, 1);
    line(with_texture, 1.0F, 1.0F, 2.0F, 3.0F, 2.0F, 4.0F);
    check_corner(0, 5.0F, 10.0F + 20.0F, 0.5F, colors[0]);
    check_corner(1, 5.0F, 10.0F - 20.0F, 0.5F, colors[0]);
    check_corner(2, 7.5F, 10.0F + 20.0F, 0.25F, colors[1]);
    check_corner(3, 7.5F, 10.0F - 20.0F, 0.25F, colors[1]);
    /* upright: it widens across */
    line(with_texture, 1.0F, 0.0F, 2.0F, 2.0F, 4.0F, 4.0F);
    check_corner(0, 5.0F - 10.0F, 0.0F, 0.5F, colors[0]);
    check_corner(1, 5.0F + 10.0F, 0.0F, 0.5F, colors[0]);
    check_corner(2, 5.0F - 10.0F, 20.0F, 0.25F, colors[1]);
    check_corner(3, 5.0F + 10.0F, 20.0F, 0.25F, colors[1]);
    frame_step = 1;
    line(with_texture, 1.0F, 0.0F, 2.0F, 2.0F, 4.0F, 4.0F);
    CHECK_INT(*drawn, 0);
}

/* a slanting line, 30 across and 40 down the screen */
static void slanting(Bool with_texture)
{
    setup();
    line(with_texture, 0.0F, 0.0F, 1.0F, 3.0F, 2.0F, 1.0F);
    check_corner(0, -16.0F, 24.0F, 1.0F, colors[0]);
    check_corner(1, 16.0F, -24.0F, 1.0F, colors[0]);
    check_corner(2, -2.0F, 88.0F, 1.0F, colors[1]);
    check_corner(3, 62.0F, -8.0F, 1.0F, colors[1]);
}

TEST(a_slanting_line)
{
    slanting(FALSE);
    slanting(TRUE);
}

TEST(the_line_draws)
{
    lines(FALSE);
    lines(TRUE);
}

TEST(a_line_cut_at_the_near_clip)
{
    setup();
    line(FALSE, 0.0F, 0.0F, 0.5F, 1.0F, 1.0F, 0.9F);
    CHECK_INT(quads, 0);
    /* its start: half the way in, 3 wide there */
    line(FALSE, 0.0F, 0.0F, 0.0F, 4.0F, 0.0F, 2.0F);
    CHECK_INT(quads, 1);
    check_corner(0, 20.0F, 60.0F, 1.0F, colors[0]);
    check_corner(1, 20.0F, -60.0F, 1.0F, colors[0]);
    check_corner(2, 20.0F, 40.0F, 0.5F, colors[1]);
    /* its end: a quarter of the way back, 3.5 wide */
    line(FALSE, 0.0F, 2.0F, 4.0F, 4.0F, 6.0F, 0.0F);
    CHECK_NEAR((quad[0].x + quad[1].x) / 2.0F, 320.0F, 0.01F);
    CHECK_NEAR((quad[0].y + quad[1].y) / 2.0F, 240.0F + 10.0F, 0.01F);
    CHECK_FLOAT(quad[0].z, 0.25F);
    CHECK_NEAR((quad[2].x + quad[3].x) / 2.0F, 320.0F + 30.0F, 0.01F);
    CHECK_NEAR((quad[2].y + quad[3].y) / 2.0F, 240.0F + 100.0F, 0.01F);
    CHECK_FLOAT(quad[2].z, 1.0F);
    line(FALSE, 0.0F, 0.0F, 4.0F, 4.0F, 0.0F, 0.0F);
    check_corner(0, 0.0F, 10.0F, 0.25F, colors[0]);
    check_corner(1, 0.0F, -10.0F, 0.25F, colors[0]);
    check_corner(2, 30.0F, 70.0F, 1.0F, colors[1]);
    check_corner(3, 30.0F, -70.0F, 1.0F, colors[1]);
    /* one end on the clip and the other behind it */
    line(FALSE, 0.0F, 0.0F, 1.0F, 4.0F, 0.0F, 0.0F);
    CHECK_INT(quads, 1);
    line(FALSE, 0.0F, 0.0F, 0.0F, 4.0F, 0.0F, 1.0F);
    CHECK_INT(quads, 1);
    /* on the clip, nothing is cut */
    line(FALSE, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F);
    check_corner(0, 0.0F, 40.0F, 1.0F, colors[0]);
    check_corner(2, 10.0F, 80.0F, 1.0F, colors[1]);
}

TEST(the_width_at_the_clip)
{
    NJS_POINT3 near = {1.0F, 2.0F, 0.0F}, far = {5.0F, 10.0F, 4.0F};

    setup();
    CHECK_FLOAT(beam_clip_near(&near, &far, 2.0F, 6.0F), 3.0F);
    CHECK_FLOAT(near.x, 2.0F);
    CHECK_FLOAT(near.y, 4.0F);
    CHECK_FLOAT(near.z, 1.0F);
    near.z = -1.0F;
    near.x = 1.0F;
    near.y = 2.0F;
    far.z = 3.0F;
    CHECK_FLOAT(beam_clip_near(&near, &far, 2.0F, 6.0F), 4.0F);
    CHECK_FLOAT(near.x, 3.0F);
    CHECK_FLOAT(near.y, 6.0F);
    near.x = 2.0F;
    near.z = far.z;
    CHECK_FLOAT(beam_clip_near(&near, &far, 2.0F, 6.0F), 2.0F);
    CHECK_FLOAT(near.x, 2.0F);
}

static void rays(Bool with_texture)
{
    NJS_POINT3 pos = {2.0F, 0.0F, -2.0F};
    struct angles ang = {0};
    Float width[2] = {2.0F, 4.0F};

    setup();
    _nj_near_clip_ = 1.0F;
    njTranslate(NULL, 0.0F, 0.0F, 10.0F);
    /* the ray goes along -z, turned about x and then y */
    ang.x = 0x4000;
    ang.y = 0;
    if (with_texture) {
        beam_draw_ray_textured(&pos, &ang, width, &texture, 4.0F);
    } else {
        beam_draw_ray(&pos, &ang, width, colors, 4.0F);
    }
    CHECK_INT(quads + textures, 1);
    CHECK_NEAR((quad[0].x + quad[1].x) / 2.0F, 322.5F, 0.01F);
    CHECK_NEAR((quad[2].x + quad[3].x) / 2.0F, 322.5F, 0.01F);
    CHECK_NEAR((quad[0].y + quad[1].y) / 2.0F, 240.0F, 0.01F);
    CHECK_NEAR((quad[2].y + quad[3].y) / 2.0F, 250.0F, 0.01F);
    ang.x = 0;
    ang.y = 0x4000;
    if (with_texture) {
        beam_draw_ray_textured(&pos, &ang, width, &texture, 4.0F);
    } else {
        beam_draw_ray(&pos, &ang, width, colors, 4.0F);
    }
    CHECK_NEAR((quad[2].x + quad[3].x) / 2.0F, 320.0F - 2.5F, 0.01F);
    CHECK_NEAR(quad[2].z, 0.125F, 0.0001F);
    CHECK_INT(_stack_size_, 1);
    pos.z = -20.0F; /* behind */
    quads = textures = 0;
    if (with_texture) {
        beam_draw_ray_textured(&pos, &ang, width, &texture, 4.0F);
    } else {
        beam_draw_ray(&pos, &ang, width, colors, 4.0F);
    }
    CHECK_INT(quads + textures, 0);
}

TEST(the_ray_draws)
{
    rays(FALSE);
    rays(TRUE);
}

static NJS_POINT3 foot = {0.0F, 0.0F, 20.0F};

static void beam_make(int time)
{
    struct beam_params params = {0,  {2.0F, 4.0F}, {0x11223344, 0x55667788},
                                 10, 8.0F,         2.0F};

    params.time = time;
    random_count = 4;
    randoms[0] = 100;
    randoms[1] = 200;
    randoms[2] = UNIT - 1; /* 8.99: 8 */
    randoms[3] = UNIT / 4; /* -4.5: -4 */
    beam_create(&foot, &params);
}

TEST(a_beam_is_made)
{
    setup();
    beam_make(5);
    CHECK_PTR(task.extra, &block);
    CHECK_PTR(task.step, beam_grow);
    CHECK_PTR(task.draw, beam_draw);
    CHECK_INT(block.unk_00, 0);
    CHECK_INT(block.unk_04, 0);
    CHECK_INT(block.timer, 5);
    CHECK_FLOAT(block.fade, 0.0F);
    CHECK_FLOAT(block.scale, 0.1F);
    CHECK_FLOAT(block.growth, 2.0F);
    CHECK_PTR(block.pos, &foot);
    CHECK_INT(block.ang.x, 200);
    CHECK_INT(block.ang.y, 400);
    CHECK_INT(block.speed.x, 0);
    CHECK_INT(block.speed.y, 0);
    CHECK_INT(block.accel.x, 8);
    CHECK_INT(block.accel.y, -4);
    CHECK_INT(block.max_speed, 10);
    CHECK_FLOAT(block.width[0], 2.0F);
    CHECK_FLOAT(block.width[1], 4.0F);
    CHECK_INT(block.color_foot, 0x11223344);
    CHECK_INT(block.color_tip, 0x55667788);
    CHECK_FLOAT(block.length, 8.0F);
    no_memory = TRUE;
    beam_make(5);
    CHECK_INT(destroys, 1);
    no_task = TRUE;
    beam_make(5);
    CHECK_INT(made, 2);
}

TEST(a_beam_grows_and_fades)
{
    int i;

    setup();
    beam_make(12);
    for (i = 1; i <= 11; i++) {
        task.step(&task);
        CHECK_PTR(task.step, beam_grow);
        CHECK_NEAR(block.fade, i < 10 ? 0.1F * (Float)i : 1.0F, 0.001F);
        CHECK_NEAR(block.scale, i < 4 ? 0.1F * (Float)(1 << i) : 1.0F, 0.001F);
        CHECK_INT(quads, i);
        CHECK_INT(block.speed.x, i == 1 ? 8 : 10);
        CHECK_INT(block.speed.y, i < 3 ? -4 * i : -10);
    }
    CHECK_INT(block.ang.x, 200 + 8 + 100);
    CHECK_INT(block.ang.y, 400 - 4 - 8 - 90);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    task.step(&task);
    CHECK_PTR(task.step, beam_fade);
    CHECK_INT(kills, 0);
    for (i = 1; kills == 0; i++) {
        CHECK(i < 15);
        task.step(&task);
        CHECK_NEAR(block.fade, i < 10 ? 1.0F - (0.1F * (Float)i) : 0.0F,
                   0.001F);
        CHECK_INT(quads, 12 + i);
    }
    CHECK(i == 11 || i == 12);
    CHECK_FLOAT(block.fade, 0.0F);
    CHECK(block.ang.x > 200 + 8 + 110);
}

TEST(a_beam_full_grown_and_one_just_gone)
{
    setup();
    beam_make(12);
    block.scale = 1.0F;
    block.growth = 0.5F;
    task.step(&task);
    CHECK_FLOAT(block.scale, 1.0F);
    block.fade = FADE_RATE;
    beam_fade(&task);
    CHECK_FLOAT(block.fade, 0.0F);
    CHECK_INT(kills, 1);
}

TEST(a_beam_draws_as_far_as_it_grew)
{
    setup();
    beam_make(12);
    block.ang.x = 0x4000;
    block.ang.y = 0;
    block.fade = 0.5F;
    block.scale = 0.25F;
    task.draw(&task);
    /* 2 up from its foot, 1 and 2 wide */
    check_corner(0, -0.5F, 0.0F, 0.05F, 0x11223344);
    check_corner(1, 0.5F, 0.0F, 0.05F, 0x11223344);
    check_corner(2, -1.0F, 2.0F, 0.05F, 0x55667788);
    check_corner(3, 1.0F, 2.0F, 0.05F, 0x55667788);
}
