/* modules/b_chaos6/sky.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): chaos6_sky_step */
#include "check.h"

#include "b_chaos6/sky.c"

#include "src/smoke/smoke.h"

TEST(chaos6_clouds_step_runs)
{
    smoke_run(chaos6_clouds_step, 60);
}
