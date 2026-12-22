/* modules/b_egm1/viewer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/viewer.c"

#include "src/smoke/smoke.h"

TEST(viewer_boss_kill_runs)
{
    fault_zeros = 1;
    smoke_boot();
    viewer_boss_kill();
    smoke_frames(60);
}

TEST(viewer_boss_set_action_runs)
{
    fault_zeros = 1;
    smoke_boot();
    viewer_boss_set_action(0);
    smoke_frames(60);
}

TEST(viewer_boss_get_action_runs)
{
    fault_zeros = 1;
    smoke_boot();
    viewer_boss_get_action();
    smoke_frames(60);
}

TEST(viewer_set_jets_mode_runs)
{
    smoke_boot();
    viewer_set_jets_mode(0);
    smoke_frames(60);
}

TEST(viewer_jets_done_steps_runs)
{
    smoke_boot();
    viewer_jets_done_steps();
    smoke_frames(60);
}

TEST(viewer_boss_work_runs)
{
    fault_zeros = 1;
    smoke_boot();
    viewer_boss_work();
    smoke_frames(60);
}

TEST(egg_hornet_viewer_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_viewer_create();
    smoke_frames(60);
}
