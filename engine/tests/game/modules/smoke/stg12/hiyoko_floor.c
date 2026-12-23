/* modules/stg12/hiyoko_floor.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/hiyoko_floor.c"

#include "src/smoke/smoke.h"

TEST(hiyoko_floor_start_runs)
{
    smoke_run(hiyoko_floor_start, 60);
}
