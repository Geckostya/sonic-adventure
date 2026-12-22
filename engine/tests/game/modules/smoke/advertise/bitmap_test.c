/* modules/advertise/bitmap_test.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/bitmap_test.c"

#include "src/smoke/smoke.h"

TEST(sum_unsigned_runs)
{
    smoke_boot();
    sum_unsigned((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(bitmap_test_create_runs)
{
    smoke_boot();
    bitmap_test_create((void *)&smoke_zeros);
    smoke_frames(60);
}
