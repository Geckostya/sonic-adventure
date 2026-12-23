/* modules/b_chaos2/table.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/table.c"

#include "src/smoke/smoke.h"

TEST(chaos2_table_step_runs)
{
    smoke_run(chaos2_table_step, 60);
}
