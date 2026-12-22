/* modules/al_main/mood.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/mood.c"

#include "src/smoke/smoke.h"

TEST(fun_0c911680_runs)
{
    smoke_boot();
    fun_0c911680(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_hungry_runs)
{
    smoke_boot();
    alife_hungry(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c911ac0_runs)
{
    smoke_boot();
    fun_0c911ac0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c911c38_runs)
{
    smoke_boot();
    fun_0c911c38(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c911d5e_runs)
{
    smoke_boot();
    fun_0c911d5e(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c911e14_runs)
{
    fault_zeros = 1;
    smoke_boot();
    fun_0c911e14(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c911f40_runs)
{
    smoke_boot();
    fun_0c911f40(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c912040_runs)
{
    smoke_boot();
    fun_0c912040(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c912120_runs)
{
    fault_zeros = 1;
    smoke_boot();
    fun_0c912120(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c91221a_runs)
{
    smoke_boot();
    fun_0c91221a(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_sleepy_runs)
{
    smoke_boot();
    alife_sleepy(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9124c4_runs)
{
    smoke_boot();
    fun_0c9124c4(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c912600_runs)
{
    smoke_boot();
    fun_0c912600(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
