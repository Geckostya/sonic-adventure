/* modules/stg09/tanemono.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/tanemono.c"

#include "src/smoke/smoke.h"

TEST(tanemono_step_runs)
{
    smoke_run(tanemono_step, 60);
}
