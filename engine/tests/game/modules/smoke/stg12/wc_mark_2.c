/* modules/stg12/wc_mark_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/wc_mark_2.c"

#include "src/smoke/smoke.h"

TEST(wc_mark_2_step_runs)
{
    smoke_run(wc_mark_2_step, 60);
}
