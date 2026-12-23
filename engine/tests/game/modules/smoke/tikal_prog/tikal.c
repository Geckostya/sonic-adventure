/* modules/tikal_prog/tikal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "tikal_prog/tikal.c"

#include "src/smoke/smoke.h"

TEST(tikal_player_step_runs)
{
    fault_zeros = 1;
    smoke_run(tikal_player_step, 60);
}
