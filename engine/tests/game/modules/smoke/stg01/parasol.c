/* modules/stg01/parasol.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/parasol.c"

#include "src/smoke/smoke.h"

TEST(beach_parasol_init_runs)
{
    smoke_run(beach_parasol_init, 60);
}
