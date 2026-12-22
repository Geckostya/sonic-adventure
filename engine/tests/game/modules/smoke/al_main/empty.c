/* modules/al_main/empty.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/empty.c"

#include "src/smoke/smoke.h"

TEST(fun_0c90ca20_runs)
{
    smoke_boot();
    fun_0c90ca20(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(fun_0c90ca24_runs)
{
    smoke_boot();
    fun_0c90ca24(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(fun_0c90ca28_runs)
{
    smoke_boot();
    fun_0c90ca28(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
