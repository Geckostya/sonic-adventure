/* modules/shooting/kirai.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/kirai.c"

#include "src/smoke/smoke.h"

TEST(kirai_step_runs)
{
    smoke_run(kirai_step, 60);
}

TEST(hodai_step_runs)
{
    smoke_run(hodai_step, 60);
}

TEST(hodai_near_runs)
{
    smoke_boot();
    hodai_near(smoke_placed(smoke_idle), 1.0F);
    smoke_frames(60);
}
