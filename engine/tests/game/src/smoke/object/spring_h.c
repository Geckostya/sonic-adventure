/* src/object/spring_h.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/spring_h.c"

#include "src/smoke/smoke.h"

TEST(spring_h_start_runs)
{
    smoke_run(spring_h_start, 60);
}
