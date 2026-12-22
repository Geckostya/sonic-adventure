/* modules/adv02/train.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/train.c"

#include "src/smoke/smoke.h"

TEST(train_start_runs)
{
    fault_zeros = 1;
    smoke_run(train_start, 60);
}
