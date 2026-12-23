/* modules/adv00/twinkle_handrail.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/twinkle_handrail.c"

#include "src/smoke/smoke.h"

TEST(twinkle_handrail_init_runs)
{
    smoke_run(twinkle_handrail_init, 60);
}
