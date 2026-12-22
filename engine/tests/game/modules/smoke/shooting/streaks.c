/* modules/shooting/streaks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/streaks.c"

#include "src/smoke/smoke.h"

TEST(shooting_streaks_step_runs)
{
    smoke_run(shooting_streaks_step, 60);
}
