/* modules/stg03/mirror.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/mirror.c"

#include "src/smoke/smoke.h"

TEST(twinkle_mirrors_clear_runs)
{
    smoke_boot();
    twinkle_mirrors_clear();
    smoke_frames(60);
}

TEST(twinkle_mirrors_add_runs)
{
    smoke_boot();
    twinkle_mirrors_add(1, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(twinkle_reflect_runs)
{
    smoke_boot();
    twinkle_reflect(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(twinkle_reflect_player_runs)
{
    smoke_boot();
    twinkle_reflect_player(smoke_placed(smoke_idle));
    smoke_frames(60);
}
