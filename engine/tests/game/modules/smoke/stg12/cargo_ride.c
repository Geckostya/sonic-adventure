/* modules/stg12/cargo_ride.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_ride.c"

#include "src/smoke/smoke.h"

TEST(cargo_ride_start_runs)
{
    smoke_boot();
    cargo_ride_start();
    smoke_frames(60);
}
