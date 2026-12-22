/* modules/advertise/emblems.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/emblems.c"

#include "src/smoke/smoke.h"

TEST(emblems_won_runs)
{
    smoke_boot();
    emblems_won();
    smoke_frames(60);
}

TEST(emblem_won_runs)
{
    smoke_boot();
    emblem_won(0, 0, 0);
    smoke_frames(60);
}
