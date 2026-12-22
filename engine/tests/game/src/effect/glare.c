/* src/effect/glare.c: the glow of a light that shines toward the camera */
#include "check.h"

#include "effect/glare.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static struct task_work camera;
static NJS_POINT3 at;
static NJS_VECTOR up;
static Float material[4], shown[4];
static int source_now, destination_now, draws, fog;

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material[0] = a;
    material[1] = r;
    material[2] = g;
    material[3] = b;
}

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void njFogEnable(void)
{
    fog++;
}

void njFogDisable(void)
{
    fog--;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR unit = {0.0F, 1.0F, 0.0F};

    CHECK_PTR(sprite, &glare_sprite);
    CHECK_INT(n, 0);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_INT(fog, -1);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    memcpy(shown, material, sizeof shown);
    njCalcPoint(NULL, &zero, &at);
    njCalcVector(NULL, &unit, &up);
    draws++;
}

/* a glare so far from the camera, and where it shows from there */
static void glare_above(Float x, Float y, Float z, Float dx, Float dz)
{
    NJS_POINT3 pos;
    NJS_VECTOR dir = {0.0F, 0.0F, 0.0F};
    NJS_ARGB color = {0.5F, 0.6F, 0.7F, 0.8F};

    pos.x = 7.0F + x;
    pos.y = 2.0F + y;
    pos.z = 13.0F + z;
    dir.x = dx;
    dir.z = dz;
    camera_work = &camera;
    camera.pos.x = 7.0F;
    camera.pos.y = 2.0F;
    camera.pos.z = 13.0F;
    fog = draws = 0;
    njInitMatrix(stack, 8, 0);
    glare_draw(&pos, &dir, 2.0F, &color);
    CHECK_INT(draws, 1);
    CHECK_INT(fog, 0);
    CHECK_INT(_stack_size_, 1);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[1], 0.0F);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_FLOAT(shown[1], 0.6F);
    CHECK_FLOAT(shown[2], 0.7F);
    CHECK_FLOAT(shown[3], 0.8F);
    at.x -= 7.0F;
    at.z -= 13.0F;
}

static void glare(Float x, Float z, Float dx, Float dz)
{
    glare_above(x, 0.0F, z, dx, dz);
}

TEST(a_glare_above_the_camera)
{
    glare_above(0.0F, 75.0F, -100.0F, 0.0F, 1.0F);
    CHECK_NEAR(shown[0], 1.05F, 0.001F);
    CHECK_NEAR(at.y, 77.0F - 15.78F, 0.01F);
    CHECK_NEAR(at.z, -100.0F + 21.04F, 0.01F);
    /* right overhead is not ahead */
    glare_above(0.0F, 50.0F, 0.0F, 0.0F, 1.0F);
    CHECK_FLOAT(shown[0], 0.0F);
    CHECK_FLOAT(up.y, 0.0F);
}

TEST(a_glare_by_the_way_it_shines)
{
    /* right at the camera: (1 / 0.4 - 0.4) of half */
    glare(0.0F, -100.0F, 0.0F, 1.0F);
    CHECK_NEAR(shown[0], 1.05F, 0.001F);
    CHECK_NEAR(up.y, 3.15F, 0.001F);
    CHECK_NEAR(at.z, -100.0F + (2.0F * 13.15F), 0.01F);
    CHECK_NEAR(at.y, 2.0F, 0.001F);
    /* askew: 0.64 / 0.76 - 0.4 */
    glare(0.0F, -100.0F, 0.6F, 0.8F);
    CHECK_NEAR(shown[0], 0.22105F, 0.001F);
    /* across: 0 / 1.4 - 0.4, below 0 */
    glare(0.0F, -100.0F, 1.0F, 0.0F);
    CHECK_NEAR(shown[0], -0.2F, 0.001F);
    /* away, and behind the camera */
    glare(0.0F, -100.0F, 0.0F, -1.0F);
    CHECK_FLOAT(shown[0], 0.0F);
    CHECK_NEAR(at.z, -80.0F, 0.01F);
    CHECK_FLOAT(up.y, 0.0F);
    glare(0.0F, 100.0F, 0.0F, 1.0F);
    CHECK_FLOAT(shown[0], 0.0F);
}

TEST(a_glare_turns_with_the_camera)
{
    camera.ang.y = 0x4000;
    glare(-100.0F, 0.0F, 1.0F, 0.0F);
    CHECK_NEAR(shown[0], 1.05F, 0.001F);
    CHECK_NEAR(at.x, -73.7F, 0.01F);
    camera.ang.x = 0x4000;
    glare(-100.0F, 0.0F, 1.0F, 0.0F);
    CHECK_NEAR(up.x, 3.15F, 0.001F);
    CHECK_NEAR(up.y, 0.0F, 0.001F);
}
