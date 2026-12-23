/* modules/adv02/big_bed.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/big_bed.c"

#include "src/smoke/smoke.h"

TEST(big_bed_step_runs)
{
    smoke_run(big_bed_step, 60);
}
