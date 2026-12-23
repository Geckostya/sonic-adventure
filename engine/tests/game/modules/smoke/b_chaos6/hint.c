/* modules/b_chaos6/hint.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/hint.c"

#include "src/smoke/smoke.h"

TEST(chaos6_hint_step_runs)
{
    smoke_run(chaos6_hint_step, 60);
}
