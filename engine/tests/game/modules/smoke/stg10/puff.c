/* modules/stg10/puff.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/puff.c"

#include "src/smoke/smoke.h"

TEST(final_puff_create_runs)
{
    smoke_boot();
    final_puff_create((void *)&smoke_zeros);
    smoke_frames(60);
}
