/* src/draw/action_link.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/action_link.c"

#include "src/smoke/smoke.h"

TEST(draw_action_link_runs)
{
    fault_zeros = 1;
    smoke_boot();
    draw_action_link((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(draw_motion_link_runs)
{
    smoke_boot();
    draw_motion_link((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(draw_shape_motion_link_runs)
{
    smoke_boot();
    draw_shape_motion_link((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
