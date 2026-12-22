/* modules/stg09/quake.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/quake.c"

#include "src/smoke/smoke.h"

TEST(quake_start_runs)
{
    smoke_boot();
    quake_start((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}
