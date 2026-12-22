/* src/stage/act.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stage/act.c"

#include "src/smoke/smoke.h"

TEST(act_change_runs)
{
    smoke_boot();
    act_change(0, 0);
    smoke_frames(60);
}
