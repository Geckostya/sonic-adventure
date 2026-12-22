/* src/player/e102_sphere.c: the sphere a piercing shot leaves */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/e102_sphere.c"

static NJS_MATRIX stack[4];
static struct task task;
static struct task_work work;
static struct collision_work collision;
static struct collision_shape shape;
static int inits, registers, kills, draws, textures;
static NJS_POINT3 at, across;

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, &e102_sphere_shape);
    CHECK_INT(kind, COLLISION_ATTACK);
    CHECK_INT(count, 1);
    shape = *shapes;
    collision.shapes = &shape;
    of->work->collision = &collision;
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

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &e102_sphere_texlist);
    textures++;
    return 1;
}

void draw_model(NJS_MODEL *model)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};

    CHECK_PTR(model, &e102_sphere_model);
    njCalcPoint(NULL, &zero, &at);
    njCalcVector(NULL, &x, &across);
    draws++;
}

static void setup(void)
{
    njInitMatrix(stack, 4, 0);
    e102_sphere_model.mats = &e102_sphere_material;
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = e102_sphere_step;
}

static void step(int times)
{
    while (times-- > 0) {
        e102_sphere_step(&task);
    }
}

TEST(the_mesh_is_a_unit_sphere)
{
    int band, pair, i;

    e102_sphere_build();
    for (band = 0; band < BANDS; band++) {
        for (pair = 0; pair < PAIRS; pair++) {
            for (i = 0; i < 2; i++) {
                NJS_POINT3 *point =
                    &e102_sphere_points[(((band * PAIRS) + pair) * 2) + i];
                Angle down = (band + i) * 0x1000, round = pair * 0x2000;

                CHECK_NEAR(point->x, njSin(down) * njCos(round), 0.001F);
                CHECK_NEAR(point->y, njCos(down), 0.001F);
                CHECK_NEAR(point->z, njSin(down) * njSin(round), 0.001F);
            }
        }
    }
}

TEST(each_strip_closes_on_its_first_pair)
{
    int band, i;

    e102_sphere_build();
    for (band = 0; band < BANDS; band++) {
        Sint16 *strip = &e102_sphere_strips[band * (1 + STRIP_POINTS)];

        CHECK_INT(strip[0], 18);
        for (i = 0; i < 16; i++) {
            CHECK_INT(strip[1 + i], (band * 16) + i);
        }
        CHECK_INT(strip[17], band * 16);
        CHECK_INT(strip[18], (band * 16) + 1);
    }
}

TEST(the_mesh_is_built_once)
{
    e102_sphere_build();
    e102_sphere_points[3].x = 77.0F;
    e102_sphere_build();
    CHECK_FLOAT(e102_sphere_points[3].x, 77.0F);
}

TEST(the_texture_wraps_each_band_and_climbs_as_it_goes)
{
    int band, pair;

    e102_sphere_scroll(5);
    for (band = 0; band < BANDS; band++) {
        for (pair = 0; pair < PAIRS + 1; pair++) {
            Sint16 *uv = &e102_sphere_uvs[((band * 9) + pair) * 4];

            CHECK_INT(uv[0], pair * 64);
            CHECK_INT(uv[1], 5 + (((band * 9) + pair) * 64));
            CHECK_INT(uv[2], pair * 64);
            CHECK_INT(uv[3], uv[1] + 63);
        }
    }
}

TEST(closing_drops_each_bands_top_edge_onto_its_bottom)
{
    int i;

    e102_sphere_build();
    e102_sphere_close(0.0F);
    for (i = 0; i < BANDS * PAIRS; i++) {
        CHECK_NEAR(e102_sphere_points[i * 2].x,
                   e102_sphere_points[(i * 2) + 1].x, 0.001F);
        CHECK_NEAR(e102_sphere_points[i * 2].y,
                   e102_sphere_points[(i * 2) + 1].y, 0.001F);
        CHECK_NEAR(e102_sphere_points[i * 2].z,
                   e102_sphere_points[(i * 2) + 1].z, 0.001F);
    }
    e102_sphere_close(0.5F);
    CHECK_NEAR(e102_sphere_points[0].x, njSin(0x1000) * 0.5F, 0.001F);
    CHECK_NEAR(e102_sphere_points[0].y, (1.0F + njCos(0x1000)) * 0.5F, 0.001F);
    e102_sphere_close(1.0F);
    CHECK_NEAR(e102_sphere_points[0].y, 1.0F, 0.001F);
    CHECK_NEAR(e102_sphere_points[18].z, njSin(0x1000) * njSin(0x2000), 0.001F);
}

TEST(a_sphere_starts_at_2_and_draws_at_once)
{
    setup();
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    work.ang.y = 0x4000;
    step(1);
    CHECK_INT(inits, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(at.x, 1.0F);
    CHECK_FLOAT(at.y, 2.0F);
    CHECK_FLOAT(at.z, 3.0F);
    CHECK_NEAR(across.x, 0.0F, 0.001F);
    CHECK_NEAR(across.z, -2.0F, 0.001F);
    CHECK_INT(e102_sphere_material.diffuse.argb.a, 255);
    CHECK_INT(_stack_size_, 1);
    CHECK(task.draw != NULL);
    task.draw(&task);
    CHECK_INT(draws, 2);
}

TEST(a_sphere_grows_to_20_and_no_further)
{
    Float last;
    int i;

    setup();
    step(2);
    CHECK_NEAR(work.scl.x, 2.0F + (5.1F * 0.8F), 0.001F);
    CHECK_NEAR(shape.radius, work.scl.x * 0.8F, 0.001F);
    CHECK_INT(VARS(&work)->scroll, 10);
    for (i = 0; i < 40; i++) {
        last = work.scl.x;
        step(1);
        CHECK(work.scl.x >= last && work.scl.x <= 20.0F);
    }
    CHECK_FLOAT(work.scl.x, 20.0F);
    CHECK_FLOAT(shape.radius, 16.0F);
}

TEST(a_sphere_stops_hitting_halfway_and_then_fades)
{
    setup();
    step(30);
    CHECK_INT(TASK_TIMER(&work), 31);
    CHECK_INT(shape.flags & SHAPE_OFF, 0);
    step(1);
    CHECK_INT(shape.flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_FLOAT(work.scl.z, 1.0F);
    step(1);
    CHECK_NEAR(work.scl.z, 0.967F, 0.0001F);
    CHECK_INT(e102_sphere_material.diffuse.argb.a, 246);
    step(28);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_NEAR(work.scl.z, 1.0F - (29 * 0.033F), 0.0001F);
    CHECK_INT(work.mode, SPHERE_GROW);
    step(1);
    CHECK_INT(work.mode, SPHERE_KILL);
    CHECK_INT(kills, 0);
    CHECK_INT(draws, 61);
    step(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 61);
    CHECK_INT(registers, 61);
}
