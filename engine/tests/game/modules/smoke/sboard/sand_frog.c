/* modules/sboard/sand_frog.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sand_frog.c"

#include "src/smoke/smoke.h"

TEST(sand_frog_step_runs)
{
    smoke_run(sand_frog_step, 60);
}
