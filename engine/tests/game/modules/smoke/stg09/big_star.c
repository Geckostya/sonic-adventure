/* modules/stg09/big_star.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/big_star.c"

#include "src/smoke/smoke.h"

TEST(big_star_step_runs)
{
    smoke_run(big_star_step, 60);
}
