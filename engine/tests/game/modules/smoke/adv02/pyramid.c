/* modules/adv02/pyramid.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/pyramid.c"

#include "src/smoke/smoke.h"

TEST(pyramid_step_runs)
{
    smoke_run(pyramid_step, 60);
}
