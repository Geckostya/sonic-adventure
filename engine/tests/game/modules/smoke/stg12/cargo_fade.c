/* modules/stg12/cargo_fade.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_fade.c"

#include "src/smoke/smoke.h"

TEST(cargo_fade_start_runs)
{
    smoke_run(cargo_fade_start, 60);
}
