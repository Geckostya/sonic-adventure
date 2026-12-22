/* modules/b_chaos6/shockwave.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/shockwave.c"

#include "src/smoke/smoke.h"

TEST(chaos6_shockwave_create_runs)
{
    smoke_boot();
    chaos6_shockwave_create(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
