/* modules/stg10/pom.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/pom.c"

#include "src/smoke/smoke.h"

TEST(final_pom_create_runs)
{
    smoke_boot();
    final_pom_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
