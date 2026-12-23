/* modules/b_chaos2/ripple.c: the ripple where the ball lands */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/ripple.c"

#define STEP chaos2_ripple_step
#define MATERIALS ripple_materials
#define FIRST 41
#define FRAMES 7.0F
#define STEPS 60
#define LEAD 0
#define KEEPS_COLOR
#include "modules/b_chaos2/cycled.h"

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &ripple_action);
    cycled_drawn(frame);
}

TEST(it_lies_just_over_its_maker)
{
    begin();
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_AT(drawn.at, 10.0F, 21.0F, 30.0F);
    CHECK_AT(drawn.corner, 11.0F, 22.0F, 31.0F);
}
