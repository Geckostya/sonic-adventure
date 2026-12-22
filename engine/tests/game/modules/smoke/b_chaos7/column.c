/* modules/b_chaos7/column.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/column.c"

#include "src/smoke/smoke.h"

TEST(chaos7_column_step_runs)
{
    smoke_run(chaos7_column_step, 60);
}
