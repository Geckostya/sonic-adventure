/* modules/stg09/idea.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/idea.c"

#include "src/smoke/smoke.h"

TEST(idea_step_runs)
{
    smoke_run(idea_step, 60);
}
