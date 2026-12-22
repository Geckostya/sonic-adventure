/* modules/stg12/cargo_car.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_car.c"

#include "src/smoke/smoke.h"

TEST(cargo_car_step_runs)
{
    smoke_run(cargo_car_step, 60);
}

TEST(cargo_car_train_step_runs)
{
    smoke_run(cargo_car_train_step, 60);
}
