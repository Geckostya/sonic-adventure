/* modules/stg01/bobbing_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/bobbing_rock.c"

#include "src/smoke/smoke.h"

TEST(beach_bobbing_rock_step_runs)
{
    fault_zeros = 1;
    smoke_run(beach_bobbing_rock_step, 60);
}
