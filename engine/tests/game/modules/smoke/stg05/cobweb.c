/* modules/stg05/cobweb.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/cobweb.c"

#include "src/smoke/smoke.h"

TEST(cobweb_step_runs)
{
    smoke_run(cobweb_step, 60);
}
