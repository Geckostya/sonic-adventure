/* modules/al_main/follow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/follow.c"

#include "src/smoke/smoke.h"

TEST(fun_0c913280_runs)
{
    smoke_boot();
    fun_0c913280(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9134c0_runs)
{
    smoke_boot();
    fun_0c9134c0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9136e0_runs)
{
    smoke_boot();
    fun_0c9136e0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
