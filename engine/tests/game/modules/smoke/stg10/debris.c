/* modules/stg10/debris.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/debris.c"

#include "src/smoke/smoke.h"

TEST(debris_pick_chip_runs)
{
    smoke_boot();
    debris_pick_chip(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_draw_chip_runs)
{
    smoke_boot();
    debris_draw_chip(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(debris_fall_runs)
{
    smoke_boot();
    debris_fall(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_drag_runs)
{
    fault_zeros = 1;
    smoke_boot();
    debris_drag(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_move_runs)
{
    fault_zeros = 1;
    smoke_boot();
    debris_move(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_bounce_runs)
{
    fault_zeros = 1;
    smoke_boot();
    debris_bounce(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_push_runs)
{
    smoke_boot();
    debris_push((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_land_runs)
{
    smoke_boot();
    debris_land(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_set_weight_runs)
{
    smoke_boot();
    debris_set_weight((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(debris_set_body_runs)
{
    smoke_boot();
    debris_set_body(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debris_get_body_runs)
{
    smoke_boot();
    debris_get_body(smoke_placed(smoke_idle));
    smoke_frames(60);
}
