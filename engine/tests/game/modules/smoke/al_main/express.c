/* modules/al_main/express.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/express.c"

#include "src/smoke/smoke.h"

TEST(alife_mark_favorite_runs)
{
    smoke_boot();
    alife_mark_favorite(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c912ba0_runs)
{
    smoke_boot();
    fun_0c912ba0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c912ca8_runs)
{
    smoke_boot();
    fun_0c912ca8(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c912daa_runs)
{
    smoke_boot();
    fun_0c912daa(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9130c6_runs)
{
    smoke_boot();
    fun_0c9130c6(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
