/* modules/stg09/table_lamps.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/table_lamps.c"

#include "src/smoke/smoke.h"

TEST(table_lamps_step_runs)
{
    smoke_run(table_lamps_step, 60);
}
