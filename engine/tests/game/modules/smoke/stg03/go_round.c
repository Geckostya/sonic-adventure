/* modules/stg03/go_round.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/go_round.c"

#include "src/smoke/smoke.h"

TEST(go_round_step_runs)
{
    fault_zeros = 1;
    smoke_run(go_round_step, 60);
}
