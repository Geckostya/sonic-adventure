/* modules/stg01/water_column.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/water_column.c"

#include "src/smoke/smoke.h"

TEST(beach_water_column_create_runs)
{
    smoke_boot();
    beach_water_column_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
