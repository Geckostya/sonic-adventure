/* modules/sboard/sand.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sand.c"

#include "src/smoke/smoke.h"

TEST(sand_create_from_runs)
{
    smoke_boot();
    sand_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}
