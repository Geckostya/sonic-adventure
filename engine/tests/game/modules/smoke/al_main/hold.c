/* modules/al_main/hold.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/hold.c"

#include "src/smoke/smoke.h"

TEST(alife_try_hold_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_try_hold(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_hold_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_hold(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
