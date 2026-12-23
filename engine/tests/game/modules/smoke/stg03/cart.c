/* modules/stg03/cart.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/cart.c"

#include "src/smoke/smoke.h"

TEST(cart_place_runs)
{
    smoke_boot();
    cart_place(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(cart_hold_runs)
{
    smoke_boot();
    cart_hold();
    smoke_frames(60);
}

TEST(cart_release_runs)
{
    fault_zeros = 1;
    smoke_run(cart_release, 60);
}

TEST(cart_push_runs)
{
    smoke_boot();
    cart_push(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(cart_set_boost_runs)
{
    fault_zeros = 1;
    smoke_boot();
    cart_set_boost(1.0F);
    smoke_frames(60);
}

TEST(cart_setup_runs)
{
    smoke_boot();
    cart_setup();
    smoke_frames(60);
}

TEST(cart_step_runs)
{
    fault_zeros = 1;
    smoke_run(cart_step, 60);
}
