/* modules/stg02/rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/rock.c"

#include "src/smoke/smoke.h"

TEST(windy_rock_step_runs)
{
    smoke_run(windy_rock_step, 60);
}
