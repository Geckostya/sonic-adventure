/* modules/al_main/sleep.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/sleep.c"

#include "src/smoke/smoke.h"

TEST(alife_sleep_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_sleep(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
