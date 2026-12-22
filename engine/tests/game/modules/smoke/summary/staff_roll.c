/* modules/summary/staff_roll.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/staff_roll.c"

#include "src/smoke/smoke.h"

TEST(staff_roll_start_runs)
{
    smoke_boot();
    staff_roll_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(staff_roll_end_runs)
{
    smoke_boot();
    staff_roll_end((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(staff_roll_step_runs)
{
    smoke_boot();
    staff_roll_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(stills_fade_out_runs)
{
    smoke_boot();
    stills_fade_out(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(fun_8c902bb0_runs)
{
    smoke_boot();
    fun_8c902bb0();
    smoke_frames(60);
}
