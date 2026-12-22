/* modules/b_egm2/defeat.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/defeat.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_defeat_runs)
{
    smoke_run(egg_walker_defeat, 60);
}
