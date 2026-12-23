/* modules/b_chaos2/blight.c: the light at his feet */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/blight.c"

#define STEP chaos2_blight_step
#define MATERIALS blight_materials
#define FIRST 33
#define FRAMES 15.0F
#define STEPS 45
#define LEAD 0
#include "modules/b_chaos2/cycled.h"

void draw_shape_motion(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION *shape, Float frame)
{
    CHECK_PTR(object, &blight_object);
    CHECK_PTR(motion, &blight_motion);
    CHECK_PTR(shape, &blight_shape);
    cycled_drawn(frame);
}

TEST(its_maker_sizes_it)
{
    begin();
    CHILD(0)->scl.x = 2.0F;
    CHILD(0)->scl.y = 3.0F;
    CHILD(0)->scl.z = 4.0F;
    STEP_CHILD(0);
    CHECK_AT(drawn.at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(drawn.corner, 12.0F, 23.0F, 34.0F);
}

TEST(a_mode_no_code_sets_holds_it)
{
    begin();
    STEP_CHILD(0);
    CHILD(0)->mode = 2;
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_INT(draws, 3);
    CHECK_NEAR(drawn.frame, 1.0F / 3.0F, 1e-5F);
    CHECK_INT(drawn.texture, 33);
}
