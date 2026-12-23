/* modules/b_chaos4/sickle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/sickle.c"

#include "src/smoke/smoke.h"

TEST(chaos4_sickle_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos4_sickle(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
