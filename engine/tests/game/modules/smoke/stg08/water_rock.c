/* modules/stg08/water_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/water_rock.c"

#include "src/smoke/smoke.h"

TEST(water_rock_a_start_runs)
{
    fault_zeros = 1;
    smoke_run(water_rock_a_start, 60);
}

TEST(water_rock_b_start_runs)
{
    fault_zeros = 1;
    smoke_run(water_rock_b_start, 60);
}

TEST(water_rock_c_start_runs)
{
    fault_zeros = 1;
    smoke_run(water_rock_c_start, 60);
}
