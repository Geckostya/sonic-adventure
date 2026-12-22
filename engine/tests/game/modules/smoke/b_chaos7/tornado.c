/* modules/b_chaos7/tornado.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/tornado.c"

#include "src/smoke/smoke.h"

TEST(chaos7_tornado_start_runs)
{
    smoke_run(chaos7_tornado_start, 60);
}
