/* modules/shooting/rocket.c: a rocket in the tornado's way */
#include "check.h"

#include "shooting/rocket.c"

#include "src/object/objects.h"

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_PTR(pos, &WORK->pos);
    say("bomb %g;", scale);
}

static void step(int count)
{
    while (count--) {
        shooting_rocket_step(SELF);
    }
}

TEST(it_waits_for_a_touch)
{
    world_begin();
    memset(&WORK->ang, 0, sizeof WORK->ang);
    step(1);
    CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
    CHECK_INT(registers, 0);
    step(10);
    CHECK_INT(registers, 10);
    CHECK_INT(draws, 11);
    CHECK_PTR(drawn[0].what, &shooting_rocket_object);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_LOG("%s", "");
    WORK->flags = COLLISION_TOUCHING;
    step(1);
    CHECK_LOG("bomb 2;");
    CHECK_INT(registers, 10);
    WORK->flags = 0;
    step(1);
    CHECK_LOG("destroy;");
    CHECK_INT(draws, 13);
    SELF->destructor(SELF);
    CHECK_LOG("%s", "");
}

TEST(a_touch_that_stays_blows_it_again)
{
    world_begin();
    WORK->flags = COLLISION_TOUCHING;
    step(3);
    CHECK_LOG("bomb 2;bomb 2;bomb 2;");
}

TEST(it_turns_about_z_then_x_then_y)
{
    world_begin();
    step(1);
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 0x4000;
    draws = 0;
    SELF->draw(SELF);
    CHECK_VEC(drawn[0].x, -1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-5F);
    CHECK_POPPED();
}
