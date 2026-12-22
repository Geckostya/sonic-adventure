/* modules/adv02/lock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/lock.c"

#include "src/smoke/smoke.h"

TEST(lock_step_runs)
{
    smoke_run(lock_step, 60);
}

TEST(lock_set_flag_runs)
{
    smoke_boot();
    lock_set_flag(0, 0);
    smoke_frames(60);
}

TEST(lock_flag_runs)
{
    smoke_boot();
    lock_flag(0);
    smoke_frames(60);
}
