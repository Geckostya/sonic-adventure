/* modules/stg01/bed.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/bed.c"

#include "src/smoke/smoke.h"

TEST(beach_bed_init_runs)
{
    smoke_run(beach_bed_init, 60);
}
