/* modules/shooting/renzako.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/renzako.c"

#include "src/smoke/smoke.h"

TEST(renzako_step_runs)
{
    smoke_run(renzako_step, 60);
}
