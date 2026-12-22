/* modules/al_race/fade.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/fade.c"

#include "src/smoke/smoke.h"

TEST(race_fade_in_runs)
{
    smoke_boot();
    race_fade_in(1);
    smoke_frames(60);
}

TEST(race_fade_out_runs)
{
    smoke_boot();
    race_fade_out(1);
    smoke_frames(60);
}

TEST(race_fade_create_runs)
{
    smoke_boot();
    race_fade_create();
    smoke_frames(60);
}
