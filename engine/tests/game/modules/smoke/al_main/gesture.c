/* modules/al_main/gesture.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/gesture.c"

#include "src/smoke/smoke.h"

TEST(fun_0c914380_runs)
{
    smoke_boot();
    fun_0c914380(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9145a0_runs)
{
    smoke_boot();
    fun_0c9145a0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
