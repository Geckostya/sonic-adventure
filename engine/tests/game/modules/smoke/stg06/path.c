/* modules/stg06/path.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/path.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_path_join_step_runs)
{
    fault_zeros = 1;
    smoke_run(sky_deck_path_join_step, 60);
}
