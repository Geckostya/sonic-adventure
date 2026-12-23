/* modules/b_robo/eggmanrobo.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): eggmanrobo_sky_step */
#include "check.h"

#include "b_robo/eggmanrobo.c"

#include "src/smoke/smoke.h"

TEST(eggmanrobo_step_runs)
{
    smoke_run(eggmanrobo_step, 60);
}
