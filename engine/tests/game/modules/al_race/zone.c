/* modules/al_race/zone.c: a sphere a racing Chao touches */
#include "check.h"

#include "al_race/zone.c"

#include "things.h"

void collision_draw(struct collision_work *collision)
{
    CHECK_PTR(collision, WORK->collision);
    say("shape;");
}

TEST(a_zone_is_as_wide_as_its_scale)
{
    static struct collision_shape shape;

    world_begin();
    WORK->scl.x = 7.0F;
    zone_init(SELF);
    CHECK_FLOAT(zone_shapes[0].radius, 7.0F);
    CHECK(zone_shapes[0].flags & SHAPE_IGNORE_PLAYERS);
    WORK->collision->shapes = &shape;
    zone_step(SELF);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(shape.radius, 0.0F);
    CHECK_LOG("%s", "");
    /* in the editor it follows the scale, and touches nothing */
    editing = TRUE;
    edit_mode = 1;
    WORK->scl.x = 9.0F;
    zone_step(SELF);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(shape.radius, 9.0F);
    CHECK_LOG("shape;");
    frame_step = 1;
    zone_step(SELF);
    CHECK_LOG("%s", "");
    zone_destroy(SELF);
}
