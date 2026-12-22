/* modules/minicart/times.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/times.c"

#include "src/smoke/smoke.h"

TEST(boost_start_runs)
{
    smoke_boot();
    boost_start();
    smoke_frames(60);
}

TEST(cart_get_time_runs)
{
    smoke_boot();
    cart_get_time();
    smoke_frames(60);
}

TEST(cart_get_split_runs)
{
    smoke_boot();
    cart_get_split(0);
    smoke_frames(60);
}

TEST(cart_get_lap_runs)
{
    smoke_boot();
    cart_get_lap(0);
    smoke_frames(60);
}

TEST(cart_best_time_runs)
{
    smoke_boot();
    cart_best_time();
    smoke_frames(60);
}

TEST(cart_best_split_runs)
{
    smoke_boot();
    cart_best_split(0);
    smoke_frames(60);
}

TEST(cart_set_split_runs)
{
    smoke_boot();
    cart_set_split(0, 1);
    smoke_frames(60);
}

TEST(cart_set_lap_runs)
{
    smoke_boot();
    cart_set_lap(0, 1);
    smoke_frames(60);
}
