/* modules/stg08/jet_smoke.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/jet_smoke.c"

#include "src/smoke/smoke.h"

TEST(jet_smoke_create_runs)
{
    smoke_boot();
    jet_smoke_create((void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
