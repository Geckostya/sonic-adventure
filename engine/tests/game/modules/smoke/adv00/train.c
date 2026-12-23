/* modules/adv00/train.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/train.c"

#include "src/smoke/smoke.h"

TEST(station_square_train_init_runs)
{
    smoke_run(station_square_train_init, 60);
}
