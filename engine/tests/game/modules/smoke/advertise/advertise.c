/* modules/advertise/advertise.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/advertise.c"

#include "src/smoke/smoke.h"

TEST(advertise_start_runs)
{
    smoke_boot();
    advertise_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(advertise_end_runs)
{
    smoke_boot();
    advertise_end((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(advertise_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    advertise_step((void *)&smoke_zeros);
    smoke_frames(60);
}
