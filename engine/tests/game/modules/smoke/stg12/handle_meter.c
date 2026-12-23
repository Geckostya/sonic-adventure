/* modules/stg12/handle_meter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/handle_meter.c"

#include "src/smoke/smoke.h"

void handle_get_turns(int key, int *right, int *left) { *right = 1; *left = key & 3; }

TEST(handle_meter_step_runs)
{
    smoke_run(handle_meter_step, 60);
}
