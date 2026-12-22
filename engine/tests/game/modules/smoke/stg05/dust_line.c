/* modules/stg05/dust_line.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/dust_line.c"

#include "src/smoke/smoke.h"

TEST(dust_create_line_runs)
{
    smoke_boot();
    dust_create_line((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1);
    smoke_frames(60);
}
