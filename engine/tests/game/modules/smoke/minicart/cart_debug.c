/* modules/minicart/cart_debug.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/cart_debug.c"

#include "src/smoke/smoke.h"

TEST(cart_debug_run_runs)
{
    smoke_boot();
    cart_debug_run();
    smoke_frames(60);
}

TEST(intro_path_make_runs)
{
    smoke_boot();
    intro_path_make((void *)&smoke_zeros, 1);
    smoke_frames(60);
}
