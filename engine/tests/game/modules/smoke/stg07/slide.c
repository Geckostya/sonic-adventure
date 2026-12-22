/* modules/stg07/slide.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/slide.c"

#include "src/smoke/smoke.h"

TEST(ruin_path_slide_step_runs)
{
    smoke_run(ruin_path_slide_step, 60);
}
