/* modules/stg05/puff.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/puff.c"

#include "src/smoke/smoke.h"

TEST(mountain_puff_init_runs)
{
    smoke_boot();
    mountain_puff_init();
    smoke_frames(60);
}

TEST(mountain_puff_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mountain_puff_create(0, (void *)smoke_noop);
    smoke_frames(60);
}

TEST(mountain_puff_frames_runs)
{
    smoke_boot();
    mountain_puff_frames();
    smoke_frames(60);
}
