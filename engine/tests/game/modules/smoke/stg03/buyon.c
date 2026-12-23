/* modules/stg03/buyon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): buyon_step */
#include "check.h"

#include "stg03/buyon.c"

#include "src/smoke/smoke.h"

TEST(buyon_part_0_step_runs)
{
    fault_zeros = 1;
    smoke_run(buyon_part_0_step, 60);
}

TEST(buyon_part_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(buyon_part_1_step, 60);
}

TEST(buyon_part_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(buyon_part_2_step, 60);
}

TEST(buyon_part_3_step_runs)
{
    fault_zeros = 1;
    smoke_run(buyon_part_3_step, 60);
}

TEST(buyon_part_4_step_runs)
{
    fault_zeros = 1;
    smoke_run(buyon_part_4_step, 60);
}
