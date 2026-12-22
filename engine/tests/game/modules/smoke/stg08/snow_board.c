/* modules/stg08/snow_board.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snow_board.c"

#include "src/smoke/smoke.h"

TEST(snow_board_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_board_step, 60);
}
