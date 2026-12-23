/* modules/sboard/act.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/act.c"

#include "src/smoke/smoke.h"

TEST(act_parent_create_runs)
{
    smoke_boot();
    act_parent_create();
    smoke_frames(60);
}

TEST(act_parent_kill_runs)
{
    smoke_boot();
    act_parent_kill();
    smoke_frames(60);
}

TEST(act_parent_destroy_runs)
{
    smoke_boot();
    act_parent_destroy();
    smoke_frames(60);
}

TEST(act_task_create_runs)
{
    smoke_boot();
    act_task_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
