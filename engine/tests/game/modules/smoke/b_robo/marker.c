/* modules/b_robo/marker.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/marker.c"

#include "src/smoke/smoke.h"

TEST(erobo_marker_get_lock_runs)
{
    smoke_boot();
    erobo_marker_get_lock((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_marker_wind_up_runs)
{
    smoke_boot();
    erobo_marker_wind_up();
    smoke_frames(60);
}

TEST(erobo_marker_lose_runs)
{
    smoke_boot();
    erobo_marker_lose();
    smoke_frames(60);
}

TEST(erobo_marker_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_marker_create();
    smoke_frames(60);
}
