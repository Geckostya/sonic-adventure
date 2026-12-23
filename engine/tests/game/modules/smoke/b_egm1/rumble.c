/* modules/b_egm1/rumble.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/rumble.c"

#include "src/smoke/smoke.h"

TEST(rumble_weak_runs)
{
    smoke_boot();
    rumble_weak();
    smoke_frames(60);
}

TEST(rumble_strong_runs)
{
    smoke_boot();
    rumble_strong();
    smoke_frames(60);
}
