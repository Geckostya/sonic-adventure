/* modules/stg04/bench.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/bench.c"

#include "src/smoke/smoke.h"

TEST(bench_step_runs)
{
    smoke_run(bench_step, 60);
}
