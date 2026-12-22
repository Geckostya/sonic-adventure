/* modules/stg08/hasi_hasi.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/hasi_hasi.c"

#include "src/smoke/smoke.h"

TEST(hasi_hasi_step_runs)
{
    smoke_run(hasi_hasi_step, 60);
}
