/* modules/b_e101_r/e101_r.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): e101_r_sky_step */
#include "check.h"

#include "b_e101_r/e101_r.c"

#include "src/smoke/smoke.h"

TEST(e101_r_step_runs)
{
    smoke_run(e101_r_step, 60);
}
