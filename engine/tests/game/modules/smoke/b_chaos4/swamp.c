/* modules/b_chaos4/swamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/swamp.c"

#include "src/smoke/smoke.h"

TEST(swamp_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    swamp_create();
    smoke_frames(60);
}

TEST(swamp_ripple_add_runs)
{
    smoke_boot();
    swamp_ripple_add((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(swamp_fade_runs)
{
    smoke_boot();
    swamp_fade(0);
    smoke_frames(60);
}

TEST(swamp_bottom_create_runs)
{
    smoke_boot();
    swamp_bottom_create();
    smoke_frames(60);
}
