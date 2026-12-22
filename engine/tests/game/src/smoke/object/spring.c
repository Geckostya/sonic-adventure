/* src/object/spring.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/spring.c"

#include "src/smoke/smoke.h"

TEST(spring_step_runs)
{
    smoke_run(spring_step, 60);
}

TEST(spring_b_step_runs)
{
    smoke_run(spring_b_step, 60);
}
