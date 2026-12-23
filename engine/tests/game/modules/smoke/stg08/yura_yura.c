/* modules/stg08/yura_yura.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/yura_yura.c"

#include "src/smoke/smoke.h"

TEST(yura_yura_step_runs)
{
    smoke_run(yura_yura_step, 60);
}
