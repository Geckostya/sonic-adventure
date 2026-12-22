/* modules/b_egm2/eggman.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/eggman.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_eggman_draw_runs)
{
    smoke_run(egg_walker_eggman_draw, 60);
}
