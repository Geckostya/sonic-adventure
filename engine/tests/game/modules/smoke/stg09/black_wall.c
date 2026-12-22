/* modules/stg09/black_wall.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/black_wall.c"

#include "src/smoke/smoke.h"

TEST(black_wall_step_runs)
{
    smoke_run(black_wall_step, 60);
}
