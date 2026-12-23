/* modules/b_e101_r/trail.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/trail.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_trails_reset_runs)
{
    smoke_run(e101_mk2_trails_reset, 60);
}

TEST(e101_mk2_trail_add_runs)
{
    smoke_boot();
    e101_mk2_trail_add((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(e101_mk2_trail_grow_runs)
{
    smoke_boot();
    e101_mk2_trail_grow((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_mk2_trail_draw_runs)
{
    smoke_boot();
    e101_mk2_trail_draw((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(e101_mk2_poses_reset_runs)
{
    smoke_run(e101_mk2_poses_reset, 60);
}

TEST(e101_mk2_pose_add_runs)
{
    smoke_run(e101_mk2_pose_add, 60);
}

TEST(e101_mk2_pose_add_warping_runs)
{
    smoke_run(e101_mk2_pose_add_warping, 60);
}

TEST(e101_mk2_blur_draw_runs)
{
    smoke_boot();
    e101_mk2_blur_draw((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_mk2_afterimage_create_runs)
{
    smoke_boot();
    e101_mk2_afterimage_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
