/* modules/stg01/footprints.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/footprints.c"

#include "src/smoke/smoke.h"

TEST(footprints_start_runs)
{
    smoke_run(footprints_start, 60);
}
