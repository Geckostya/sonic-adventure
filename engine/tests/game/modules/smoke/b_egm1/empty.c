/* modules/b_egm1/empty.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/empty.c"

#include "src/smoke/smoke.h"

TEST(fun_0c905020_runs)
{
    smoke_boot();
    fun_0c905020();
    smoke_frames(60);
}
