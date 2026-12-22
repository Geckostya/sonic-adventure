/* modules/stg01/bridge.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/bridge.c"

#include "src/smoke/smoke.h"

TEST(beach_bridge_create_runs)
{
    smoke_boot();
    beach_bridge_create();
    smoke_frames(60);
}

TEST(beach_bridge_remove_runs)
{
    smoke_boot();
    beach_bridge_remove();
    smoke_frames(60);
}
