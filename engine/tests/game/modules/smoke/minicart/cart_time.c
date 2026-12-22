/* modules/minicart/cart_time.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/cart_time.c"

#include "src/smoke/smoke.h"

TEST(cart_hundredths_of_runs)
{
    smoke_boot();
    cart_hundredths_of(1);
    smoke_frames(60);
}

TEST(cart_time_of_runs)
{
    smoke_boot();
    cart_time_of(0);
    smoke_frames(60);
}
