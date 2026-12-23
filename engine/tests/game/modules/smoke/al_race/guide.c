/* modules/al_race/guide.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/guide.c"

#include "src/smoke/smoke.h"

TEST(race_guide_racers_runs)
{
    smoke_boot();
    race_guide_racers((void *)&smoke_zeros);
    smoke_frames(60);
}
