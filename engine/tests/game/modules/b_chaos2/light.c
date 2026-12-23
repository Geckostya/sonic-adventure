/* modules/b_chaos2/light.c: the light where he bursts */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/light.c"

#define STEP chaos2_light_step
#define MATERIALS light_materials
#define FIRST 25
#define FRAMES 15.0F
#define STEPS 90
#define LEAD 1 /* its first step shows its first frame */
#include "modules/b_chaos2/cycled.h"

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &light_action);
    cycled_drawn(frame);
}

TEST(it_stays_where_he_burst)
{
    begin();
    STEP_CHILD(0);
    CHECK_AT(drawn.at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(drawn.corner, 11.0F, 21.0F, 31.0F);
}
