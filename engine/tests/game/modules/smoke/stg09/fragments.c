/* modules/stg09/fragments.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/fragments.c"

#include "src/smoke/smoke.h"

TEST(casino_knock_player_back_runs)
{
    smoke_boot();
    casino_knock_player_back(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(casino_knock_player_back_slow_runs)
{
    smoke_boot();
    casino_knock_player_back_slow(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(fragments_scatter_runs)
{
    smoke_boot();
    fragments_scatter((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
