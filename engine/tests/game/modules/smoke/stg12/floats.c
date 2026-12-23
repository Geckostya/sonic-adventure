/* modules/stg12/floats.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/floats.c"

#include "src/smoke/smoke.h"

TEST(shelter_floats_start_runs)
{
    smoke_boot();
    shelter_floats_start();
    smoke_frames(60);
}
