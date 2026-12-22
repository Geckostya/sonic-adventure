/* src/object/balloon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/balloon.c"

#include "src/smoke/smoke.h"

TEST(balloon_step_runs)
{
    smoke_run(balloon_step, 60);
}
