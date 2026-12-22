/* modules/b_egm2/cars.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/cars.c"

#include "src/smoke/smoke.h"

TEST(egm2_cars_create_runs)
{
    smoke_boot();
    egm2_cars_create();
    smoke_frames(60);
}
