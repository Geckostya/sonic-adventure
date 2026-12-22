/* src/object/placement.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/placement.c"

#include "src/smoke/smoke.h"

TEST(placement_forget_reaches_runs)
{
    smoke_boot();
    placement_forget_reaches();
    smoke_frames(60);
}

TEST(placement_manager_step_runs)
{
    fault_zeros = 1;
    smoke_run(placement_manager_step, 60);
}

TEST(placement_reset_runs)
{
    smoke_boot();
    placement_reset();
    smoke_frames(60);
}

TEST(placement_change_act_runs)
{
    smoke_boot();
    placement_change_act(0);
    smoke_frames(60);
}

TEST(placement_far_from_camera_runs)
{
    smoke_boot();
    placement_far_from_camera(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(placement_far_from_camera_by_runs)
{
    smoke_boot();
    placement_far_from_camera_by(smoke_placed(smoke_idle), 1.0F);
    smoke_frames(60);
}

TEST(placement_try_leave_runs)
{
    smoke_boot();
    placement_try_leave(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(placement_try_leave_by_runs)
{
    smoke_boot();
    placement_try_leave_by(smoke_placed(smoke_idle), 1.0F);
    smoke_frames(60);
}

TEST(placement_try_leave_saving_runs)
{
    smoke_boot();
    placement_try_leave_saving(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(placement_try_leave_saving_by_runs)
{
    smoke_boot();
    placement_try_leave_saving_by(smoke_placed(smoke_idle), 1.0F);
    smoke_frames(60);
}

TEST(placement_set_used_runs)
{
    smoke_run(placement_set_used, 60);
}

TEST(placement_keep_runs)
{
    smoke_run(placement_keep, 60);
}

TEST(placement_used_runs)
{
    smoke_boot();
    placement_used(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(placement_hold_runs)
{
    smoke_run(placement_hold, 60);
}

TEST(placement_held_runs)
{
    smoke_boot();
    placement_held(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(placement_stop_runs)
{
    smoke_run(placement_stop, 60);
}

TEST(placement_kill_runs)
{
    smoke_run(placement_kill, 60);
}

TEST(placement_get_kind_runs)
{
    smoke_boot();
    placement_get_kind(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(placement_set_state_runs)
{
    smoke_boot();
    placement_set_state(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(placement_get_state_runs)
{
    smoke_boot();
    placement_get_state(smoke_placed(smoke_idle));
    smoke_frames(60);
}
