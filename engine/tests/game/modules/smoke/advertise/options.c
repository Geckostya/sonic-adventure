/* modules/advertise/options.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/options.c"

#include "src/smoke/smoke.h"

TEST(options_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    options_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(options_destroy_runs)
{
    smoke_boot();
    options_destroy();
    smoke_frames(60);
}
