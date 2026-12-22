/* src/object/savepoint.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/savepoint.c"

#include "src/smoke/smoke.h"

TEST(restart_clear_runs)
{
    smoke_boot();
    restart_clear();
    smoke_frames(60);
}

TEST(restart_keep_this_act_runs)
{
    smoke_boot();
    restart_keep_this_act();
    smoke_frames(60);
}

TEST(restart_restore_runs)
{
    smoke_boot();
    restart_restore((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(restart_save_runs)
{
    smoke_boot();
    restart_save((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(savepoint_step_runs)
{
    smoke_run(savepoint_step, 60);
}
