/* modules/shooting/gauge.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/gauge.c"

#include "src/smoke/smoke.h"

TEST(gauge_create_runs)
{
    smoke_boot();
    gauge_create(0, 0, 0);
    smoke_frames(60);
}

TEST(gauge_create_child_runs)
{
    smoke_boot();
    gauge_create_child(0, 0, 0, smoke_placed(smoke_idle));
    smoke_frames(60);
}
