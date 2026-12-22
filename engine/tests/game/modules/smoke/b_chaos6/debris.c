/* modules/b_chaos6/debris.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/debris.c"

#include "src/smoke/smoke.h"

TEST(chaos6_debris_scatter_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_debris_scatter(0, 1);
    smoke_frames(60);
}
