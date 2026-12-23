/* modules/stg04/heli.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): heli_route_step */
#include "check.h"

#include "stg04/heli.c"

#include "src/smoke/smoke.h"

TEST(heli_a_step_runs)
{
    smoke_run(heli_a_step, 60);
}

TEST(heli_b_step_runs)
{
    smoke_run(heli_b_step, 60);
}
