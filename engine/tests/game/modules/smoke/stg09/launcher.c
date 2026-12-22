/* modules/stg09/launcher.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/launcher.c"

#include "src/smoke/smoke.h"

TEST(launcher_step_runs)
{
    smoke_run(launcher_step, 60);
}
