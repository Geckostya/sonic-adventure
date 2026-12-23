/* modules/b_chaos4/pads.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/pads.c"

#include "src/smoke/smoke.h"

TEST(pads_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    pads_create();
    smoke_frames(60);
}
