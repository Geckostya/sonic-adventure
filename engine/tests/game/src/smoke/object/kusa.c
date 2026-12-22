/* src/object/kusa.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/kusa.c"

#include "src/smoke/smoke.h"

TEST(kusa_step_runs)
{
    smoke_run(kusa_step, 60);
}
