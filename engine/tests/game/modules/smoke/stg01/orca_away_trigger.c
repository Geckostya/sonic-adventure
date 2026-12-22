/* modules/stg01/orca_away_trigger.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/orca_away_trigger.c"

#include "src/smoke/smoke.h"

TEST(orca_away_trigger_init_runs)
{
    smoke_run(orca_away_trigger_init, 60);
}
