/* modules/minicart/dial.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/dial.c"

#include "src/smoke/smoke.h"

TEST(dial_step_runs)
{
    smoke_run(dial_step, 60);
}
