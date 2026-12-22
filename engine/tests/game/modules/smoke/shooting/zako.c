/* modules/shooting/zako.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/zako.c"

#include "src/smoke/smoke.h"

TEST(zako1_step_runs)
{
    smoke_run(zako1_step, 60);
}
