/* modules/b_egm2/leg_pose.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/leg_pose.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_leg_copies_init_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_walker_leg_copies_init();
    smoke_frames(60);
}

TEST(egg_walker_leg_copies_draw_runs)
{
    fault_zeros = 1;
    smoke_run(egg_walker_leg_copies_draw, 60);
}

TEST(egg_walker_leg_pose_step_runs)
{
    smoke_boot();
    egg_walker_leg_pose_step();
    smoke_frames(60);
}

TEST(egg_walker_leg_shapes_lift_runs)
{
    smoke_boot();
    egg_walker_leg_shapes_lift(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(egg_walker_close_runs)
{
    fault_zeros = 1;
    smoke_run(egg_walker_close, 60);
}

TEST(egg_walker_legs_walk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_walker_legs_walk();
    smoke_frames(60);
}

TEST(egg_walker_legs_rest_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_walker_legs_rest();
    smoke_frames(60);
}

TEST(egg_walker_all_legs_blending_runs)
{
    smoke_boot();
    egg_walker_all_legs_blending();
    smoke_frames(60);
}
