/* modules/adv00/hotel_doors.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/hotel_doors.c"

#include "src/smoke/smoke.h"

TEST(hotel_front_init_runs)
{
    smoke_run(hotel_front_init, 60);
}

TEST(hotel_back_init_runs)
{
    smoke_run(hotel_back_init, 60);
}

TEST(hotel_pool_init_runs)
{
    smoke_run(hotel_pool_init, 60);
}
