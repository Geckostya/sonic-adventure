/* modules/al_main/cam_colli.c: a sphere that keeps the garden's camera out */
#include "check.h"

#include "al_main/cam_colli.c"

#include "src/object/objects.h"

NJS_POINT3 garden_camera_pos;
Sint16 edit_mode;
static Float material;

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material = alpha;
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    CHECK_PTR(object, &marker_object);
    CHECK_FLOAT(material, 0.03F);
    note_draw(object);
}

/* the camera x, y, z from a keep-out of size 5, which reaches 20 */
static void step(Float x, Float y, Float z)
{
    world_begin();
    SELF->work->scl.x = 5.0F;
    place(&garden_camera_pos, 10.0F + x, 20.0F + y, 30.0F + z);
    cam_colli_step(SELF);
}

TEST(the_deeper_the_camera_the_harder_the_push)
{
    step(0.0F, 20.0F, 0.0F);
    CHECK_VEC(garden_camera_pos, 10.0F, 40.0F, 30.0F, 0.0F);
    step(0.0F, 19.0F, 0.0F);
    CHECK_VEC(garden_camera_pos, 10.0F, 39.85F, 30.0F, 1e-4F);
    step(-6.0F, 0.0F, 8.0F);
    CHECK_VEC(garden_camera_pos, 4.0F - 0.6F * 7.6F, 20.0F, 38.0F + 0.8F * 7.6F,
              1e-4F);
}

/* the way out of the center is along z, but only a tenth as long */
TEST(a_camera_at_the_center_creeps_out)
{
    step(0.0F, 0.0F, 0.0F);
    CHECK_VEC(garden_camera_pos, 10.0F, 20.0F, 31.51F, 1e-4F);
}

TEST(it_shows_only_to_the_editor)
{
    edit_mode = 0;
    step(0.0F, 0.0F, 0.0F);
    CHECK_INT(draws, 0);
    edit_mode = 1;
    step(0.0F, 0.0F, 0.0F);
    CHECK_INT(draws, 1);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 2.0F, 0.0F, 0.0F, 1e-6F);
    CHECK_FLOAT(material, 0.0F);
    CHECK_POPPED();
}
